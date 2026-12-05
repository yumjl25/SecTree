#include "node_service.h"
#include <QHash>
#include <QSet>
#include <stdexcept>

NodeService::NodeService(UserRole role) : m_role(role) {}

void NodeService::requireAuthor() const{
    if (m_role != UserRole::Author){
        throw std::runtime_error("Недостаточно прав для выполнения операции");
    }
}

QVector<Node> NodeService::loadAll() const {
    return repository.loadAll();
}

QString NodeService::articleText(int nodeId) const {
    return repository.articleText(nodeId);
}

void NodeService::validateNode(const Node& node, const QString& content) const {
    if (node.title.trimmed().isEmpty()){
        throw std::runtime_error("Название не может быть пустым");
    }
    if (node.title.toUcs4().size() > 256){
        throw std::runtime_error("Название слишком длиннное");
    }
    if (node.type == NodeType::Article && content.toUtf8().size() > 1024 * 1024){
        throw std::runtime_error("Размер статьи превышает 1 МБ");
    }

    if (node.sourceFilename.toUcs4().size() > 255){
        throw std::runtime_error(
            "Слишком длинное имя исходного файла"
        );
    }

    if (node.type != NodeType::Article &&
        !node.sourceFilename.isEmpty())
    {
        throw std::runtime_error(
            "Файл можно прикрепить только к статье"
        );
    }

    QVector<Node> nodes = repository.loadAll();
    QHash<int, Node> byId;

    for (const Node& n : nodes){
        byId.insert(n.id, n);
        if (n.id != node.id && n.parentId == node.parentId && n.title.compare(node.title, Qt::CaseInsensitive) == 0){
            throw std::runtime_error("Узел с таким названием уже существует");
        }
    }

    if (node.type == NodeType::Section && node.parentId.has_value())
        throw std::runtime_error("Раздел должен находиться в корне");

    if (node.type != NodeType::Section && !node.parentId.has_value())
        throw std::runtime_error("Необходимо выбрать родительский узел");

    std::optional<int> parent = node.parentId;
    QSet<int> visited;

    while (parent.has_value()){
        int id = parent.value();

        if (id == node.id || visited.contains(id))
            throw std::runtime_error("Обнаружен цикл в дереве");

        if (!byId.contains(id))
            throw std::runtime_error("Родительский узел не найден");

        visited.insert(id);

        const Node& p = byId[id];

        if (p.type == NodeType::Article)
            throw std::runtime_error("Статья не может содержать вложенные узлы");
        parent = p.parentId;
    }
}

int NodeService::addNode(Node node, const QString& content){
    requireAuthor();

    node.id = 0;
    node.title = node.title.trimmed();

    validateNode(node, content);

    return repository.insertNode(node, content);
}

void NodeService::editNode(Node node, const QString& content){
    requireAuthor();
    QVector<Node> nodes = repository.loadAll();

    bool found = false;

    for (const Node& n : nodes) {
        if (n.id == node.id) {
            if (n.type != node.type)
                throw std::runtime_error("Изменение типа узла запрещено");
            found = true;
            break;
        }
    }

    if (!found)
        throw std::runtime_error("Узел не найден");

    node.title = node.title.trimmed();

    validateNode(node, content);

    repository.updateNode(node, content);
}

void NodeService::removeNode(int nodeId){
    requireAuthor();

    repository.deleteNode(nodeId);
}

void NodeService::moveNode(int nodeId, std::optional<int> parentId){
    requireAuthor();
    QVector<Node> nodes = repository.loadAll();
    for (Node node : nodes){
        if (node.id == nodeId){
            node.parentId = parentId;

            QString content;

            if (node.type == NodeType::Article)
                content = repository.articleText(nodeId);

            editNode(node, content);
            return;
        }
    }

    throw std::runtime_error("Узел не найден");
}

QVector<int> NodeService::searchNodes(const QString& text) const {
    if (text.trimmed().isEmpty())
        return {};
    return repository.searchNodes(text.trimmed());
}

void NodeService::collectSummary(
    int nodeId,
    int depth,
    const QVector<Node>& nodes,
    SectionSummary& summary) const
{
    if (depth > summary.maxDepth)
        summary.maxDepth = depth;

    for (const Node& node : nodes){
        if (node.id == nodeId){
            if (node.type == NodeType::Subsection){
                ++summary.subsectionCount;
            }

            if (node.type == NodeType::Article){
                ++summary.articleCount;

                summary.textLength +=
                    repository.articleText(node.id)
                        .toUcs4().size();
            }

            break;
        }
    }

    for (const Node& node : nodes){
        if (node.parentId.has_value() &&
            node.parentId.value() == nodeId)
        {
            collectSummary(
                node.id,
                depth + 1,
                nodes,
                summary
            );
        }
    }
}

KnowledgeSummary NodeService::getSummary() const{
    QVector<Node> nodes = repository.loadAll();

    KnowledgeSummary result;

    result.totalNodes = nodes.size();

    for (const Node& node : nodes){
        if (node.type != NodeType::Section ||
            node.parentId.has_value())
        {
            continue;
        }

        SectionSummary section;

        section.title = node.title;

        collectSummary(
            node.id,
            1,
            nodes,
            section
        );

        if (section.maxDepth > result.maxDepth)
            result.maxDepth = section.maxDepth;

        result.sections.append(section);
    }

    return result;
}