/**
 * @file
 * Where the shapes of a sketch are, in the sketch and in the view.
 */
#pragma once

#include "camera.h"
#include "drawing.h"
#include "vec.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QPointF>
#include <QString>

#include <optional>
#include <vector>

/** How near a point or a shape the pointer catches it, in pixels at 100 % (R-SKT-010 C2); the tools, the edits and the picks agree. */
inline constexpr double REACH = 8;

/** Two numbers as the core writes them. */
render::Vec2 readPoint(const QJsonValue &numbers);
/** A point as the core reads it. */
QJsonArray writePoint(const render::Vec2 &point);

/** A shape of a sketch as a line through points, so close that no corner can be seen; empty for a point. */
std::vector<render::Vec2> outlineOf(const QJsonObject &entity);

/** A point of a shape that has a name. */
struct SketchSpot {
    QString entity;
    QString at; ///< `start`, `end` or `center`; empty when the shape itself is a point.
    render::Vec2 place;
};
/** The points of a shape that have names. */
std::vector<SketchSpot> spotsOf(const QJsonObject &entity);
/** A shape of a list by its ID; empty when there is none. */
QJsonObject entityOf(const QJsonArray &entities, const QString &id);
/** Where a point of a shape is, when both are there. */
std::optional<render::Vec2> placeOf(const QJsonArray &entities, const QString &entity, const QString &at);

/** How far a point is from a line through points. */
double distanceTo(const std::vector<render::Vec2> &line, const render::Vec2 &point);
/** Whether a point is inside a closed outline. */
bool isInside(const std::vector<render::Vec2> &outline, const render::Vec2 &point);

/** How the plane of a sketch is seen: which point of it is at a place in the view, and the other way round. */
class SketchSight {
public:
    /** A plane seen by a camera in a view of a size. */
    SketchSight(const render::Camera &camera, const render::Size &view, const render::Plane &plane) : m_camera(camera), m_view(view), m_plane(plane) {}

    /** The point of the sketch at a place; nothing when the view looks along the plane, where a small move would be a long way. */
    std::optional<render::Vec2> under(const QPointF &place) const;
    /** Where a point of the sketch is in the view. */
    QPointF seen(const render::Vec2 &point) const;
    /** How many millimetres a pixel of the view is at a point. */
    double pixel(const render::Vec2 &point) const { return m_camera.pixel(m_plane.at(point), m_view); }

private:
    render::Camera m_camera;
    render::Size m_view;
    render::Plane m_plane;
};
