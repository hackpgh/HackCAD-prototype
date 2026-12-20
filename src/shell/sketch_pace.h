/**
 * @file
 * When the model is rebuilt while a shape of an open sketch is dragged (R-HIST-016 C3, C4; R-HIST-017).
 */
#pragma once

#include <QByteArray>
#include <QObject>
#include <QTimer>

class Project;

/**
 * Runs each move of a drag at once, so that the sketch follows the pointer whatever the model takes (C4), and asks for the rebuild
 * 150 ms after the pointer last moved and when the drag ends (C3). A rebuild that takes more than a second to reach the screen makes it
 * wait for the end of the drag alone, with a hint (R-HIST-017 C1 to C3); two in a row of less than half a second, or opening a sketch,
 * bring the pauses back (C4).
 */
class SketchPace : public QObject {
    Q_OBJECT
public:
    static constexpr int PAUSE = 150; ///< Milliseconds of rest after which a drag is rebuilt (R-HIST-016 C3).
    static constexpr int SLOW = 1000; ///< A rebuild that took longer than this makes the drags wait for their end (R-HIST-017 C2).
    static constexpr int FAST = 500;  ///< Two rebuilds in a row quicker than this bring the pauses back (C4).

    /** Rebuilds the model of this project, which must live longer. */
    explicit SketchPace(Project &project, QObject *parent = nullptr);

    /** One move of a drag: runs the command now, and its rebuild after a pause; false when it was refused. */
    bool move(const QByteArray &command);
    /** The drag has ended, or was given up: asks for the rebuild that waits, if any. */
    void release();
    /** A sketch opens: the pauses again (C4). */
    void reset();

    /** Whether drags are rebuilt only when they end, for a large part (R-HIST-017 C2). */
    bool isOnRelease() const { return m_onRelease; }
    /** How many rebuilds it asked for; for tests. */
    int requests() const { return m_requests; }

signals:
    /** It asked for a rebuild. */
    void requested();
    /** isOnRelease() is different. */
    void changed();

private:
    void request();
    void measured(qint64 milliseconds);
    void setOnRelease(bool onRelease);

    Project &m_project;
    QTimer m_pause;
    bool m_waits = false;     ///< A move ran whose rebuild was not asked for.
    bool m_asked = false;     ///< It asked for the rebuild that the project shows next.
    bool m_onRelease = false;
    int m_fast = 0;           ///< Quick rebuilds in a row while on release.
    int m_requests = 0;
};
