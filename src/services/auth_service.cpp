#include "auth_service.h"
#include "crypto/password.h"

#include <QDateTime>
#include <stdexcept>

bool AuthService::authorExists() const{
    return repository.userExists();
}

void AuthService::validatePassword(
    const QString& password,
    const QString& confirmation) const
{
    if (password.isEmpty()){
        throw std::runtime_error(
            "Пароль не может быть пустым"
        );
    }

    if (password != confirmation){
        throw std::runtime_error(
            "Пароли не совпадают"
        );
    }
}

void AuthService::registerAuthor(
    const QString& login,
    const QString& password,
    const QString& confirmation)
{
    if (authorExists()){
        throw std::runtime_error(
            "Учётная запись автора уже существует"
        );
    }

    QString cleanLogin = login.trimmed();

    if (cleanLogin.isEmpty()){
        throw std::runtime_error(
            "Логин не может быть пустым"
        );
    }

    if (cleanLogin.toUcs4().size() > 64){
        throw std::runtime_error(
            "Логин не должен превышать 64 символа"
        );
    }

    validatePassword(password, confirmation);

    User user;

    user.login = cleanLogin;
    user.salt = Password::generateSalt();
    user.iterations = Password::Iterations;

    user.passwordHash = Password::hash(
        password,
        user.salt,
        user.iterations
    );

    repository.insertUser(user);
}

LoginResult AuthService::login(
    const QString& login,
    const QString& password,
    bool recordAudit)
{
    QString actor = login.trimmed().left(64);

    auto user = repository.findByLogin(login.trimmed());

    if (!user.has_value()){
        if (recordAudit){
            audit.log(
                actor,
                "LOGIN_FAILED",
                "INVALID_CREDENTIALS"
            );
        }

        return LoginResult::InvalidCredentials;
    }

    QDateTime now = QDateTime::currentDateTime();

    if (user->lockedUntil.isValid() &&
        user->lockedUntil > now)
    {
        if (recordAudit){
            audit.log(
                user->login,
                "LOGIN_FAILED",
                "LOCKED"
            );
        }

        return LoginResult::Locked;
    }

    bool valid = Password::verify(
        password,
        user->salt,
        user->passwordHash,
        user->iterations
    );

    if (!valid){
        repository.registerFailedAttempt(user->id);

        auto updatedUser =
            repository.findByLogin(user->login);

        if (updatedUser.has_value() &&
            updatedUser->lockedUntil.isValid() &&
            updatedUser->lockedUntil >
                QDateTime::currentDateTime())
        {
            if (recordAudit){
                audit.log(
                    user->login,
                    "LOGIN_FAILED",
                    "LOCKED"
                );
            }

            return LoginResult::Locked;
        }

        if (recordAudit){
            audit.log(
                user->login,
                "LOGIN_FAILED",
                "INVALID_CREDENTIALS"
            );
        }

        return LoginResult::InvalidCredentials;
    }

    repository.resetLoginAttempts(user->id);

    if (recordAudit){
        audit.log(
            user->login,
            "LOGIN",
            "SUCCESS"
        );
    }

    return LoginResult::Success;
}

void AuthService::changePassword(
    const QString& login,
    const QString& oldPassword,
    const QString& newPassword,
    const QString& confirmation)
{
    validatePassword(newPassword, confirmation);

    LoginResult result = this->login(
        login,
        oldPassword, false
    );

    if (result == LoginResult::Locked){
        throw std::runtime_error(
            "Вход временно заблокирован"
        );
    }

    if (result != LoginResult::Success){
        throw std::runtime_error(
            "Неверный текущий пароль"
        );
    }

    auto user = repository.findByLogin(login.trimmed());

    if (!user.has_value()){
        throw std::runtime_error(
            "Пользователь не найден"
        );
    }

    user->salt = Password::generateSalt();
    user->iterations = Password::Iterations;

    user->passwordHash = Password::hash(
        newPassword,
        user->salt,
        user->iterations
    );

    repository.changePassword(*user);
}