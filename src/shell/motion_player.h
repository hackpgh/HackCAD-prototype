/**
 * @file
 * Playing a motion study: which moment of it is shown (R-MOT-008, SCR-MOTION-01 E2).
 */
#pragma once

#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QTimer>

#include <functional>
#include <limits>

/**
 * Goes through the time of a study at a speed or to any moment. With reduced motion it shows a moment each second instead of moving
 * (R-MOT-008 C12). It stops at the end, and at the first contact when it comes to it from before (R-MOT-009 C3).
 */
class MotionPlayer : public QObject {
    Q_OBJECT
public:
    static constexpr int STEPS = 12; ///< So many steps take a whole study with reduced motion.
    /** The speeds that can be chosen; 1 is as fast as in reality. */
    static QList<double> speeds() { return {0.25, 0.5, 1, 2, 4}; }

    /** @param wantsNoMotion whether motion is reduced; asked again each time it starts. */
    MotionPlayer(std::function<bool()> wantsNoMotion, QObject *parent);

    /** Another study, at its start; 0 seconds for none. */
    void setLength(double seconds);
    double length() const { return m_length; }
    double seconds() const { return m_seconds; }
    bool isPlaying() const { return m_beat.isActive(); }
    bool wantsNoMotion() const { return m_wantsNoMotion(); }
    double speed() const { return m_speed; }
    void setSpeed(double speed);

    /** Where it stops when it comes to it from before; infinity for nowhere. One that it has passed already counts at once. */
    void setStop(double seconds);
    /** Whether it stands at the stop, which it came to while it played. */
    bool isAtStop() const { return m_isAtStop; }

    /** From the start again when it is at the end. */
    void play();
    void pause();
    void toggle() { isPlaying() ? pause() : play(); }
    /** To a moment; it plays on from there if it plays. */
    void seek(double seconds);
    /** Does what a key does on the scrubber: the arrows a hundredth, the page keys a tenth, Home, End, and Space to play. False for others. */
    bool use(int key);

signals:
    void moved();
    void stateChanged();
    /** It came to the stop while it played. */
    void stopped();

private:
    void go(double seconds);
    void beat();
    void stopThere();

    std::function<bool()> m_wantsNoMotion;
    double m_length = 0, m_seconds = 0, m_speed = 1, m_stop = std::numeric_limits<double>::infinity();
    double m_from = 0;    ///< The moment at which m_since began.
    double m_started = 0; ///< Where Play was pressed, or where the scrubber was moved to since.
    bool m_isAtStop = false;
    QElapsedTimer m_since;
    QTimer m_beat;
};
