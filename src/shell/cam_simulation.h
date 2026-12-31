/**
 * @file
 * Simulating a machining job beside the window (R-CAM-020).
 */
#pragma once

#include "latest_job.h"
#include "simulated_job.h"

#include <QByteArray>
#include <QJsonArray>
#include <QObject>
#include <QString>
#include <QTimer>

#include <atomic>
#include <memory>

class Project;
struct hc_simulation;

/**
 * Runs the simulation of a job and keeps the last one. A run that was stopped or failed leaves none: nothing may count as simulated that
 * was not done to the end (R-CAM-020 C12).
 */
class CamSimulation : public QObject {
    Q_OBJECT
public:
    explicit CamSimulation(Project &project, QObject *parent);

    /** Simulates a job as it is now; the one before is given up. False with reason() when the core did not take it. */
    bool start(const QString &job, const QJsonArray &machines);
    /** Stops a run, and nothing is simulated (SCR-CAM-03 I3). */
    void cancel();
    /** Forgets everything, as when another project is opened. */
    void clear();

    bool isRunning() const { return m_run.isRunning(); }
    /** How much of the run is done, from 0 to 1. */
    double progress() const { return m_progress ? m_progress->load() : 0; }
    /** The job that is or was simulated, by its ID; empty for none. */
    const QString &job() const { return m_job; }
    /** What was found; not complete while there is nothing. */
    const SimulatedJob &result() const { return m_result; }
    /** Why there is no result, when the last run ended without one. */
    const QString &reason() const { return m_reason; }
    std::shared_ptr<hc_simulation> simulation() const { return m_result.isComplete ? m_taken : nullptr; }

signals:
    /** A run begins, ends or is given up. */
    void changed();
    void progressed();

private:
    using Share = std::shared_ptr<std::atomic<double>>;
    struct Input {
        std::shared_ptr<hc_simulation> taken;
        Share progress;
    };

    Project &m_project;
    QString m_job, m_reason;
    std::shared_ptr<hc_simulation> m_taken;
    SimulatedJob m_result;
    Share m_progress;
    QTimer m_look;                       ///< Looks how far it is.
    LatestJob<Input, QByteArray> m_run; ///< Last, as it delivers to what is above.
};
