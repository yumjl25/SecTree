#pragma once

#include "model/user.h"
#include <optional>

class UserRepository {
public:
    bool userExists() const;

    std::optional<User> findByLogin(
        const QString& login
    ) const;

    int insertUser(const User& user);

    void resetLoginAttempts(int userId);

    void registerFailedAttempt(int userId);

    void changePassword(const User& user);
};