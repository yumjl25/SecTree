#pragma once

#include <QString>
#include <QVector>

struct DamagedNode{
    int id = 0;
    QString title;
    QString reason;
};

struct IntegrityResult{
    int checkedNodes = 0;
    QVector<DamagedNode> damagedNodes;

    bool isValid() const{
        return damagedNodes.isEmpty();
    }
};
