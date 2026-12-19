/**
 * @file
 * The shape that a drawing tool is in the middle of.
 */
#pragma once

#include "vec.h"

#include <QCoreApplication>
#include <QList>
#include <QString>

#include <cstddef>
#include <optional>
#include <vector>

/** A drawing tool of a sketch, with the points of its shape that are placed (R-SKT-008, R-SKT-009). */
struct SketchShape {
    Q_DECLARE_TR_FUNCTIONS(SketchShape)
public:
    /** The name of a size, and whether it is a number of something instead of a length, with the least and the most it can be. */
    struct Size {
        QString name;
        bool isCount = false;
        int least = 0, most = 0;
    };

    QString tool; ///< Such as `line`; empty when none is on.
    std::vector<render::Vec2> points;
    bool centred = false; ///< A rectangle or an arc whose first point is its centre.
    bool tangent = false; ///< The line became an arc from the end of something.
    bool across = false;  ///< A rectangle that reaches from one edge of its face to the opposite one, as a slot (R-SKT-030 C5).

    /** Whether the tool offers to begin at the centre. */
    bool canBeCentred() const { return tool == QLatin1String("rectangle") || tool == QLatin1String("arc"); }
    /** The name that the command draw_shape has for it. */
    QString name() const;
    /** Whether a click at a point joins the spline with its beginning; `reach` is how near that is. */
    bool isClosedBy(const render::Vec2 &point, double reach) const;
    /** How many points it needs; a spline takes as many as there are clicks. */
    std::size_t needed() const;
    /** The sizes that can be typed now, in the order that draw_shape has for them; the sides of a polygon come last. */
    QList<Size> sizes() const;
    /** With one more point, and those that typed sizes make unnecessary; nothing when another one has to be placed first. */
    std::optional<std::vector<render::Vec2>> finished(const render::Vec2 &next, bool allTyped) const;
    /** What the hint bar says. `isGoingOn` is for a line that others came before. */
    QString hint(bool isGoingOn) const;
};
