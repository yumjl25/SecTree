#pragma once
#include <QString>
#include <QVector>
#include "model/node.h"

class NodeRepository{
public:
    QVector<Node> loadAll() const;
    QString articleText(int nodeId) const;
};