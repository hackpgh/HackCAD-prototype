/**
 * @file
 * The work on the setups of a machining job: the panel Add setup, the turn in the view, the files of a side and the setup sheet (R-CAM-017 to R-CAM-019).
 */
#pragma once

#include "apart_reader.h"
#include "cam_job.h"
#include "file_saving.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>

class SetupPanel;
class SetupSheetDialog;
class TurnLayer;

/** Has the panel of a setup and shows its turn. It changes nothing in the project itself: the CAM tab sends the commands. */
class SetupWork : public QObject {
    Q_OBJECT
public:
    SetupWork(const ModeHost &host, QObject *parent);
    ~SetupWork() override;

    /** Opens the panel for a further setup of a job, or for a setup that is there. @param machine as the core reads it */
    void open(const CamJob &job, const CamSetup *setup, const QJsonObject &machine);
    void close();
    bool isOpen() const { return m_isOpen; }
    /** Whether an answer of the core is awaited. */
    bool isReading() const { return m_turns.isRunning() || m_exports.isRunning(); }
    /** Asks the core again about what is chosen. */
    void ask();
    /** Shows or hides the panel, with the workspace. */
    void show(bool isShown);
    SetupPanel &panel() const;
    TurnLayer &layer() const { return *m_layer; }

    /** Saves the outlines of a side as `dxf` or `svg` (R-CAM-019). */
    void exportSide(const CamJob &job, const CamSetup &setup, const QString &format);
    /** Asks this for the file instead of the system; for tests. */
    void setAskFile(FileSaving::AskFile ask) { m_askFile = std::move(ask); }

    void showSheet(const CamJob &job);

signals:
    /** The setup is to be made or changed by this command. */
    void wanted(const QString &command, const QJsonObject &args);
    void cancelled();
    /** Something went wrong with a file, or there is something to know about it. */
    void said(const QString &words);

private:
    void save(const QJsonObject &made);

    const ModeHost m_host;
    QPointer<SetupPanel> m_panel;
    QPointer<SetupSheetDialog> m_sheet;
    TurnLayer *m_layer;
    FileSaving::AskFile m_askFile;
    QString m_part, m_format; ///< Of the file that is made.
    bool m_isOpen = false;
    ApartReader m_turns, m_exports; ///< Last, as they deliver to what is above.
};
