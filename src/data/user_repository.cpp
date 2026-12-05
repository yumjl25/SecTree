#include "user_repository.h"
#include "sql_loader.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <stdexcept>

static void execute(QSqlQuery& q){
    if (!q.exec()){
        throw std::runtime_error(
            q.lastError().text().toStdString()
        );
    }
}

static void prepareQuery(
    QSqlQuery& q,
    const QString& filename)
{
    if (!q.prepare(loadSql(filename))){
        throw std::runtime_error(
            q.lastError().text().toStdString()
        );
    }
}

bool UserRepository::userExists() const{
    QSqlQuery q;

    prepareQuery(q, "user_exists.sql");
    execute(q);

    if (!q.next()){
        throw std::runtime_error(
            "Не удалось проверить наличие пользователя"
        );
    }

    return q.value(0).toBool();
}

std::optional<User> UserRepository::findByLogin(
    const QString& login) const
{
    QSqlQuery q;

    prepareQuery(q, "find_user.sql");
    q.bindValue(":login", login);

    execute(q);

    if (!q.next())
        return std::nullopt;

    User user;

    user.id = q.value(0).toInt();
    user.login = q.value(1).toString();
    user.salt = q.value(2).toByteArray();
    user.passwordHash = q.value(3).toByteArray();
    user.iterations = q.value(4).toInt();
    user.failedAttempts = q.value(5).toInt();
    user.lockedUntil = q.value(6).toDateTime();

    return user;
}

int UserRepository::insertUser(const User& user){
    QSqlQuery q;

    prepareQuery(q, "insert_user.sql");

    q.bindValue(":login", user.login);
    q.bindValue(":salt", user.salt);
    q.bindValue(":password_hash", user.passwordHash);
    q.bindValue(":iterations", user.iterations);

    execute(q);

    if (!q.next()){
        throw std::runtime_error(
            "Не удалось получить ID пользователя"
        );
    }

    return q.value(0).toInt();
}

void UserRepository::resetLoginAttempts(int userId){
    QSqlQuery q;

    prepareQuery(q, "reset_login_attempts.sql");
    q.bindValue(":id", userId);

    execute(q);
}

void UserRepository::registerFailedAttempt(int userId){
    QSqlQuery q;

    prepareQuery(q, "register_failed_attempt.sql");
    q.bindValue(":id", userId);

    execute(q);
}

void UserRepository::changePassword(const User& user){
    QSqlQuery q;

    prepareQuery(q, "change_password.sql");

    q.bindValue(":id", user.id);
    q.bindValue(":salt", user.salt);
    q.bindValue(":password_hash", user.passwordHash);
    q.bindValue(":iterations", user.iterations);

    execute(q);

    if (q.numRowsAffected() != 1){
        throw std::runtime_error(
            "Не удалось изменить пароль"
        );
    }
}