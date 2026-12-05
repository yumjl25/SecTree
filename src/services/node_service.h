#pragma once

#include "data/node_repository.h"
#include "model/user_role.h"
#include "model/summary.h"

class NodeService {
private:
    NodeRepository repository;
    UserRole m_role;

    void requireAuthor() const;
    void validateNode(const Node& node, const QString& content) const;
    void collectSummary(int nodeId, int depth, const QVector<Node>& nodes, SectionSummary& summary) const;

public:
    explicit NodeService(UserRole role);

    QVector<Node> loadAll() const;
    QString articleText(int nodeId) const;

    int addNode(Node node, const QString& content);
    void editNode(Node node, const QString& content);
    void removeNode(int nodeId);
    void moveNode(int nodeId, std::optional<int> parentId);
    QVector<int> searchNodes(const QString& text) const;
    KnowledgeSummary getSummary() const;
};