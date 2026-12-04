#pragma once

#include <QString>
#include <QByteArray>

namespace Password {
    constexpr int SaltSize = 16;
    constexpr int HashSize = 32;
    constexpr int Iterations = 600000;

    QByteArray generateSalt();

    QByteArray hash(
        const QString& password,
        const QByteArray& salt,
        int iterations
    );

    bool verify(
        const QString& password,
        const QByteArray& salt,
        const QByteArray& expectedHash,
        int iterations
    );
}