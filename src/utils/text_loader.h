#pragma once

#include <QString>

struct TextFile{
    QString content;
    QString filename;
};

TextFile loadTextFile(const QString& path);
