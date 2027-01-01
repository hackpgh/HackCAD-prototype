/**
 * @file
 * What the drawings of circuit boards and of boards with holes share: reading points, and the pens and colours.
 */
#pragma once

#include <QColor>
#include <QJsonArray>
#include <QJsonValue>
#include <QPen>
#include <QPointF>
#include <QPolygonF>

#include <cmath>

namespace board_drawing {

inline const QColor INK(0x25, 0x2b, 0x33);     ///< Outlines and names of parts.
inline const QColor AIRWIRE(0x1f, 0x6f, 0xd0); ///< Free, chosen or next (UXR-ELEC-002).
inline const QColor WRONG(0xc6, 0x28, 0x28);   ///< Only for what will not work.

inline const QColor DOUBT(0xb2, 0x6a, 0x00);   ///< What works otherwise than drawn, such as a gap that a bit cannot cut.

inline QPointF pointOf(const QJsonValue &value) { return {value[0].toDouble(), value[1].toDouble()}; }

inline QPolygonF pointsOf(const QJsonValue &value) {
    QPolygonF result;
    for (const auto &point : value.toArray())
        result << pointOf(point);
    return result;
}

/** Without what binary numbers add to a step, as the values are shown. */
inline double exact(double value) { return std::round(value * 1000) / 1000; }
inline QPointF exact(const QPointF &at) { return {exact(at.x()), exact(at.y())}; }

inline QPen lineOf(const QColor &colour, double width, Qt::PenStyle style = Qt::SolidLine) { return {colour, width, style, Qt::RoundCap, Qt::RoundJoin}; }

} // namespace board_drawing
