/**
 * @file
 * The work of an export beside the window: the triangles of the bodies, and the files (R-XCH-001 to R-XCH-005, R-XCH-007).
 */
#pragma once

#include "hackcad/hc_api.h"

#include "scene.h"

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <atomic>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

/** A line where a body is open, in the project's axes. */
struct OpenEdge {
    render::Vec3 from, to;
};

/** A body as it goes into a file. */
struct ExportBody {
    QString id, name;
    QString problem; ///< Why it cannot be exported; empty when it can.
    qint64 triangles = 0;
    std::vector<OpenEdge> openEdges;
    std::shared_ptr<const render::Body> mesh; ///< Its triangles, to draw them.
};

/** The bodies of an export with their triangles, and what the core made of them. */
struct ExportReport {
    std::shared_ptr<hc_export> made; ///< For planExport() and writeExport(); null when the core failed.
    QList<ExportBody> bodies;
    QString problem; ///< Why the core failed.
};

/** What the member chose about the files. */
struct ExportOptions {
    enum class Existing { Ask, Replace, KeepBoth };

    QString project; ///< The names of the files begin with it.
    QString format; ///< `stl`, `3mf`, or a STEP file as `ap242` or `ap214`.
    QString slicer; ///< That a 3MF file is written for: `bambustudio` or `prusaslicer`.
    QString folder;
    bool onePerBody = true;
    bool inInches = false;
    QStringList names; ///< Of the files, without an ending; empty for those that the core gives.
    Existing existing = Existing::Ask;
};

/** A file of an export. */
struct ExportFile {
    QString name;
    QStringList bodies;
    qint64 triangles = 0, size = 0; ///< Of a file of triangles.
    qint64 faces = 0, plainThreads = 0; ///< Of a STEP file; the threads are only shown, and plain holes in it.
    bool exists = false; ///< The folder has one with this name.
};

/** How writing ended. */
struct ExportEnd {
    QList<ExportFile> files; ///< Those that are there now; empty when it was stopped or failed, for then there are none.
    bool stopped = false;
    QString problem; ///< Why it failed, from the core.
    QJsonObject message; ///< What to say when files were written: a message of the core, for sayMessage() (R-APP-027 C2).
};

/** Hears which file is written and how much of it is, from 0 to 1; true stops the export. On the thread of the work. */
using ExportProgress = std::function<bool(std::size_t file, double done)>;

/** What Project::takeExport() is asked for. */
QByteArray exportRequest(const QStringList &bodies, const QString &quality);

/** Makes the triangles of what was taken, on any thread; takes a second for a million of them. */
ExportReport makeExport(const std::shared_ptr<hc_export> &taken, const std::atomic<bool> &stop);

/** The files that would be written, on any thread and at once; nothing when the core refused the options, and then why. */
std::optional<QList<ExportFile>> planExport(hc_export &made, const ExportOptions &options, QString *reason = nullptr);
/** Likewise, with what the core says about the files: messages for sayMessage(), such as a body that is on no plate. */
std::optional<QList<ExportFile>> planExport(hc_export &made, const ExportOptions &options, QString *reason, QList<QJsonObject> &notes);

/** Writes the files, all of them or none, on any thread. */
ExportEnd writeExport(hc_export &made, const ExportOptions &options, const ExportProgress &progress);
