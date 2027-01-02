/**
 * @file
 * Asks where a file goes and writes it, for each part of the window that makes one: a PDF, or the cut list as CSV.
 */
#pragma once

#include <QByteArray>
#include <QCoreApplication>
#include <QString>

#include <functional>

class Project;
class QWidget;
class Settings;

/** Saves a file made from a project beside its last export. */
class FileSaving {
    Q_DECLARE_TR_FUNCTIONS(FileSaving)
public:
    /** Asks for the file to write, suggested as it is; empty is Cancel. */
    using AskFile = std::function<QString(QWidget &over, const QString &suggested)>;
    /** The file dialog of the system, for a PDF. */
    static QString askSystem(QWidget &over, const QString &suggested);
    /** The same for a table that a spreadsheet opens. */
    static QString askSystemForTable(QWidget &over, const QString &suggested);

    /** The same for a drawing that a laser cutter or another CAD program opens, as DXF or SVG by the ending of the suggestion. */
    static QString askSystemForDrawing(QWidget &over, const QString &suggested);

    /** The same for the depth picture of a relief, as PNG (R-CAM-032 C7). */
    static QString askSystemForPicture(QWidget &over, const QString &suggested);

    /** What became of it: the file, or why it could not be written; neither after Cancel. */
    struct Result {
        QString path, problem;
    };
    /**
     * Asks for a file and writes it, all of it or nothing (A-XCH-1 K1).
     * @param part what of the project it shows; empty for all of it
     * @param bytes makes the file, once there is a place for it
     * @param ending of its name
     */
    static Result save(QWidget &over, const Project &project, Settings &settings, const AskFile &ask, const QString &part,
                       const std::function<QByteArray()> &bytes, const QString &ending = QStringLiteral("pdf"));
};
