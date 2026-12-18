/**
 * @file
 * When the marks of a sketch give way because the sketch is too small on screen to read them, and when they come back (R-SKT-046).
 */
#pragma once

#include "dimension_lines.h"
#include "sketch_geometry.h"
#include "sketch_rules.h"

#include <QJsonArray>
#include <QSet>
#include <QString>

/**
 * The thresholds of R-SKT-046, in pixels on screen at 100 % interface scale; scaled() makes them grow with the scale. They are where the
 * developer may tune them after seeing them: nothing else in the app has these numbers.
 */
namespace markRoom {
inline constexpr double GLYPH_GOES = 36;  ///< A glyph is left out while the shortest curve of its rule is shorter (C1),
inline constexpr double GLYPH_COMES = 40; ///< and comes back only at this length (C3).
inline constexpr double SIZE_GOES = 24;   ///< A dimension is left out while what it measures is shorter (C2),
inline constexpr double SIZE_COMES = 28;  ///< and comes back only at this length (C3).
inline constexpr double REACH = 2;        ///< How many glyph boxes from its geometry a glyph may stand; further it is left out (C4).
} // namespace markRoom

/**
 * Remembers which marks are out, so that one whose length is between the two thresholds stays as it was and does not flicker while the
 * member zooms (R-SKT-046 C3). A mark is known by a key, such as the ID of its rule.
 */
class MarkRoom {
public:
    /** Starts a layout of the marks: a key that it does not ask about is forgotten at its end(). */
    void begin() { m_asked.clear(); }
    /** Ends it. */
    void end() { m_out.intersect(m_asked); }
    /** Forgets every mark, as for another sketch. */
    void clear() {
        m_out.clear();
        m_asked.clear();
    }
    /** Whether the mark of a key is out at a length in pixels: below `goes` it is, at `comes` or more it is not, between it stays as it was. */
    bool isOut(const QString &key, double length, double goes, double comes);

private:
    QSet<QString> m_out, m_asked;
};

/**
 * How long the shortest curve that a rule ties is on screen, in pixels; infinite when it ties none. A closed curve, such as a circle, counts
 * by how far it reaches across, as a radius or a diameter does; a point counts as the shortest curve that ends at it, and the point of a
 * curve that has a name, such as its end or its centre, as that curve.
 */
double shortestCurve(const SketchRow &row, const QJsonArray &entities, const SketchSight &sight);
/** How long a shape is on screen, in pixels, as shortestCurve() counts it; infinite for a point. */
double curveOnScreen(const QJsonObject &entity, const SketchSight &sight);
/**
 * How long what a dimension measures is on screen, in pixels: a straight one its distance, a radius or a diameter the diameter, an angle the
 * shorter of its two lines and the length of an arc that arc.
 */
double measuredOnScreen(const DimensionShape &shape, const SketchSight &sight);
