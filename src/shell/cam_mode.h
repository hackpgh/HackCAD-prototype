/**
 * @file
 * The CAM tab: machining jobs with their machine, blank and zero (SCR-CAM-01, DLG-CAM-01).
 */
#pragma once

#include "apart_reader.h"
#include "cam_job.h"
#include "machine_library.h"
#include "workspace_mode.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>

#include <functional>
#include <optional>

class BitLibrary;
class BlankLayer;
class BoardWork;
class CamBar;
class CamPaths;
class CutPanel;
class JobOverview;
class JobPanel;
class PostDesk;
class MachineDesk;
class SetupWork;
class SimulationDesk;
class ToolLibraryDialog;
class ToolpathLayer;
struct PostReason;

/**
 * Makes the tool Job setup work and fills the CAM tab: its bar, the job with its setups in the properties panel, the blank with its
 * zero and the paths of the bit in the view. A cut has its own panel, with the bit and the speeds, and so has the simulation. The core works out in the background what the jobs are and what a job that is being set up would be.
 */
class CamMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Joins the list of the host. */
    explicit CamMode(const ModeHost &host);
    ~CamMode() override;

    bool isShown() const;
    /** Whether an answer of the core is awaited. */
    bool isReading() const;
    JobPanel &panel() const;
    JobOverview &overview() const;
    /** The job with this ID as it was read last; null for none. */
    const CamJob *jobNamed(const QString &id) const;
    /** Goes to the CAM tab with the isolation of this job open, or of the newest job when the ID is empty. */
    void openJob(const QString &job);
    BlankLayer &layer() const { return *m_layer; }
    ToolpathLayer &lines() const { return *m_lines; }
    CamPaths &paths() const { return *m_paths; }
    MachineLibrary &machines() const { return *m_machines; }
    BitLibrary &bits() const { return *m_bits; }
    CutPanel &cut() const;
    /** The panel Add setup, the turn in the view and the setup sheet. */
    SetupWork &setups() const { return *m_setups; }
    /** The panels of a circuit board: its files, and the isolation of a side. */
    BoardWork &boards() const { return *m_boards; }
    SimulationDesk &simulation() const { return *m_desk; }

    PostDesk &posts() const { return *m_post; }
    /** The setup of a machine. */
    MachineDesk &machineSetup() const { return *m_machineDesk; }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return !m_refused.isEmpty(); }
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    QWidget *bar() const override;
    bool isOpen() const override { return isShown(); }
    bool wantsEscape() const override;
    void escape() override { close(); }
    void projectStarted() override;
    void workspaceLeft() override;

private:
    void open(bool isNew);
    void close();
    void accept();
    void openCut(const QString &operation);
    void planCut(const QString &type);
    void openPanel(bool isCut = true);
    void openSetup(const QString &setup);
    void importBoard();
    void acceptBoard(const QString &command, const QJsonObject &args);
    void acceptSetup(const QString &command, const QJsonObject &args);
    void simulate();
    void post();
    void fix(const PostReason &reason);
    void setClick();
    void takeJawFace();
    QJsonArray selected();
    void acceptCut();
    void openLibrary(const std::function<void(ToolLibraryDialog &)> &start);
    void showMachine();
    void renumber();
    void ask();
    void read();
    void readPaths();
    bool isRebuilding() const;
    /** Whether the view shows the simulated blank instead of the blank and the paths. */
    bool isPlaying() const;
    /** Whether a panel stands in the place of the list of the job. */
    bool isPanelOpen() const;
    QJsonArray machineList() const;
    void take(const QJsonObject &answer);
    void show();
    void showBlank();
    void showChosen();
    void offerStocks();
    const CamJob *job() const;
    bool run(const QString &type, const QJsonObject &args, const QString &group = {});
    void setZero(const QJsonObject &zero);

    const ModeHost m_host;
    QPointer<CamBar> m_bar;
    QPointer<JobOverview> m_overview;
    QPointer<JobPanel> m_panel;
    QPointer<CutPanel> m_cut;
    QPointer<ToolLibraryDialog> m_library;
    SetupWork *m_setups;
    BoardWork *m_boards;
    BlankLayer *m_layer;
    ToolpathLayer *m_lines;
    CamPaths *m_paths;
    MachineLibrary *m_machines;
    BitLibrary *m_bits;
    SimulationDesk *m_desk;
    PostDesk *m_post;
    MachineDesk *m_machineDesk;
    QList<CamJob> m_jobs;
    QString m_job;             ///< The ID of the job that is shown.
    std::optional<QString> m_wanted; ///< The job that openJob() waits for.
    QString m_refused;         ///< Why the last change was not made.
    QJsonObject m_plan;        ///< Of the job that is being set up.
    bool m_isNew = false;      ///< The job that was just made is the one to show.
    bool m_isSettingUp = false;
    bool m_isCutting = false;  ///< The panel of a cut is open.
    bool m_isSimulating = false; ///< The simulation is shown.
    bool m_isRailOpened = false; ///< The panel opened the properties over the view, and closes them again.
    QTimer m_soon;             ///< Several changes in a row are read once.
    ApartReader m_reader, m_planner, m_chooser; ///< Last, as they deliver to what is above.
};
