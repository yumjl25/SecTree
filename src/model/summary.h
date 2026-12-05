#pragma once

#include <QString>
#include <QVector>

struct SectionSummary {
    QString title;

    int subsectionCount = 0;
    int articleCount = 0;
    qint64 textLength = 0;
    int maxDepth = 0;
};

struct KnowledgeSummary {
    QVector<SectionSummary> sections;

    int totalNodes = 0;
    int maxDepth = 0;
};