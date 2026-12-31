/**
 * @file
 * How a blank is turned before a setup, as the core says it, and still pictures of that turn (R-CAM-018).
 */
#pragma once

#include "camera.h"

#include <QJsonObject>
#include <QList>
#include <QString>

#include <array>
#include <optional>

class QPainter;
class QRectF;

/**
 * The blank as it lies before a turn, the axis of the turn and the edges to watch: `picture` of the core's view `setup_turn`. The 3D
 * view, the stills of the panel and the setup sheet all draw this one, so that they cannot show different turns.
 */
struct TurnPicture {
    /** An edge of the blank with a name, on its top before the turn. */
    struct Mark {
        QString edge; ///< `front` or `left`.
        render::Vec3 from, to;
    };
    /** A pin and its hole, on the top of the blank. */
    struct Pin {
        render::Vec3 at;
        double diameter = 0;
    };

    QString kind;     ///< `stays`, `over_x`, `over_y` or `half`.
    QString sentence; ///< The turn in words.
    render::Vec3 low, high, axisFrom, axisTo;
    QList<Mark> marks;
    QList<Pin> pins;

    /** Nothing when the core has no picture, because the blank cannot be placed. */
    static std::optional<TurnPicture> from(const QJsonObject &turn);

    bool isTurned() const { return kind != QLatin1StringView("stays"); }
    /** Where a point of the blank is when it is turned this far, in degrees; 180 is the end of the turn. */
    render::Vec3 turned(const render::Vec3 &point, double degrees) const;
    /** The corners of the blank turned this far: bit 0 of their number is x, bit 1 y and bit 2 z before the turn. */
    std::array<render::Vec3, 8> corners(double degrees) const;
    /** The name of an edge as it is written beside it. */
    static QString nameOf(const Mark &mark);
};

/** Draws the blank turned this far, in black on white or in the colours of the painter's pen and brush, seen from the front and above. */
void drawTurn(QPainter &painter, const QRectF &where, const TurnPicture &picture, double degrees);
