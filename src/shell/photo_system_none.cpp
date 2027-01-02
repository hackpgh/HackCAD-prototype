/**
 * @file
 * For systems whose own readers of pictures HackCAD does not use.
 */
#include "photo_system.h"

#include <QCoreApplication>

bool photo_system::reads(const QByteArray & /*kind*/) { return false; }

QImage photo_system::read(const QByteArray & /*bytes*/, QString &problem) {
    problem = QCoreApplication::translate("PhotoFile", "The photo is damaged or not complete.");
    return {};
}
