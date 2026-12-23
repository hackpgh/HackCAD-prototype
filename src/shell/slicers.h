/**
 * @file
 * The slicers that an export opens, DLG-EXPORT-01 E8 and I5 (R-XCH-005 C3 to C6).
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

class Settings;

namespace slicers {

/** A slicer that HackCAD writes for. */
struct Slicer {
    QString id;   ///< `bambustudio` or `prusaslicer`, as printer profiles and `export_options` name them.
    QString name; ///< "Bambu Studio".
};

/** Bambu Studio and PrusaSlicer. */
QList<Slicer> known();
/** The name of a slicer; the ID itself when it is not known. */
QString nameOf(const QString &id);
/** The program that the member chose for a slicer, while it is there; else empty. */
QString chosen(const Settings &settings, const QString &id);
/** The program of a slicer on this computer: the one that was chosen, else where it is installed; empty when it is not found. */
QString find(const Settings &settings, const QString &id);
/**
 * Starts a program with files and does not wait for it: an app of macOS through `open`, so that one that runs already takes them.
 * False when it did not start.
 */
bool open(const QString &program, const QStringList &files);

} // namespace slicers
