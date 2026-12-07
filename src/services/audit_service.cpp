#include "audit_service.h"
#include "crypto/integrity.h"

#include <stdexcept>

void AuditService::log(
    const QString& actor,
    const QString& action,
    const QString& result,
    std::optional<int> nodeId)
{
    AuditEntry entry;

    entry.actor = actor;
    entry.action = action;
    entry.result = result;
    entry.nodeId = nodeId;

    repository.append(entry);
}

QVector<AuditEntry> AuditService::loadAll(
    UserRole role) const
{
    if (role != UserRole::Author){
        throw std::runtime_error(
            "Доступ к журналу запрещён"
        );
    }

    return repository.loadAll();
}

QVector<qint64> AuditService::checkIntegrity(
    UserRole role) const
{
    QVector<AuditEntry> entries = loadAll(role);

    QVector<qint64> damagedEntries;

    QString previousHash;

    for (const AuditEntry& entry : entries){
        QString actualHash =
            Integrity::calculateAuditHash(entry);

        if (entry.prevHash != previousHash ||
            entry.entryHash != actualHash)
        {
            damagedEntries.push_back(entry.id);
        }

        previousHash = entry.entryHash;
    }

    return damagedEntries;
}

void AuditService::logInTransaction(
    const QString& actor,
    const QString& action,
    const QString& result,
    std::optional<int> nodeId)
{
    AuditEntry entry;

    entry.actor = actor;
    entry.action = action;
    entry.result = result;
    entry.nodeId = nodeId;

    repository.appendInTransaction(entry);
}