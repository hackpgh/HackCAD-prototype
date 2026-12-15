#include "sketch_command.h"

#include <QJsonDocument>
#include <QUuid>

QString newId() { return QUuid::createUuid().toString(QUuid::WithoutBraces); }

QByteArray commandText(const QString &type, const QJsonObject &args, const QString &group) {
    QJsonObject command{{QStringLiteral("schema"), 1},
                        {QStringLiteral("id"), newId()},
                        {QStringLiteral("type"), type},
                        {QStringLiteral("args"), args}};
    if (!group.isEmpty())
        command[QStringLiteral("group")] = group;
    return QJsonDocument(command).toJson();
}
