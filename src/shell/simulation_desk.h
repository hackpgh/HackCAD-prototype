/**
 * @file
 * The simulation of a job in the CAM tab (SCR-CAM-03).
 */
#pragma once

#include "cam_job.h"
#include "cam_simulation.h"
#include "simulation_bar.h"
#include "simulation_panel.h"
#include "simulation_player.h"

#include <QJsonArray>
#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>
#include <optional>

class SimulationLayer;
struct ModeHost;

/**
 * Puts the parts of the simulation together: the run in the background, the player, the blank and the bit in the view, the scrubber
 * under it and the panel with what was found. It holds the result of one job, also while another part of CAM is shown.
 */
class SimulationDesk : public QObject {
    Q_OBJECT
public:
    /** `machines` gives the profiles that the member has, as the core takes them. */
    SimulationDesk(const ModeHost &host, std::function<QJsonArray()> machines, QObject *parent);
    ~SimulationDesk() override;

    /** Shows or hides it, for this job; null when there is none. */
    void show(const CamJob *job, bool isOn);
    /** Simulates the shown job, unless there is a result of it as it is now. */
    void simulate();
    /** Stops a run, which then counts as none (SCR-CAM-03 I3). */
    void cancel() { m_run.cancel(); }
    /** Forgets everything, as for another project. */
    void clear();
    /** Goes to the move of a finding and to its place in the view, by its number in the list. */
    void goTo(int finding);

    CamSimulation &run() { return m_run; }
    SimulationPlayer &player() const { return *m_player; }
    SimulationLayer &layer() const { return *m_layer; }
    SimulationPanel &panel() const { return *m_panel; }
    SimulationBar &bar() const { return *m_bar; }
    /** Whether there is a result to play. */
    bool canPlay() const;
    /** Whether the shown job changed after it was simulated (R-CAM-020 C11). */
    bool isOutOfDate() const;

signals:
    void closeWanted();
    void postWanted();
    /** This operation is to be chosen in the list of the job. */
    void operationWanted(const QString &operation);
    /** A result came, or went. */
    void changed();

private:
    void take();
    void refresh();

    const ModeHost &m_host; ///< Of the mode this belongs to.
    std::function<QJsonArray()> m_machines;
    CamSimulation m_run;
    SimulationPlayer *m_player;
    SimulationLayer *m_layer;
    QPointer<SimulationPanel> m_panel;
    QPointer<SimulationBar> m_bar;
    std::optional<CamJob> m_job;
    bool m_isOn = false;
};
