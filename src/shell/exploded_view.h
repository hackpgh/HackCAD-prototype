/**
 * @file
 * The parts of the model pulled apart in the 3D view, and put together again step by step (R-WOOD-012 C2, C5).
 */
#pragma once

#include "scene.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantAnimation>

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

class Viewport;

/** A step of the build order, as the view `build_order` gives it: a part, and how it goes on what is there already. */
struct BuildStep {
    QString body, name;
    QString onto;        ///< The part that it is joined to; empty for the first one.
    QString warning;     ///< Why it cannot be moved in; empty when it can.
    QStringList with;    ///< The screws that travel with it.
    render::Vec3 own;    ///< How far it moves by itself when it goes in.
    render::Vec3 offset; ///< Where it is with all parts apart: `own` and the way of the part that it goes on.

    bool operator==(const BuildStep &other) const {
        return body == other.body && name == other.name && onto == other.onto && warning == other.warning && with == other.with &&
               render::length(own - other.own) == 0 && render::length(offset - other.offset) == 0;
    }
};

/** Reads the steps of the view `build_order`. */
QList<BuildStep> buildSteps(const QJsonObject &answer);

/**
 * Shows moved copies of the bodies in the viewport; the model knows nothing of it (C6). Either all parts are apart by one share, as the
 * slider has it, or they go in one after another: at the time t the steps before it are in, and the one of this second is on its way.
 */
class ExplodedView : public QObject {
    Q_OBJECT
public:
    static constexpr int STEP_TIME = 1000; ///< Milliseconds of one step (C5).

    ExplodedView(Viewport &viewport, QObject *parent);
    ~ExplodedView() override;

    /** Takes a new order; one that is shown goes on at the same place in it. */
    void setSteps(const QList<BuildStep> &steps);
    const QList<BuildStep> &steps() const { return m_steps; }

    /** All parts apart by this share, 0 together and 1 full. */
    void setShare(double share);
    /** How far apart the slider shows them; while they go in one by one, the share of the steps that are left. */
    double share() const;
    /** Puts all parts together at once, and ends what moves. */
    void together() { setShare(0); }
    bool isTogether() const { return share() <= 0; }

    /** Plays the steps from where they are, or from the start when all are in; or stops there. */
    void playOrPause();
    /** Stops where it is. */
    void pause();
    /** Whether the steps are played, not a single one. */
    bool isPlaying() const { return m_plays && isMoving(); }
    /** Whether a part is on its way. */
    bool isMoving() const { return m_run.state() == QAbstractAnimation::Running; }
    /** The next step (1) or the one before (-1); one that is on its way is finished first. */
    void step(int way);

    /** The step whose part goes in or went in last; -1 when none did. */
    int current() const;
    /** Where the part of a step is now, from its place in the model. */
    render::Vec3 offsetOf(qsizetype step) const;

signals:
    /** Something else is shown; also when playing starts or ends. */
    void moved();
    /** The parts are about to come apart, which needs more room. */
    void leaving();

private:
    void run(double to, bool plays);
    void show();

    Viewport &m_viewport;
    QList<BuildStep> m_steps;
    double m_share = 0;
    std::optional<double> m_time; ///< In steps; nothing while the slider says where the parts are.
    double m_target = 0;
    bool m_plays = false;
    bool m_stands = false; ///< The viewport shows the copies.
    QVariantAnimation m_run;

    struct Copy {
        std::shared_ptr<const render::Body> of, body;
        render::Vec3 by;
    };
    std::unordered_map<std::string, Copy> m_copies; ///< Those that were shown last, as most of them stay from picture to picture.
};
