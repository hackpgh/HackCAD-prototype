/**
 * @file
 * The tools that change what is drawn in a sketch.
 */
#pragma once

#include "project.h"
#include "sketch_canvas.h"
#include "sketch_geometry.h"
#include "sketch_tool.h"
#include "viewport.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QSet>
#include <QString>
#include <QStringList>

#include <optional>
#include <vector>

class QKeyEvent;
class QMouseEvent;
class SketchValues;

/**
 * The tools Fillet, Offset, Trim and Mirror of an open sketch (R-SKT-012 to R-SKT-014, SCR-SKETCH-01.I3 and I8). The core says what
 * each change would be, which is shown until it is made; every change is one step of undo. While T is held, Trim is on top of
 * whatever tool there is.
 */
class SketchEdits : public QObject, public SketchTool {
    Q_OBJECT
public:
    /** Works in a view. The fields are shared with the tools that draw; one of both uses them at a time. */
    SketchEdits(Project &project, Viewport &viewport, SketchValues &values, QObject *parent);

    /** Fillet, Offset, Trim and Mirror. */
    bool has(const QString &tool) const override;
    /** Mirror and Offset begin with the selected shapes. */
    bool takesSelection() const override { return true; }
    /** Trim with T held is on top of every other tool. */
    bool isOnTop() const override { return true; }

    /** Works in a sketch as it is now, or in none. */
    void setSketch(const std::optional<SketchState> &sketch) override;
    /** Switches to a tool, or off when it is on already; `selected` is what it begins with, in the order of the sketch. */
    void use(const QString &tool, const QStringList &selected = {});
    void use(const QString &tool, const SketchSelected &selected) override { use(tool, selected.shapes); }
    void switchOff() override { use({}); }
    /** The tool that is on, with T held `trim`; empty for none. */
    QString active() const override { return m_held ? m_trim : m_tool; }
    /** Whether something is chosen that the next click or Enter goes on with. */
    bool hasBegun() const override { return m_corner || !m_chosen.isEmpty(); }
    /** One step back: what is begun, or else the tool. False when no tool is on. */
    bool escape() override;
    /** Goes on with what is begun, or ends the tool. False when no tool is on. */
    bool enter() override;
    /** Whether T is for this: not in the middle of a shape that another tool draws. */
    void allowHold(bool allowed) { m_canHold = allowed; }
    /** Takes the left button, unless it pans, orbits or is on a control; everything else goes on to the view. */
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;
    /** A click that came through the view. */
    bool click(const QPointF &at) override;
    /** T works with every tool; the other keys are for the sizes. */
    bool key(QKeyEvent &event) override;
    /** Nobody hears then that T goes up. */
    void keysLost() override { hold(false); }
    /** The pointer is elsewhere in the view, or not over it. */
    void hover(const std::optional<QPointF> &at) override;
    /** What the hint bar says. */
    QString hint() const override;
    /** Adds what would be changed. */
    void draw(render::View &view, const ViewColours &colours) override;

signals:
    /** Another tool, or another hint. */
    void changed();
    /** Something that the hint bar should say for a while. */
    void said(const QString &note);

private:
    /** A press that trims, and the drag after it. */
    struct Stroke {
        render::Vec2 last;       ///< How far it went.
        QString group;           ///< One step of undo for all of it.
        QSet<QString> left;      ///< Shapes that it does not touch any more.
        QString why;             ///< Why nothing was done where it began.
        int removed = 0;         ///< Rules.
        bool isStep = false, isOver = false;
    };

    bool is(const char *tool) const { return active() == QLatin1String(tool); }
    bool isOn() const { return !active().isEmpty() && m_sketch; }
    void hold(bool held);
    void clickAt(const QPointF &at);
    void choose(const QPointF &at);
    void chooseCorner(const QPointF &at);
    void chooseChain(const QStringList &entities);
    void finishAt(const QPointF &at);
    bool commit(const QJsonObject &args);
    void drop();
    void refresh();
    void preview();
    QJsonObject sized(const std::optional<render::Vec2> &pointer, QJsonObject &args);
    double rounded(double size, const render::Vec2 &at) const;

    void strokeFrom(const render::Vec2 &point);
    void strokeTo(const render::Vec2 &point);
    void endStroke();
    bool cut(const QString &entity, const render::Vec2 &point);

    QJsonObject ask(const QJsonObject &args) const;
    QJsonObject arguments(const QString &tool, const QStringList &entities, const std::optional<render::Vec2> &point) const;
    QString why(const QJsonObject &answer) const;
    void tell(int removed);
    SketchSight sight() const;
    double reach(const render::Vec2 &at) const;
    std::optional<render::Vec2> under(const QPointF &at);
    std::optional<SketchSpot> cornerNear(const QPointF &at) const;
    QString shapeNear(const QPointF &at, bool onlyLines) const;

    Project &m_project;
    Viewport &m_viewport;
    SketchValues &m_values;
    std::optional<SketchState> m_sketch;
    QString m_tool;
    const QString m_trim = QStringLiteral("trim");
    bool m_held = false;     ///< T is down.
    bool m_canHold = true;
    bool m_letGo = false;    ///< It went up in the middle of a stroke.
    bool m_extends = false;  ///< Shift is down.
    bool m_busy = false;     ///< The project changes by this.

    std::optional<SketchSpot> m_corner; ///< Of the fillet.
    QStringList m_chosen;    ///< What is offset or mirrored.
    bool m_isReady = false;  ///< All that is mirrored is chosen, and the line comes next.
    QPointF m_chosenAt;      ///< Where the click was that began it.
    std::optional<QPointF> m_down;
    bool m_dragged = false;
    std::optional<Stroke> m_stroke;

    std::optional<QPointF> m_at; ///< Where the pointer is.
    std::optional<SketchSpot> m_litCorner;
    QString m_lit;           ///< The shape that a click would take.
    QJsonArray m_preview, m_cut;
};
