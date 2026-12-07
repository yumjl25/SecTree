#pragma once

#include "data/audit_repository.h"
#include "model/user_role.h"

class AuditService{
private:
    AuditRepository repository;

public:
    void log(
        const QString& actor,
        const QString& action,
        const QString& result,
        std::optional<int> nodeId = std::nullopt
    );

    QVector<AuditEntry> loadAll(UserRole role) const;

    QVector<qint64> checkIntegrity(
        UserRole role
    ) const;
    void logInTransaction(
        const QString& actor,
        const QString& action,
        const QString& result,
        std::optional<int> nodeId = std::nullopt
    );
};