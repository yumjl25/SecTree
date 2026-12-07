#pragma once
#include <QString>
#include <QVector>
#include "model/node.h"

class NodeRepository{
public:
    QVector<Node> loadAll() const;
    QString articleText(int nodeId) const;

    int insertNode(const Node& node, const QString& content);
    void updateNode(const Node& node, const QString& content);
    void deleteNode(int nodeId);
    QVector<int> searchNodes(const QString& text, bool byContent = false) const;    
    void initializeNodeHashes();
};
