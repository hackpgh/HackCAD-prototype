/**
 * @file
 * Setting the point that a sketch counts from.
 */
#pragma once

#include "sketch_canvas.h"
#include "sketch_geometry.h"
#include "viewport.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QPoint>
#include <QPointF>
#include <QPointer>
#include <QString>

#include <functional>
#include <optional>
#include <utility>

class Project;
class QDialog;
class QMenu;
class SketchPicks;

/**
 * The ways to the origin of an open sketch, R-SKT-056: the right-click menu puts it on the point or the crossing of the grid that was
 * clicked, opens DLG-SKETCH-06 to type where it is, and puts it back to the 0,0 of the plane. Each is one undo step, and nothing that is
 * drawn moves.
 */
class SketchOrigin : public QObject {
    Q_OBJECT
public:
    /** Works in a view. All of these must live longer. */
    SketchOrigin(Project &project, SketchPicks &picks, Viewport &viewport, QObject *parent);
    /** Takes the dialog away with it. */
    ~SketchOrigin() override;

    /** Works in a sketch as it is now, or in none; the dialog closes when the origin that it shows is no longer the one in force. */
    void setSketch(const std::optional<SketchState> &sketch);
    /** What finds the crossing of the grid that is nearest to a point of the sketch. */
    void setGrid(std::function<render::Vec2(const render::Vec2 &)> crossingNear) { m_crossingNear = std::move(crossingNear); }
    /**
     * Adds *Set origin here*, *Set origin…* and *Reset origin* to the menu of a right-click at a place in the view, which opens at a
     * point of the screen: on a point of a shape, on the mark of the origin and on an empty place, but not on a line or a curve.
     */
    void addTo(QMenu &menu, const QPointF &at, const QPoint &point);
    /** Opens DLG-SKETCH-06 beside a point of the screen. */
    void ask(const QPoint &point);

signals:
    void said(const QString &note);

private:
    std::optional<render::Vec2> pointAt(const QPointF &at) const;
    bool isOnMark(const QPointF &at) const;
    SketchSight sight() const;
    bool send(const QJsonObject &args);
    bool sendPoint(const QJsonValue &x, const QJsonValue &y, const QJsonArray &create);
    void set(const render::Vec2 &point);
    void reset();

    Project &m_project;
    SketchPicks &m_picks;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    std::function<render::Vec2(const render::Vec2 &)> m_crossingNear;
    QPointer<QDialog> m_dialog;
};
