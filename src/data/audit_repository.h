#pragma once

#include <QVector>
#include "model/audit_entry.h"

class AuditRepository{
public:
    QVector<AuditEntry> loadAll() const;

    void append(AuditEntry entry);
    void appendInTransaction(AuditEntry entry);
};