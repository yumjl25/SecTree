#include "node_repository.h"
#include <QSqlQuery>
#include <QVariant>

QVector<Node> NodeRepository::loadAll() const
{
    QVector<Node> result;
    QSqlQuery q("SELECT id, parent_id, node_type, title FROM nodes ORDER BY id");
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

QString NodeRepository::articleText(int nodeId) const
{
    QSqlQuery q;
    q.prepare("SELECT content FROM articles WHERE node_id = :id");
    q.bindValue(":id", nodeId);
    q.exec();
    return q.next() ? q.value(0).toString() : QString();
}