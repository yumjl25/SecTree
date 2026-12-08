#pragma once
#include <QString>

class Database{
public:
    static bool connect(QString& errorText);
    static bool connectReader(QString& errorText);
    static void disconnect();
};
