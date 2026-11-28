#pragma once
#include <QString>

class Database{
public:
    static bool connect(QString& errorText);
};