#pragma once

#include <QString>
#include <QJsonObject>
#include <QJsonArray>

#include "data/node_repository.h"
#include "model/user_role.h"
#include "services/audit_service.h"

class ExportService {
private:
    NodeRepository repository;
    UserRole m_role;
    QString m_login;

    void requireAuthor() const;

    QJsonObject serializeNode(
        const Node& node
    ) const;

    void collectNodes(
        int nodeId,
        const QVector<Node>& nodes,
        QJsonArray& result
    ) const;

public:
    explicit ExportService(
        UserRole role,
        const QString& login
    );
    void exportSection(
        int sectionId,
        const QString& path
    ) const;

    QJsonObject openExport(
        const QString& path
    ) const;
};