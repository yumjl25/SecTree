#include "export_service.h"

#include <QJsonDocument>
#include <QCryptographicHash>
#include <QSaveFile>
#include <QFile>
#include <stdexcept>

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

void ExportService::collectNodes(
    int nodeId,
    const QVector<Node>& nodes,
    QJsonArray& result) const
{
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

    QByteArray bytes = file.readAll();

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

    if (!data["nodes"].isArray() ||
        data["nodes"].toArray().isEmpty())
    {
        throw std::runtime_error(
            "Файл не содержит узлов"
        );
    }

    return data;
}