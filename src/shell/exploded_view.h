/**
 * @file
 * The parts of the model pulled apart in the 3D view, and put together again step by step (R-WOOD-012 C2, C5).
 */
#pragma once

#include "scene.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantAnimation>

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class QKeyEvent;
class Viewport;
struct ViewColours;

namespace render {
struct View;
}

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

/** Which way of the build order a key asks for: 1 for right, -1 for left, and 0 for Space; nothing for any other key. */
std::optional<int> buildOrderWay(const QKeyEvent &event);

/**
 * Shows moved copies of the bodies in the viewport; the model knows nothing of it (C6). Either all parts are apart by one share, as the
 * slider has it, or they go in one after another: at the time t the steps before it are in, and the one of this second is on its way.
 * In the assembly they always go one after another, also along the slider (R-ASM-008 C1, C2).
 */
class ExplodedView : public QObject {
    Q_OBJECT
public:
    static constexpr int STEP_TIME = 1000; ///< Milliseconds of one step (C5).

    static constexpr int LONGEST_SWING = 8000; ///< Milliseconds in which swing() is through, however many steps there are.

    /** What it pulls apart. */
    struct Parts {
        std::function<const render::Scene &()> scene;            ///< The bodies in their places.
        std::function<QStringList(const std::string &id)> names; ///< What a step may call a body of the scene, or what it is in.
    };

    /** Pulls the bodies of the project apart. */
    ExplodedView(Viewport &viewport, QObject *parent);
    /** Pulls these parts apart, one after another. */
    ExplodedView(Viewport &viewport, QObject *parent, Parts parts);
    ~ExplodedView() override;

    /** Takes a new order; one that is shown goes on at the same place in it. */
    void setSteps(const QList<BuildStep> &steps);
    const QList<BuildStep> &steps() const { return m_steps; }

    /** All parts apart by this share, 0 together and 1 full. */
    void setShare(double share);
    /** How far apart the slider shows them; while they go in one by one, the share of the steps that are left. */
    double share() const;
    /** Puts all parts together at once, and ends what moves. */
    void together();
    bool isTogether() const { return share() <= 0; }

    /** Plays the steps from where they are, or from the start when all are in; or stops there. */
    void playOrPause();
    /** Goes from together to apart, or the other way; one that is on its way turns round (R-ASM-008 C6). */
    void swing();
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
    /** Colours the part that goes in, or went in last. */
    void tintCurrent(render::View &view, const ViewColours &colours) const;
    /** Space plays, and an arrow does one step; false for any other key. */
    bool key(QKeyEvent &event);
    /** Draws it again, because the bodies are others or stand elsewhere. */
    void refresh() { show(); }

signals:
    /** Something else is shown; also when playing starts or ends. */
    void moved();

private:
    void run(double to, bool plays, int longest = 0);
    void show();
    void tellStep();
    void makeRoom();
    render::Vec3 offsetIn(const QHash<QString, render::Vec3> &offsets, const std::string &id) const;

    Viewport &m_viewport;
    Parts m_parts;
    const bool m_oneByOne; ///< Also along the slider.
    QList<BuildStep> m_steps;
    double m_share = 0;
    std::optional<double> m_time; ///< In steps; nothing while the slider says where the parts are.
    double m_target = 0;
    bool m_plays = false;
    int m_said = -1; ///< The step that was told last.
    bool m_stands = false; ///< The viewport shows parts out of their place.
    QVariantAnimation m_run;
};
