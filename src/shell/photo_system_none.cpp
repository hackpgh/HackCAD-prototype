/**
 * @file
 * For systems whose own readers of pictures HackCAD does not use.
 */
#include "photo_system.h"

#include <QCoreApplication>

#include <functional>

bool photo_system::reads(const QByteArray & /*kind*/) { return false; }

QImage photo_system::read(const QByteArray & /*bytes*/, QString &problem) {
    problem = QCoreApplication::translate("PhotoFile", "The photo is damaged or not complete.");
    return {};
}

QImage photo_system::readExact(const QByteArray & /*bytes*/, const std::function<QString(const QSize &)> & /*refusalFor*/, QString &problem) {
    problem = QCoreApplication::translate("PhotoFile", "The photo is damaged or not complete.");
    return {};
}
