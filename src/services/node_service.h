#pragma once

#include "data/node_repository.h"
#include "model/user_role.h"
#include "model/summary.h"
#include "model/integrity_result.h"
#include "services/audit_service.h"

class NodeService{
private:
    NodeRepository repository;
    UserRole m_role;
    AuditService audit;
    QString m_login;

    void requireAuthor() const;
    void validateNode(const Node& node, const QString& content, const QVector<Node>& nodes) const;
    void collectSummary(int nodeId, int depth, const QVector<Node>& nodes, SectionSummary& summary) const;

public:
    explicit NodeService(UserRole role, const QString& login);

    QVector<Node> loadAll() const;
    QString articleText(int nodeId) const;

    int addNode(Node node, const QString& content);
    void editNode(Node node, const QString& content);
    void removeNode(int nodeId);
    void moveNode(int nodeId, std::optional<int> parentId);
    QVector<int> searchNodes(const QString& text, bool byContent = false) const;
    KnowledgeSummary getSummary() const;
    IntegrityResult checkIntegrity() const;
};
