#include "sql_loader.h"
#include <QFile>
#include <QCoreApplication>
#include <stdexcept>

QString loadSql(const QString& filename){
    QString path = QCoreApplication::applicationDirPath() + "/queries/" + filename;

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