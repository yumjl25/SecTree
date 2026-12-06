#include "audit_repository.h"
#include "sql_loader.h"
#include "crypto/integrity.h"

#include <QSqlDatabase>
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

QVector<AuditEntry> AuditRepository::loadAll() const{
    QSqlQuery q;

    prepareQuery(q, "load_audit.sql");
    execute(q);

    QVector<AuditEntry> entries;

    while (q.next()){
        AuditEntry entry;

        entry.id = q.value(0).toLongLong();

        entry.eventTime = QDateTime(
            q.value(1).toDateTime().date(),
            q.value(1).toDateTime().time(),
            Qt::UTC
        );

        entry.actor = q.value(2).toString();
        entry.action = q.value(3).toString();

        if (!q.value(4).isNull()){
            entry.nodeId = q.value(4).toInt();
        }

        entry.result = q.value(5).toString();
        entry.prevHash = q.value(6).toString();
        entry.entryHash = q.value(7).toString();

        entries.push_back(entry);
    }

    return entries;
}

void AuditRepository::append(AuditEntry entry){
    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction()){
        throw std::runtime_error(
            db.lastError().text().toStdString()
        );
    }

    try {
        QSqlQuery lockQuery;

        if (!lockQuery.exec(loadSql("lock_audit.sql"))){
            throw std::runtime_error(
                lockQuery.lastError().text().toStdString()
            );
        }

        QSqlQuery lastQuery;

        prepareQuery(
            lastQuery,
            "last_audit_hash.sql"
        );

        execute(lastQuery);

        entry.prevHash.clear();

        if (lastQuery.next()){
            entry.prevHash =
                lastQuery.value(0).toString();
        }

        lastQuery.finish();

        entry.eventTime =
            QDateTime::currentDateTimeUtc();

        entry.entryHash =
            Integrity::calculateAuditHash(entry);

        QSqlQuery q;

        prepareQuery(q, "insert_audit.sql");

        q.bindValue(
            ":event_time",
            entry.eventTime.toString(
                "yyyy-MM-dd HH:mm:ss.zzz"
            )
        );

        q.bindValue(":actor", entry.actor);
        q.bindValue(":action", entry.action);

        q.bindValue(
            ":node_id",
            entry.nodeId.has_value()
                ? QVariant(entry.nodeId.value())
                : QVariant()
        );

        q.bindValue(":result", entry.result);

        q.bindValue(
            ":prev_hash",
            entry.prevHash.isEmpty()
                ? QVariant()
                : QVariant(entry.prevHash)
        );

        q.bindValue(
            ":entry_hash",
            entry.entryHash
        );

        execute(q);

        if (!db.commit()){
            throw std::runtime_error(
                db.lastError().text().toStdString()
            );
        }
    }
    catch (...){
        db.rollback();
        throw;
    }
}