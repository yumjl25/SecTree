#include "export_service.h"

#include <QJsonDocument>
#include <QCryptographicHash>
#include <QSaveFile>
#include <QFile>
#include <QHash>
#include <QSet>
#include <QFileInfo>
#include <stdexcept>

static constexpr qint64 MaxExportSize = 64LL * 1024 * 1024;

static void validateExportData(const QJsonObject& data){
    if (!data["nodes"].isArray()){
        throw std::runtime_error(
            "Некорректный список узлов"
        );
    }

    QJsonArray nodes = data["nodes"].toArray();

    if (nodes.isEmpty()){
        throw std::runtime_error(
            "Файл не содержит узлов"
        );
    }

    int rootId = data["root_id"].toInt(-1);

    if (rootId <= 0){
        throw std::runtime_error(
            "Некорректный идентификатор корня"
        );
    }

    QHash<int, QJsonObject> byId;

    for (const QJsonValue& value : nodes){
        if (!value.isObject()){
            throw std::runtime_error(
                "Некорректное описание узла"
            );
        }

        QJsonObject node = value.toObject();

        int id = node["id"].toInt(-1);

        if (id <= 0 || byId.contains(id)){
            throw std::runtime_error(
                "Некорректный или повторяющийся ID"
            );
        }

        QString type = node["type"].toString();
        QString title = node["title"].toString();

        if (type != "section" &&
            type != "subsection" &&
            type != "article")
        {
            throw std::runtime_error(
                "Неизвестный тип узла"
            );
        }

        if (title.trimmed().isEmpty() ||
            title.toUcs4().size() > 256 ||
            title.contains(QChar::Null))
        {
            throw std::runtime_error(
                "Некорректное название узла"
            );
        }

        if (type == "article"){
            if (!node["content"].isString() ||
                !node["source_filename"].isString())
            {
                throw std::runtime_error(
                    "Некорректные данные статьи"
                );
            }

            QString content = node["content"].toString();
            QString filename =
                node["source_filename"].toString();

            if (content.toUtf8().size() > 1024 * 1024 ||
                content.contains(QChar::Null) ||
                filename.toUcs4().size() > 255 ||
                filename.contains(QChar::Null))
            {
                throw std::runtime_error(
                    "Недопустимое содержимое статьи"
                );
            }
        }

        byId.insert(id, node);
    }

    if (!byId.contains(rootId)){
        throw std::runtime_error(
            "Корневой узел не найден"
        );
    }

    QJsonObject root = byId.value(rootId);

    if (root["type"].toString() != "section" ||
        !root["parent_id"].isNull())
    {
        throw std::runtime_error(
            "Некорректный корневой узел"
        );
    }

    for (auto it = byId.constBegin();
         it != byId.constEnd(); ++it)
    {
        int id = it.key();

        if (id == rootId)
            continue;

        QJsonObject node = it.value();

        int parentId =
            node["parent_id"].toInt(-1);

        if (parentId <= 0 ||
            !byId.contains(parentId))
        {
            throw std::runtime_error(
                "Родительский узел не найден"
            );
        }

        if (node["type"].toString() == "section"){
            throw std::runtime_error(
                "Раздел должен находиться в корне"
            );
        }

        if (byId.value(parentId)["type"].toString()
            == "article")
        {
            throw std::runtime_error(
                "Статья не может содержать вложенные узлы"
            );
        }

        QSet<int> visited;

        int current = id;

        while (current != rootId){
            if (visited.contains(current)){
                throw std::runtime_error(
                    "Обнаружен цикл в дереве"
                );
            }

            visited.insert(current);

            if (!byId.contains(current)){
                throw std::runtime_error(
                    "Нарушена иерархия узлов"
                );
            }

            current = byId.value(current)
                ["parent_id"].toInt(-1);
        }
    }
}

ExportService::ExportService(
    UserRole role,
    const QString& login)
    : m_role(role), m_login(login)
{
}

void ExportService::requireAuthor() const{
    if (m_role != UserRole::Author){
        throw std::runtime_error(
            "Недостаточно прав для выполнения операции"
        );
    }
}

QJsonObject ExportService::serializeNode(
    const Node& node) const
{
    QJsonObject object;

    object["id"] = node.id;

    if (node.parentId.has_value())
        object["parent_id"] = node.parentId.value();
    else
        object["parent_id"] = QJsonValue::Null;

    object["type"] = nodeTypeToDb(node.type);
    object["title"] = node.title;

    if (node.type == NodeType::Article){
        object["content"] =
            repository.articleText(node.id);

        object["source_filename"] =
            node.sourceFilename;
    }

    return object;
}

void ExportService::collectNodes(int nodeId, const QVector<Node>& nodes, QJsonArray& result) const{
    for (const QJsonValue& value : result){
        if (value.toObject()["id"].toInt() == nodeId){
            throw std::runtime_error(
                "Обнаружен цикл при экспорте"
            );
        }
    }
    for (const Node& node : nodes){
        if (node.id == nodeId){
            result.append(serializeNode(node));
            break;
        }
    }

    for (const Node& node : nodes){
        if (node.parentId.has_value() &&
            node.parentId.value() == nodeId)
        {
            collectNodes(
                node.id,
                nodes,
                result
            );
        }
    }
}

int ExportService::exportSection(
    int sectionId,
    const QString& path) const
{
    requireAuthor();

    QVector<Node> nodes = repository.loadAll();

    bool found = false;

    for (const Node& node : nodes){
        if (node.id == sectionId){
            if (node.type != NodeType::Section){
                throw std::runtime_error(
                    "Для экспорта необходимо выбрать раздел"
                );
            }

            found = true;
            break;
        }
    }

    if (!found){
        throw std::runtime_error(
            "Раздел не найден"
        );
    }

    QJsonArray exportedNodes;

    collectNodes(
        sectionId,
        nodes,
        exportedNodes
    );

    QJsonObject data;

    data["root_id"] = sectionId;
    data["nodes"] = exportedNodes;
    validateExportData(data);

    QByteArray bytes =
        QJsonDocument(data).toJson(
            QJsonDocument::Compact
        );

    QByteArray hash =
        QCryptographicHash::hash(
            bytes,
            QCryptographicHash::Sha256
        ).toHex();

    QJsonObject header;

    header["format"] = "SecTree";
    header["version"] = 1;
    header["sha256"] = QString::fromLatin1(hash);

    QJsonObject result;

    result["header"] = header;
    result["data"] = data;

    QSaveFile file(path);

    if (!file.open(QIODevice::WriteOnly)){
        throw std::runtime_error(
            "Не удалось создать файл экспорта"
        );
    }

    QByteArray output =
        QJsonDocument(result).toJson(
            QJsonDocument::Indented
        );
    
    if (output.size() > MaxExportSize){
        throw std::runtime_error("Размер экспортируемого файла превышает 64 МБ");
    }

    if (file.write(output) != output.size()){
        throw std::runtime_error(
            "Ошибка записи файла"
        );
    }

    if (!file.commit()){
        throw std::runtime_error(
            "Не удалось сохранить файл"
        );
    }
    AuditService audit;

    audit.log(
        m_login,
        "EXPORT",
        "SUCCESS",
        sectionId
    );
    return exportedNodes.size();
}

QJsonObject ExportService::openExport(
    const QString& path) const
{
    requireAuthor();

    QFile file(path);

    if (!file.open(QIODevice::ReadOnly)){
        throw std::runtime_error(
            "Не удалось открыть файл"
        );
    }

    if (file.size() > MaxExportSize){
        throw std::runtime_error(
            "Размер файла превышает 64 МБ"
        );
    }

    QByteArray bytes = file.read(MaxExportSize + 1);

    if (bytes.size() > MaxExportSize){
        throw std::runtime_error(
            "Размер файла превышает 64 МБ"
        );
    }
    if (file.error() != QFileDevice::NoError){
        throw std::runtime_error(
            "Ошибка чтения файла"
        );
    }

    file.close();

    QJsonParseError error;

    QJsonDocument document =
        QJsonDocument::fromJson(bytes, &error);

    if (error.error != QJsonParseError::NoError ||
        !document.isObject())
    {
        throw std::runtime_error(
            "Некорректный формат файла SecTree"
        );
    }

    QJsonObject root = document.object();

    if (!root["header"].isObject() ||
        !root["data"].isObject())
    {
        throw std::runtime_error(
            "Нарушена структура файла"
        );
    }

    QJsonObject header =
        root["header"].toObject();

    if (header["format"].toString() != "SecTree" ||
        header["version"].toInt() != 1)
    {
        throw std::runtime_error(
            "Неподдерживаемый формат файла"
        );
    }

    QJsonObject data =
        root["data"].toObject();

    QByteArray dataBytes =
        QJsonDocument(data).toJson(
            QJsonDocument::Compact
        );

    QString actualHash =
        QString::fromLatin1(
            QCryptographicHash::hash(
                dataBytes,
                QCryptographicHash::Sha256
            ).toHex()
        );

    QString expectedHash =
        header["sha256"].toString();

    if (actualHash != expectedHash){
        throw std::runtime_error(
            "Нарушена целостность файла. "
            "Контрольная сумма не совпадает"
        );
    }

    validateExportData(data);

    return data;
}