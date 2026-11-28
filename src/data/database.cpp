#include <data/database.h>
#include <QSqlDatabase>
#include <QSqlError>

static QString env(const char* name, const QString& def = QString()){
    return qEnvironmentVariableIsSet(name) ? qEnvironmentVariable(name) : def;
}

bool Database::connect(QString &errorText)
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL");
    db.setHostName(env("DB_HOST", "localhost"));
    db.setPort(env("DB_PORT", "5432").toInt());
    db.setDatabaseName(env("POSTGRES_DB"));
    db.setUserName(env("POSTGRES_USER"));
    db.setPassword(env("POSTGRES_PASSWORD"));

    if (!db.open()) {
        errorText = db.lastError().text();
        return false;
    }
    return true;
}