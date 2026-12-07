#include "data/database.h"

#include <QSqlDatabase>
#include <QSqlError>

static QString env(
    const char* name,
    const QString& def = QString())
{
    return qEnvironmentVariableIsSet(name)
        ? qEnvironmentVariable(name)
        : def;
}

void Database::disconnect(){
    if (QSqlDatabase::contains()){
        {
            QSqlDatabase db = QSqlDatabase::database();
            db.close();
        }

        QSqlDatabase::removeDatabase(
            QSqlDatabase::defaultConnection
        );
    }
}

static bool openConnection(
    const QString& username,
    const QString& password,
    QString& errorText)
{
    Database::disconnect();

    QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL");

    db.setHostName(env("DB_HOST", "localhost"));
    db.setPort(env("DB_PORT", "5432").toInt());
    db.setDatabaseName(env("POSTGRES_DB"));
    db.setUserName(username);
    db.setPassword(password);

    if (!db.open()){
        errorText = db.lastError().text();
        return false;
    }

    errorText.clear();
    return true;
}

bool Database::connect(QString& errorText){
    return openConnection(
        env("DB_AUTHOR_USER"),
        env("DB_AUTHOR_PASSWORD"),
        errorText
    );
}

bool Database::connectReader(QString& errorText){
    return openConnection(
        env("DB_READER_USER"),
        env("DB_READER_PASSWORD"),
        errorText
    );
}