/**
 * @file
 * What the files of BoardPaper share among themselves: its steps and limits, and the shapes and distances of what is on the board.
 */
#pragma once

#include "board_drawing.h"

#include <QJsonObject>
#include <QLineF>
#include <QPainterPath>
#include <QPainterPathStroker>

#include <algorithm>
#include <cmath>

namespace board_drawing {

inline constexpr double GRID = 0.5;    ///< Bends snap to this, in mm.
inline constexpr double STEP = 0.1;    ///< What is dragged moves in these steps, in mm.
inline constexpr double LEAST_ZOOM = 0.3, MOST_ZOOM = 200;

inline QJsonArray jsonOf(const QPolygonF &points) {
    QJsonArray result;
    for (const auto &point : points)
        result.append(QJsonArray{point.x(), point.y()});
    return result;
}

inline double rounded(double value, double step) { return std::round(value / step) * step; }

/** All within `radius` of a point, of a line, or of the inside of a polygon. */
inline QPainterPath pathOf(const QPolygonF &points, double radius) {
    QPainterPath path;
    if (points.isEmpty())
        return path;
    if (points.size() == 1) {
        path.addEllipse(points.first(), radius, radius);
        return path;
    }
    path.addPolygon(points);
    if (points.size() > 2)
        path.closeSubpath();
    if (radius <= 0)
        return path;
    QPainterPathStroker stroker;
    stroker.setWidth(2 * radius);
    stroker.setJoinStyle(Qt::RoundJoin);
    stroker.setCapStyle(Qt::RoundCap);
    const auto rim = stroker.createStroke(path);
    return points.size() > 2 ? path.united(rim) : rim.simplified();
}

inline QPainterPath flatPath(const QJsonValue &flat) {
    using namespace Qt::StringLiterals;
    return pathOf(pointsOf(flat["points"_L1]), flat["radius"_L1].toDouble());
}

inline double distance(const QPointF &a, const QPointF &b) { return QLineF(a, b).length(); }

/** The nearest point of a segment. */
inline QPointF nearestOn(const QPointF &from, const QPointF &to, const QPointF &at) {
    const auto along = to - from;
    const double length = QPointF::dotProduct(along, along);
    const double share = length > 0 ? std::clamp(QPointF::dotProduct(at - from, along) / length, 0.0, 1.0) : 0.0;
    return from + share * along;
}

inline bool isTop(const QJsonObject &of, QStringView key) {
    using namespace Qt::StringLiterals;
    return of[key].toString() == "top"_L1;
}

} // namespace board_drawing
