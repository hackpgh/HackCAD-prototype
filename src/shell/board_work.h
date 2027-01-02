/**
 * @file
 * The work on a job that mills a circuit board: taking it from its files, and the isolation of its copper (DLG-CAM-07, SCR-CAM-05, R-CAM-035).
 */
#pragma once

#include "apart_reader.h"
#include "board_import_panel.h"
#include "cam_job.h"
#include "height_work.h"
#include "isolation_panel.h"
#include "machine_library.h"
#include "workspace_mode.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>

#include <utility>

class GapLayer;

/**
 * Has the two panels of a circuit board, asks the core about what they show and marks the narrow gaps in the view. It changes nothing
 * in the project itself: the CAM tab sends the commands.
 */
class BoardWork : public QObject {
    Q_OBJECT
public:
    BoardWork(const ModeHost &host, QObject *parent);
    ~BoardWork() override;

    /** Whether this operation has its panel here. */
    static bool isFor(const CamOperation &operation);
    /** The ID of the first isolation of a job; empty when it has none. */
    static QString firstIsolation(const CamJob &job);

    /** Opens the panel for the files of a board. @param machine the ID of the one that is offered first */
    void openImport(const QList<CamMachine> &machines, const QString &machine);
    /** Opens the panel of an isolation. @param machine as its library has it */
    void open(const QString &job, const QString &operation, const QJsonObject &machine);
    void close();
    bool isOpen() const { return m_open != Panel::Nothing; }
    bool isImporting() const { return m_open == Panel::Import; }
    /** The ID of the isolation that is open. */
    QString operation() const;
    /** The last command was done. Whether it imported a board, so that the panel can close. */
    bool finish() { return m_isNew = isImporting(); }
    /** Whether a board was just imported; says so once. */
    bool takeNew() { return std::exchange(m_isNew, false); }
    /** Whether what is open is still there in this job, or in none. */
    bool canStay(const CamJob *job) const;

    /** Whether an answer of the core is awaited. */
    bool isReading() const { return m_files.isRunning() || m_isolations.isRunning() || m_heights->isReading(); }
    /** Asks the core again about what is open. @param bits of the library */
    void ask(const QJsonArray &bits);
    /** Shows what the job says about the open operation. */
    void showJob(const CamJob &job);
    /** Shows or hides the panel, with the workspace. */
    void show(bool isShown);
    /** Takes a bit of the library for the open isolation. */
    void setBit(const QJsonObject &bit);
    /** Shows why the last command was not done. */
    void refuse(const QString &reason);
    QString hint() const;

    BoardImportPanel &files() const { return *m_import; }
    IsolationPanel &isolation() const { return *m_isolation; }
    GapLayer &gaps() const { return *m_gaps; }
    HeightWork &heights() const { return *m_heights; }

signals:
    /** The board is to be imported, or its isolation changed, by this command. */
    void wanted(const QString &command, const QJsonObject &args);
    void cancelled();
    /** The tool library is to be opened for another bit. */
    void libraryWanted();

private:
    enum class Panel { Nothing, Import, Isolation };
    void showGaps();

    Panel m_open = Panel::Nothing;
    QPointer<BoardImportPanel> m_import;
    QPointer<IsolationPanel> m_isolation;
    GapLayer *m_gaps;
    HeightWork *m_heights;
    QString m_job;
    QJsonArray m_bits;
    bool m_isNew = false;
    ApartReader m_files, m_isolations; ///< Last, as they deliver to what is above.
};
