/**
 * @file
 * The commands that the sketch mode sends to the core.
 */
#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QString>

/** A new ID, for a command or for the group of commands that one undo takes back. */
QString newId();

/** A command as hc_schema.json describes it. */
QByteArray commandText(const QString &type, const QJsonObject &args, const QString &group);
