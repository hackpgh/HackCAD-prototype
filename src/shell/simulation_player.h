/**
 * @file
 * Playing a simulated machining job: which moment of it is shown (R-CAM-021, SCR-CAM-03 E1).
 */
#pragma once

#include "simulated_job.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

#include <functional>
#include <memory>

struct hc_mesh;
struct hc_simulation;

/**
 * Goes through the moments of a simulation at a speed, by single moves or to any place. With reduced motion it shows a moment each second
 * instead of moving (C5); the time that it shows is the same.
 */
class SimulationPlayer : public QObject {
    Q_OBJECT
public:
    enum class Speed { One, Ten, Fifty, Fit };
    static constexpr double FIT = 30; ///< So many seconds take a whole job with Speed::Fit.

    /** @param wantsNoMotion whether motion is reduced; asked again each time it starts. */
    SimulationPlayer(std::function<bool()> wantsNoMotion, QObject *parent);

    /** Shows the start of a job that was simulated. */
    void show(std::shared_ptr<hc_simulation> simulation, const SimulatedJob &job);
    /** Nothing is played any more. */
    void clear();
    bool isShown() const { return m_simulation != nullptr; }
    const SimulatedJob &job() const { return m_job; }
    const SimulatedMoment &moment() const { return m_moment; }
    /** A tile of the blank at this moment. */
    std::shared_ptr<const hc_mesh> tile(quint32 number) const;

    bool isPlaying() const { return m_beat.isActive(); }
    Speed speed() const { return m_speed; }
    void setSpeed(Speed speed);
    /** From the start again when it is at the end. */
    void play();
    void pause();
    void toggle() { isPlaying() ? pause() : play(); }
    /** To the end of the move, or of the one after it when it is there already. */
    void step();
    /** To a moment, in seconds from the start of the job; it plays on from there if it plays. */
    void seek(double seconds);
    /** To the start of the operation after the shown one, or of the one before it. */
    void goToOperation(bool isNext);

signals:
    void moved();
    void stateChanged();

private:
    void go(double seconds);
    void beat();
    double rate() const;

    std::function<bool()> m_wantsNoMotion;
    std::shared_ptr<hc_simulation> m_simulation;
    SimulatedJob m_job;
    SimulatedMoment m_moment;
    Speed m_speed = Speed::Ten;
    double m_from = 0; ///< The moment at which m_since began.
    QElapsedTimer m_since;
    QTimer m_beat;
};
