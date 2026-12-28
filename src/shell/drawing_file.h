/**
 * @file
 * Reading an SVG or DXF file for a face, beside the window (R-FEAT-027).
 */
#pragma once

#include "latest_job.h"

#include <QJsonObject>
#include <QMimeData>
#include <QString>
#include <QStringList>

#include <functional>

/** What was read from a drawing file, or why it was not. */
struct DrawingRead {
    QString name;        ///< Of the file, without its folder.
    QString kept;        ///< `drawing` of the commands that put it on a face: the project keeps it and never reads the file again.
    QJsonObject report;  ///< `drawing_report` in the schema.
    QString problem;     ///< Why it cannot be used, with what to do; empty when it can.
};

/**
 * Reads one drawing at a time on a thread of its own, as a file can be large or on a share that is slow: the window goes on meanwhile,
 * and a file asked for later takes the place of the one before.
 */
class DrawingFile {
public:
    /** @param done takes what was read, on the window's thread */
    explicit DrawingFile(std::function<void(const DrawingRead &)> done);

    /** Reads this file. */
    void read(const QString &path);
    /** Forgets the file that is being read. */
    void cancel();
    /** Whether a file is being read. */
    bool isReading() const;

    /** Whether the name of a file ends as those of the drawings that can be read do. */
    static bool canRead(const QString &path);
    /** The drawings among the files that are dragged from another program. */
    static QStringList filesIn(const QMimeData &data);
    /** For the question which file, such as "Drawings (*.svg *.dxf)". */
    static QString filter();

private:
    LatestJob<QString, DrawingRead> m_job;
};
