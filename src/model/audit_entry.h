#pragma once

#include <QString>
#include <QDateTime>
#include <QtGlobal>
#include <optional>

struct AuditEntry{
    qint64 id = 0;
    QDateTime eventTime;

    QString actor;
    QString action;

    std::optional<int> nodeId;

    QString result;
    QString prevHash;
    QString entryHash;
};
