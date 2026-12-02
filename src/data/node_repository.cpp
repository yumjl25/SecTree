#include "node_repository.h"
#include <QSqlQuery>
#include <QSqlDatabase>
#include <QSqlError>
#include <QVariant>
#include <stdexcept>

static void execute(QSqlQuery& q){
    if (!q.exec()){
        throw std::runtime_error(q.lastError().text().toStdString());
    }
}

static QVariant parentValue(const Node& node){
    if (node.parentId.has_value()){
        return QVariant(node.parentId.value());
    }
    return QVariant();
}

QVector<Node> NodeRepository::loadAll() const {
    QVector<Node> result;
    QSqlQuery q;

    q.prepare("SELECT id, parent_id, node_type, title FROM nodes ORDER BY id");
    execute(q);

    while (q.next()) {
        Node n;
        n.id = q.value(0).toInt();
        if (!q.value(1).isNull())
            n.parentId = q.value(1).toInt();
        n.type = nodeTypeFromDb(q.value(2).toString());
        n.title = q.value(3).toString();
        result.push_back(n);
    }
    return result;
}

QString NodeRepository::articleText(int nodeId) const {
    QSqlQuery q;
    q.prepare("SELECT content FROM articles WHERE node_id = :id");
    q.bindValue(":id", nodeId);
    execute(q);
    return q.next() ? q.value(0).toString() : QString();
}

int NodeRepository::insertNode(const Node& node, const QString& content){
    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction())
        throw std::runtime_error(
            db.lastError().text().toStdString()
        );

    try {
        QSqlQuery q;

        q.prepare(
            "INSERT INTO nodes "
            "(parent_id, node_type, title) "
            "VALUES (:parent, :type, :title) "
            "RETURNING id"
        );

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

        if (node.type == NodeType::Article) {
            q.prepare(
                "INSERT INTO articles (node_id, content) "
                "VALUES (:id, :content)"
            );

            q.bindValue(":id", id);
            q.bindValue(":content", content);

            execute(q);
        }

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

void NodeRepository::updateNode(const Node& node, const QString& content){
    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction())
        throw std::runtime_error(
            db.lastError().text().toStdString()
        );

    try {
        QSqlQuery q;

        q.prepare(
            "UPDATE nodes SET "
            "title = :title, "
            "parent_id = :parent, "
            "updated_at = now() "
            "WHERE id = :id"
        );

        q.bindValue(":title", node.title);
        q.bindValue(":parent", parentValue(node));
        q.bindValue(":id", node.id);

        execute(q);

        if (q.numRowsAffected() == 0)
            throw std::runtime_error("Узел не найден");

        if (node.type == NodeType::Article) {
            q.prepare(
                "UPDATE articles SET content = :content "
                "WHERE node_id = :id"
            );

            q.bindValue(":content", content);
            q.bindValue(":id", node.id);

            execute(q);

            if (q.numRowsAffected() == 0)
                throw std::runtime_error("Текст статьи не найден");
        }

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

        q.prepare("DELETE FROM nodes WHERE id = :id");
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

QVector<int> NodeRepository::searchNodes(const QString& text) const {
    QVector<int> result;
    QSqlQuery q;

    q.prepare(
        "SELECT n.id FROM nodes n "
        "LEFT JOIN articles a ON a.node_id = n.id "
        "WHERE n.title ILIKE :title "
        "OR a.content ILIKE :content "
        "ORDER BY n.id"
    );

    QString pattern = "%" + text + "%";

    q.bindValue(":title", pattern);
    q.bindValue(":content", pattern);

    execute(q);

    while (q.next()){
        result.push_back(q.value(0).toInt());
    }

    return result;
}