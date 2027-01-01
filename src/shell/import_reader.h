/**
 * @file
 * Reading a file to import in a process of its own (R-XCH-006 C5, C6).
 *
 * The STEP reader of the geometry kernel can crash on a damaged file, and cannot always be stopped. So the app starts itself once more
 * with IMPORT_ARGUMENT to read the file: a crash there is a message here and costs no work, and to stop is to end that process.
 */
#pragma once

#include "hackcad/hc_api.h"

#include "scene.h"

#include <QJsonObject>
#include <QString>

#include <functional>
#include <memory>

/** What a file holds, as `import_report` in hc_schema.json says it. */
struct ImportReport {
    enum class Format { Step, Stl, Obj, ThreeMf };

    QString file; ///< Its name, without a folder.
    Format format = Format::Step;
    qint64 parts = 0, bodies = 0;
    qint64 surfaces = 0;            ///< Bodies that are not closed.
    double x = 0, y = 0, z = 0;     ///< The size, in millimetres for STEP and else in the numbers of the file.
    double unit = 0;                ///< Millimetres in one number of the file, when the file says it; else 0.
    qint64 faces = 0, failed = 0;   ///< Of a STEP file, and how many of those could not be read.
    qint64 triangles = 0;

    bool isMesh() const { return format != Format::Step; }
};

/** How reading a file ended. */
struct ImportRead {
    std::shared_ptr<hc_import> import; ///< Null when it was not read.
    ImportReport report;
    std::shared_ptr<const render::Body> mesh; ///< To draw it, one unit of the file a unit.
    QString problem;                          ///< Why it was not read; empty when it was, or was stopped.
};

/** How reading the file of a circuit board ended (R-ELEC-020). */
struct BoardRead {
    QJsonObject file; ///< The argument `file` of `link_board` and `reload_board` in hc_schema.json; empty when it was not read.
    QString problem;  ///< As in ImportRead.
};

/** Hears how much of the file is read, from 0 to 1; true stops it. On the thread that reads. */
using ImportProgress = std::function<bool(double done)>;

/** The one argument with which the app reads a file for another process, and does nothing else. */
inline constexpr char IMPORT_ARGUMENT[] = "--read-import";

/**
 * What the app does with IMPORT_ARGUMENT, before anything of Qt's windows starts: takes the path of the file and of an answer from
 * the standard input, reads the one, writes the other, and says on the standard output how far it is.
 * @return the exit code: 0 when there is an answer
 */
int serveImport();

/**
 * Reads a file in a process of its own; on any thread but the window's, for it waits.
 * @param program the app, or another that calls serveImport()
 */
ImportRead readImport(const QString &path, const QString &program, const ImportProgress &progress);

/** The same for a board, a `.kicad_pcb` file or a STEP file that stands for one. */
BoardRead readBoard(const QString &path, const QString &program, const ImportProgress &progress);

/** Reads what hc_read_import() gave, in this process. For readImport() and for tests. */
ImportRead importOf(const std::shared_ptr<hc_import> &import);
