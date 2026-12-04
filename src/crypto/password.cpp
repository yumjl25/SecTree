#include "password.h"

#include <QPasswordDigestor>
#include <QCryptographicHash>
#include <QRandomGenerator>
#include <stdexcept>

QByteArray Password::generateSalt(){
    QByteArray salt(SaltSize, '\0');

    for (int i = 0; i < SaltSize; ++i){
        salt[i] = static_cast<char>(
            QRandomGenerator::system()->bounded(256)
        );
    }

    return salt;
}

QByteArray Password::hash(
    const QString& password,
    const QByteArray& salt,
    int iterations)
{
    if (salt.size() != SaltSize || iterations <= 0){
        throw std::runtime_error(
            "Некорректные параметры хеширования"
        );
    }

    QByteArray result =
        QPasswordDigestor::deriveKeyPbkdf2(
            QCryptographicHash::Sha256,
            password.toUtf8(),
            salt,
            iterations,
            HashSize
        );

    if (result.size() != HashSize){
        throw std::runtime_error(
            "Ошибка хеширования пароля"
        );
    }

    return result;
}

bool Password::verify(
    const QString& password,
    const QByteArray& salt,
    const QByteArray& expectedHash,
    int iterations)
{
    QByteArray actualHash =
        hash(password, salt, iterations);

    if (actualHash.size() != expectedHash.size())
        return false;

    unsigned char difference = 0;

    for (int i = 0; i < actualHash.size(); ++i){
        difference |= static_cast<unsigned char>(
            actualHash[i] ^ expectedHash[i]
        );
    }

    return difference == 0;
}