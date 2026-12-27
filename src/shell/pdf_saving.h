/**
 * @file
 * Asks where a PDF goes and writes it, for each dialog that makes one.
 */
#pragma once

#include <QByteArray>
#include <QCoreApplication>
#include <QString>

#include <functional>

class Project;
class QWidget;
class Settings;

/** Saves a PDF of a project beside its last export. */
class PdfSaving {
    Q_DECLARE_TR_FUNCTIONS(PdfSaving)
public:
    /** Asks for the file to write, suggested as it is; empty is Cancel. */
    using AskFile = std::function<QString(QWidget &over, const QString &suggested)>;
    /** The file dialog of the system. */
    static QString askSystem(QWidget &over, const QString &suggested);

    /** What became of it: the file, or why it could not be written; neither after Cancel. */
    struct Result {
        QString path, problem;
    };
    /**
     * Asks for a file and writes it, all of it or nothing (A-XCH-1 K1).
     * @param part what of the project it shows; empty for all of it
     * @param bytes makes the file, once there is a place for it
     */
    static Result save(QWidget &over, const Project &project, Settings &settings, const AskFile &ask, const QString &part,
                       const std::function<QByteArray()> &bytes);
};
