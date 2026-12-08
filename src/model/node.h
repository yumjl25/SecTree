#pragma once
#include <QString>
#include <optional>
#include <QDateTime>

enum class NodeType{
    Section,
    Subsection,
    Article
};

struct Node{
    int id = 0;
    std::optional<int> parentId;
    NodeType type = NodeType::Section;
    QString title;
    QString sourceFilename;
    QString nodeHash;
    QDateTime createdAt;
    QDateTime updatedAt;
};

inline NodeType nodeTypeFromDb(const QString& s){
    if (s == "subsection") return NodeType::Subsection;
    if (s == "article") return NodeType::Article;
    return NodeType::Section;
}

inline QString nodeTypeRussian(NodeType t){
    switch(t){
        case NodeType::Section: return "Раздел";
        case NodeType::Subsection: return "Подраздел";
        case NodeType::Article: return "Статья";
    }
    return QString();
}

inline QString nodeTypeToDb(NodeType t){
    switch(t){
        case NodeType::Section: return "section";
        case NodeType::Subsection: return "subsection";
        case NodeType::Article: return "article";
    }
    return QString();
}
