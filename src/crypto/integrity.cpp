#include "integrity.h"
#include <QCryptographicHash>

QString Integrity::calculateNodeHash(
    const Node& node,
    const QString& content)
{
    QString parent = node.parentId.has_value()
        ? QString::number(node.parentId.value())
        : QString();

    QString data =
        QString::number(node.id) + "|" +
        parent + "|" +
        nodeTypeToDb(node.type) + "|" +
        node.title + "|" +
        content;

    QByteArray hash = QCryptographicHash::hash(
        data.toUtf8(),
        QCryptographicHash::Sha256
    );

    return QString::fromLatin1(hash.toHex());
}

QString Integrity::calculateAuditHash(const AuditEntry& entry){
    QString nodeId = entry.nodeId.has_value()
        ? QString::number(entry.nodeId.value())
        : QString();

    QString data =
        entry.eventTime.toUTC().toString(Qt::ISODateWithMs) + "|" +
        entry.actor + "|" +
        entry.action + "|" +
        nodeId + "|" +
        entry.result + "|" +
        entry.prevHash;

    QByteArray hash = QCryptographicHash::hash(
        data.toUtf8(),
        QCryptographicHash::Sha256
    );

    return QString::fromLatin1(hash.toHex());
}