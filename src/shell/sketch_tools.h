/**
 * @file
 * The tools that draw in a sketch.
 */
#pragma once

#include "project.h"
#include "sketch_canvas.h"
#include "sketch_geometry.h"
#include "sketch_glyphs.h"
#include "sketch_shape.h"
#include "sketch_tool.h"
#include "sketch_values.h"
#include "viewport.h"

#include <QCheckBox>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QString>

#include <cstddef>
#include <optional>
#include <vector>

class QKeyEvent;
class QMouseEvent;

/**
 * Draws lines, rectangles, circles, arcs, slots, polygons and ellipses with clicks, drags and typed sizes (R-SKT-008, R-SKT-009), and
 * shows the rules that each gets before it has them (R-SKT-010). While a tool is on, it takes the clicks and some keys of the view;
 * panning, orbiting and zooming go on as before and leave the shape alone.
 */
class SketchTools : public QObject, public SketchTool {
    Q_OBJECT
public:
    /** Tools for a view, which deletes the controls that they put into it; `values` are the fields at the pointer, shared with others. */
    SketchTools(Project &project, Viewport &viewport, SketchValues &values, QObject *parent);
    /** Takes its option out of the view. */
    ~SketchTools() override;

    /** Line, Rectangle, Circle, Arc, Slot, Polygon, Ellipse and Spline. */
    bool has(const QString &tool) const override;
    /** Works in a sketch as it is now; nothing ends the tool. */
    void setSketch(const std::optional<SketchState> &sketch) override;
    /** Switches to a tool: to none when it is on already, or for an empty name. The shape that is not finished is dropped. */
    void use(const QString &tool);
    void use(const QString &tool, const SketchSelected &) override { use(tool); }
    void switchOff() override { use({}); }
    /** The tool that is on; empty for none. */
    QString active() const override { return m_shape.tool; }
    /** Whether a shape, or a chain of lines, has begun. */
    bool isDrawing() const { return !m_shape.points.empty(); }
    bool hasBegun() const override { return isDrawing(); }
    /** One step of Esc: drops the shape, or ends the chain; then switches the tool off. False when there was nothing to do. */
    bool escape() override;
    /** Enter in the view; the same. */
    bool enter() override;
    /** Takes the left button, unless it pans, orbits or is on a control; everything else goes on to the view. */
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;
    /** A click that the view passed on. */
    bool click(const QPointF &at) override;
    /** Ctrl and Alt show what they do at once; the other keys are for the sizes. */
    bool key(QKeyEvent &event) override;
    /** The pointer is elsewhere in the view, or not over it. */
    void hover(const std::optional<QPointF> &at) override;
    /** What the hint bar says. */
    QString hint() const override { return shape().hint(isGoingOn()); }
    /** The signs that can be seen: of the shape that is being drawn, or of the one that was finished last. */
    const std::vector<SketchMark> &marks() const { return m_marks; }
    /** The entities of the shape as it would be with the pointer where it is; none while it cannot be. */
    const QJsonArray &preview() const { return m_preview; }
    /** Adds the shape that is being drawn. */
    void draw(render::View &view, const ViewColours &colours) override;

signals:
    /** Another tool, or another hint. */
    void changed();
    /** Something that the hint bar should say for a while. */
    void said(const QString &note);
    /** A shape was added. */
    void drew();
    /** The shape that was added had a size typed into the fields at the pointer (R-SKT-053 C3). */
    void typedShape();

private:
    /** The end of something in the sketch, or a free place. */
    struct End {
        QString entity, at;
        render::Vec2 place;
    };

    bool isGoingOn() const { return m_chain.size() > 1 && isDrawing(); }
    bool isOn() const { return !active().isEmpty() && m_sketch; }
    void pullTo(const QPointF &at);
    void letGo(const QPointF &at);
    void clickAt(const QPointF &at, bool dragged);
    void place(const render::Vec2 &point);
    bool commit(const std::vector<render::Vec2> &points);
    void goOn(const QJsonObject &made);
    void acceptValues();
    void modifiersAre(Qt::KeyboardModifiers modifiers);
    void drop();
    void refresh();
    void seeAcross();
    void showOption();
    void showValues();
    void showStage();
    bool isCentred() const;
    SketchShape shape() const;
    double reach(const render::Vec2 &at) const;
    SketchSight sight() const;
    std::optional<render::Vec2> under(const QPointF &at);
    std::optional<End> endNear(const QPointF &at) const;
    QJsonObject arguments(const std::vector<render::Vec2> &points) const;

    Project &m_project;
    Viewport &m_viewport;
    SketchValues &m_values;
    QCheckBox *m_option; ///< "From the centre", in a corner of the view.
    std::optional<SketchState> m_sketch;
    SketchShape m_shape;
    std::vector<End> m_chain;       ///< Where the lines started, and where each of them ended.
    std::optional<End> m_from;      ///< What the arc that is drawn with a drag goes on from.
    bool m_across = false;          ///< The rectangle is a slot from one edge of its face to the opposite one.
    bool m_latched = false;         ///< Ctrl was down at the first click.
    static constexpr double SIDES = 6;
    double m_sides = SIDES;         ///< Of the next polygon, in this sketch.
    double m_swept = 0;             ///< How far the pointer went around the centre of an arc, counter-clockwise.
    Qt::KeyboardModifiers m_modifiers;

    std::optional<QPointF> m_down;  ///< Where the button was pressed.
    std::optional<End> m_downEnd;   ///< What was there to go on from.
    bool m_dragged = false, m_twice = false, m_busy = false;
    std::optional<render::Vec2> m_pointer;

    QJsonArray m_preview;
    std::vector<SketchMark> m_marks;
    std::optional<render::Vec2> m_near; ///< The end that a press would go on from.
};
