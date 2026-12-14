#include "sql_loader.h"
#include <QFile>
#include <QSqlError>
#include <QCoreApplication>
#include <stdexcept>
#include <QFileInfo>

QString loadSql(const QString& filename){
    QString path = QCoreApplication::applicationDirPath() + "/queries/" + filename;
    if (!QFileInfo::exists(path)){
        path = "/usr/share/sectree/queries/" + filename;
    }

    QFile file(path);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)){
        throw std::runtime_error(("Не удалось открыть SQL-файл: " + path).toStdString());
    }

    QString sql = QString::fromUtf8(file.readAll());

    bool readError = file.error() != QFileDevice::NoError;

    file.close();

    if (readError)
        throw std::runtime_error("Ошибка чтения SQL-файла");

    if (sql.trimmed().isEmpty())
        throw std::runtime_error("SQL-файл пуст");

    return sql;
}

void prepareQuery(QSqlQuery& q, const QString& filename){
    if (!q.prepare(loadSql(filename)))
        throw std::runtime_error(q.lastError().text().toStdString());
}

void execute(QSqlQuery& q){
    if (!q.exec())
        throw std::runtime_error(q.lastError().text().toStdString());
}
