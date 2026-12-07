#include "node_repository.h"
#include "sql_loader.h"
#include "crypto/integrity.h"

#include <QSqlQuery>
#include <QSqlDatabase>
#include <QSqlError>
#include <QVariant>
#include <stdexcept>

static void execute(QSqlQuery& q){
    if (!q.exec()){
        throw std::runtime_error(
            q.lastError().text().toStdString()
        );
    }
}

static void prepareQuery(QSqlQuery& q, const QString& filename){
    if (!q.prepare(loadSql(filename))){
        throw std::runtime_error(
            q.lastError().text().toStdString()
        );
    }
}

static QVariant parentValue(const Node& node){
    if (node.parentId.has_value()){
        return QVariant(node.parentId.value());
    }

    return QVariant();
}

static void saveNodeHash(const Node& node, const QString& content){
    QString hash = Integrity::calculateNodeHash(node, content);

    QSqlQuery q;

    prepareQuery(q, "update_node_hash.sql");

    q.bindValue(":hash", hash);
    q.bindValue(":id", node.id);

    execute(q);

    if (q.numRowsAffected() == 0){
        throw std::runtime_error(
            "Не удалось сохранить хеш узла"
        );
    }
}

QVector<Node> NodeRepository::loadAll() const {
    QVector<Node> result;
    QSqlQuery q;

    prepareQuery(q, "load_nodes.sql");
    execute(q);

    while (q.next()) {
        Node n;

        n.id = q.value(0).toInt();

        if (!q.value(1).isNull())
            n.parentId = q.value(1).toInt();

        n.type = nodeTypeFromDb(q.value(2).toString());
        n.title = q.value(3).toString();
        n.sourceFilename = q.value(4).toString();
        if (!q.value(5).isNull()){
            n.nodeHash = q.value(5).toString();
        }
        n.createdAt = q.value(6).toDateTime();
        n.updatedAt = q.value(7).toDateTime();
        result.push_back(n);
    }

    return result;
}

QString NodeRepository::articleText(int nodeId) const {
    QSqlQuery q;

    prepareQuery(q, "article_text.sql");

    q.bindValue(":id", nodeId);

    execute(q);

    return q.next() ? q.value(0).toString() : QString();
}

int NodeRepository::insertNode(
    const Node& node,
    const QString& content)
{
    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction())
        throw std::runtime_error(
            db.lastError().text().toStdString()
        );

    try {
        QSqlQuery q;

        prepareQuery(q, "insert_node.sql");

        q.bindValue(":parent", parentValue(node));
        q.bindValue(":type", nodeTypeToDb(node.type));
        q.bindValue(":title", node.title);

        execute(q);

        if (!q.next())
            throw std::runtime_error(
                "Не удалось получить ID узла"
            );

        int id = q.value(0).toInt();
        q.finish();

        if (node.type == NodeType::Article){
            prepareQuery(q, "insert_article.sql");

            q.bindValue(":id", id);
            q.bindValue(":content", content);

            q.bindValue(
                ":source_filename",
                node.sourceFilename.isEmpty()
                    ? QVariant()
                    : QVariant(node.sourceFilename)
            );

            execute(q);
        }

        Node savedNode = node;
        savedNode.id = id;

        saveNodeHash(
            savedNode,
            node.type == NodeType::Article
                ? content
                : QString()
        );

        if (!db.commit())
            throw std::runtime_error(
                db.lastError().text().toStdString()
            );

        return id;
    }
    catch (...) {
        db.rollback();
        throw;
    }
}

void NodeRepository::updateNode(
    const Node& node,
    const QString& content)
{
    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction())
        throw std::runtime_error(
            db.lastError().text().toStdString()
        );

    try {
        QSqlQuery q;

        prepareQuery(q, "update_node.sql");

        q.bindValue(":title", node.title);
        q.bindValue(":parent", parentValue(node));
        q.bindValue(":id", node.id);

        execute(q);

        if (q.numRowsAffected() == 0)
            throw std::runtime_error("Узел не найден");

        if (node.type == NodeType::Article){
            prepareQuery(q, "update_article.sql");

            q.bindValue(":content", content);
            q.bindValue(":id", node.id);

            q.bindValue(
                ":source_filename",
                node.sourceFilename.isEmpty()
                    ? QVariant()
                    : QVariant(node.sourceFilename)
            );

            execute(q);

            if (q.numRowsAffected() == 0)
                throw std::runtime_error(
                    "Текст статьи не найден"
                );
        }

        saveNodeHash(
            node,
            node.type == NodeType::Article
                ? content
                : QString()
        );

        if (!db.commit())
            throw std::runtime_error(
                db.lastError().text().toStdString()
            );
    }
    catch (...) {
        db.rollback();
        throw;
    }
}

void NodeRepository::deleteNode(int nodeId){
    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction())
        throw std::runtime_error(
            db.lastError().text().toStdString()
        );

    try {
        QSqlQuery q;

        prepareQuery(q, "delete_node.sql");

        q.bindValue(":id", nodeId);

        execute(q);

        if (q.numRowsAffected() == 0)
            throw std::runtime_error("Узел не найден");

        if (!db.commit())
            throw std::runtime_error(
                db.lastError().text().toStdString()
            );
    }
    catch (...) {
        db.rollback();
        throw;
    }
}

QVector<int> NodeRepository::searchNodes(
    const QString& text,
    bool byContent) const
{
    QVector<int> result;
    QSqlQuery q;

    if (byContent){
        prepareQuery(q, "search_content.sql");

        q.bindValue(":text", text);
    }
    else {
        prepareQuery(q, "search_nodes.sql");

        QString pattern = text;

        pattern.replace("\\", "\\\\");
        pattern.replace("%", "\\%");
        pattern.replace("_", "\\_");

        q.bindValue(":pattern", "%" + pattern + "%");
    }

    execute(q);

    while (q.next()){
        result.push_back(q.value(0).toInt());
    }

    return result;
}

void NodeRepository::initializeNodeHashes(){
    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction()){
        throw std::runtime_error(
            db.lastError().text().toStdString()
        );
    }

    try {
        QVector<Node> nodes = loadAll();

        for (const Node& node : nodes){
            if (!node.nodeHash.isNull())
                continue;

            QString content;

            if (node.type == NodeType::Article){
                content = articleText(node.id);
            }

            saveNodeHash(node, content);
        }

        if (!db.commit()){
            throw std::runtime_error(
                db.lastError().text().toStdString()
            );
        }
    }
    catch (...){
        db.rollback();
        throw;
    }
}