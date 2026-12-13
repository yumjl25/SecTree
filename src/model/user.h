#pragma once

#include <QString>
#include <QByteArray>
#include <QDateTime>

struct User{
    int id = 0;
    QString login;
    QByteArray salt;
    QByteArray passwordHash;
    int iterations = 0;
    int failedAttempts = 0;
    QDateTime lockedUntil;
    bool locked = false;
};
