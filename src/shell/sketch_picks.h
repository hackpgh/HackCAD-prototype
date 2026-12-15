/**
 * @file
 * Picking and dragging the shapes of a sketch.
 */
#pragma once

#include "project.h"
#include "sketch_canvas.h"
#include "sketch_geometry.h"
#include "viewport.h"

#include <QObject>
#include <QPointF>
#include <QSet>
#include <QString>

#include <cstddef>
#include <optional>
#include <vector>

class QKeyEvent;
class QMouseEvent;

/**
 * What the pointer does in an open sketch while no tool is on, SCR-SKETCH-01.E3: a click selects a shape, with Shift it adds it, and a
 * drag moves a point or a shape as far as its rules allow. A double-click on a spline adds a point to it, and Delete takes away those
 * of its points that are selected (R-SKT-012 C4). What is not on a shape goes on to the view.
 */
class SketchPicks : public QObject {
    Q_OBJECT
public:
    /** Picks in a view. */
    SketchPicks(Project &project, Viewport &viewport, QObject *parent);

    /** Works in a sketch as it is now, or in none. */
    void setSketch(const std::optional<SketchState> &sketch);
    /** Whether clicks and drags are for this now. */
    void setActive(bool active);
    /** The IDs of the shapes that are selected. */
    const QSet<QString> &selected() const { return m_selected; }
    /** Whether a spline, or one of its points, is selected. */
    bool hasSpline() const;
    /** Selects nothing; false when nothing was. */
    bool clear();
    /** Ends a drag and puts everything back; false when there is none. */
    bool cancelDrag();
    /** The pointer is elsewhere in the view, or not over it. */
    void hover(const std::optional<QPointF> &at);
    /** The region that the pointer is in, by its place in SketchState::regions, when it is on no shape. */
    std::optional<std::size_t> region() const { return m_region; }
    /** Adds what is lit and what is selected. */
    void draw(render::View &view, const ViewColours &colours) const;

signals:
    /** selected() is different. */
    void changed();
    /** A shape was selected without adding it to anything. */
    void selectedAlone();
    /** Something that the hint bar should say for a while. */
    void said(const QString &note);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** A shape, or one of its points. */
    struct Pick {
        QString entity;
        std::optional<SketchSpot> spot;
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
    bool press(const QMouseEvent &event);
    bool key(QKeyEvent &event);
    void addPoint(const QString &spline, const QPointF &at);
    void removePoints();
    void drag(const QPointF &at);
    /** Whether everything that is dragged is where it was, because the rules hold it back. */
    bool isHeld() const;
    void select(const QString &entity, bool add);

    Project &m_project;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    bool m_active = false;
    QSet<QString> m_selected;
    std::optional<Pick> m_lit;
    std::optional<std::size_t> m_region;
    std::optional<Drag> m_drag;
};
