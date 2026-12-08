#pragma once

#include <QString>
#include <QSqlQuery>

QString loadSql(const QString& filename);
void prepareQuery(QSqlQuery& q, const QString& filename);
void execute(QSqlQuery& q);
