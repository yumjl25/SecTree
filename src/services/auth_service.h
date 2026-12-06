#pragma once

#include "data/user_repository.h"
#include "services/audit_service.h"

enum class LoginResult {
    Success,
    InvalidCredentials,
    Locked
};

class AuthService {
private:
    UserRepository repository;

    void validatePassword(
        const QString& password,
        const QString& confirmation
    ) const;
    AuditService audit;

public:
    bool authorExists() const;

    void registerAuthor(
        const QString& login,
        const QString& password,
        const QString& confirmation
    );

    LoginResult login(
        const QString& login,
        const QString& password,
        bool recordAudit = true
    );

    void changePassword(
        const QString& login,
        const QString& oldPassword,
        const QString& newPassword,
        const QString& confirmation
    );
};