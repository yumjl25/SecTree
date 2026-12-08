#pragma once

#include <QVector>
#include "model/audit_entry.h"

class AuditRepository{
public:
    QVector<AuditEntry> loadAll() const;

    void appendInTransaction(AuditEntry entry);
};
