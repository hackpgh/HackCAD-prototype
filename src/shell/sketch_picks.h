/**
 * @file
 * Picking and dragging the shapes of a sketch.
 */
#pragma once

#include "project.h"
#include "sketch_canvas.h"
#include "sketch_geometry.h"
#include "sketch_pace.h"
#include "viewport.h"
#include "view_layer.h"

#include <QList>
#include <QObject>
#include <QPointF>
#include <QSet>
#include <QString>
#include <QStringList>

#include <cstddef>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

class QKeyEvent;
class QMouseEvent;

/**
 * What the pointer does in an open sketch while no tool is on, SCR-SKETCH-01.E3: a click selects a shape, or the end or the centre of
 * one when it is on that; with Shift it adds it, and a
 * drag moves a point or a shape as far as its rules allow. A double-click on a spline adds a point to it, and Delete takes away those
 * of its points that are selected (R-SKT-012 C4). A double-click on a text opens it, and Delete removes it (R-SKT-042). A box selects the shapes in it (R-SKT-057 C2). What is not on a shape goes on to the
 * view, which moves the camera.
 */
class SketchPicks : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Picks in a view; a drag runs its moves at the pace of `pace`. */
    SketchPicks(Project &project, SketchPace &pace, Viewport &viewport, QObject *parent);

    /** Works in a sketch as it is now, or in none. */
    void setSketch(const std::optional<SketchState> &sketch);
    /** Whether clicks and drags are for this now. */
    void setActive(bool active);
    /** The shapes and points that are selected, in the order in which they were. */
    const QList<SketchItem> &items() const { return m_items; }
    /** The IDs of the shapes that are selected as a whole. */
    QSet<QString> selected() const;
    /** The shape under the pointer, or one of whose points is; empty when there is none. */
    QString hovered() const { return m_lit ? m_lit->entity : QString(); }
    /** Whether a spline, or one of its points, is selected. */
    bool hasSpline() const;
    /** Whether a text is selected. */
    bool hasText() const;
    /** Selects what is at a place, unless it is selected already; false when nothing is there. */
    bool selectAt(const QPointF &at);
    /** What a click at a place would select; nothing when no shape is in reach. It is there also while the picks are not active. */
    std::optional<SketchItem> itemAt(const QPointF &at) const;
    /** Whether a drag has moved something and is still going on. */
    bool isDragging() const { return m_drag && m_drag->isStep; }
    /** Something that lies over the sketch, so that nothing under it is lit. */
    void setCover(std::function<bool(const QPointF &)> covers) { m_covers = std::move(covers); }
    /** Selects these shapes and nothing else. */
    void selectAll(const QStringList &entities);
    /** Selects nothing; false when nothing was. */
    bool clear();
    /** Ends a drag and puts everything back; false when there is none. */
    bool cancelDrag();
    /** The pointer is elsewhere in the view, or not over it. */
    void hover(const std::optional<QPointF> &at) override;
    /** The region that the pointer is in, by its place in SketchState::regions, when it is on no shape. */
    std::optional<std::size_t> region() const { return m_region; }
    /** Takes the left button on a shape, unless it pans, orbits or is on a control. */
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;
    /** A click on no shape selects nothing. */
    bool click(const QPointF &at) override;
    /** Selects the shapes in a box, and nothing else: those that are in it as a whole, or also those that it crosses. */
    bool box(const render::Rectangle &area, bool crosses) override;
    /** Takes Delete for texts and the points of splines. */
    bool key(QKeyEvent &event) override;
    /** Adds what is lit and what is selected. */
    void draw(render::View &view, const ViewColours &colours) override;

signals:
    /** items() is different. */
    void changed();
    /** A shape was selected without adding it to anything. */
    void selectedAlone();
    /** A drag that moved something is over. */
    void dropped();
    /** A text was double-clicked; `line` is what stands for it. */
    void textWanted(const QString &line);
    /** Something that the hint bar should say for a while. */
    void said(const QString &note);

private:
    /** A shape, or one of its points. */
    struct Pick {
        QString entity;
        std::optional<SketchSpot> spot;
        SketchItem item() const { return {entity, spot ? spot->at : QString()}; }
    };
    /** A drag that is going on. */
    struct Drag {
        Pick pick;
        QPointF pressed;
        render::Vec2 from;          ///< Where that is in the sketch.
        std::vector<SketchSpot> moved; ///< The points that move, where they were.
        QString group;              ///< Empty until the pointer moved far enough.
        bool isStep = false;        ///< Whether the project has something to take back.
    };

    SketchSight sight() const;
    std::optional<Pick> pickAt(const QPointF &at) const;
    void addPoint(const QString &spline, const QPointF &at);
    void removeSelected();
    void drag(const QPointF &at);
    /** Whether everything that is dragged is where it was, because the rules hold it back. */
    bool isHeld() const;
    void select(const SketchItem &item, bool add);

    Project &m_project;
    SketchPace &m_pace;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    bool m_active = false;
    QList<SketchItem> m_items;
    std::function<bool(const QPointF &)> m_covers;
    std::optional<Pick> m_lit;
    std::optional<std::size_t> m_region;
    std::optional<Drag> m_drag;
};
