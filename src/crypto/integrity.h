#pragma once

#include <QString>
#include "model/node.h"
#include "model/audit_entry.h"

namespace Integrity{
    QString calculateNodeHash(const Node& node, const QString& content);
    QString calculateAuditHash(const AuditEntry& entry);
}
