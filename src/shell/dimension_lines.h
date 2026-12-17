/**
 * @file
 * How a dimension of a sketch is drawn: its lines and arrows in the plane of the sketch, and where its label stands.
 */
#pragma once

#include "drawing.h"
#include "sketch_geometry.h"
#include "vec.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QRectF>
#include <QSizeF>
#include <QString>

#include <array>
#include <optional>
#include <vector>

/** Where a dimension measures, as the core says it: the `drawn_dimension` of the schema. */
struct DimensionShape {
    enum class Form { Straight, Radius, Diameter, Angle, Arc };
    Form form = Form::Straight;
    QString rule;           ///< Empty for one that is not there yet.
    QString text;           ///< Its size, without a unit.
    bool driving = true;
    render::Vec2 from, to, way; ///< Straight: the two places, and along which way it measures.
    render::Vec2 middle;        ///< Otherwise: the centre, or the corner of an angle.
    double radius = 0, start = 0, sweep = 0;
    std::vector<std::array<double, 2>> sides; ///< Of an angle: where its two lines begin and end, from the corner.
    std::optional<render::Vec2> at;           ///< The middle of its label, when somebody has put it there.

};
/** Reads one. */
DimensionShape readDimension(const QJsonValue &drawn);

/** What is there already where dimensions are to be drawn, as it is seen. */
class DimensionRoom {
public:
    /** The shapes of a sketch. */
    DimensionRoom(const QJsonArray &entities, const SketchSight &sight);

    /** Takes a place in the view. */
    void take(const QRectF &box) { m_taken.push_back(box); }
    /** Whether nothing that was taken is there. */
    bool isFree(const QRectF &box) const;
    /** Whether the outline of a shape goes through a box. */
    bool isOnShape(const QRectF &box) const;

    /** A straight dimension line: along a way, how far to the left of the origin, and from where to where. */
    struct Line {
        render::Vec2 way;
        double away = 0, low = 0, high = 0;
    };
    void take(const Line &line) { m_lines.push_back(line); }
    /** Whether no other one runs beside it nearer than a distance in mm. */
    bool isFree(const Line &line, double apart) const;
    /** How far a way goes at most and at least within all shapes; nothing when there are none. */
    std::optional<std::array<double, 2>> reach(const render::Vec2 &way) const;

private:
    struct Outline {
        QRectF box;
        std::vector<QPointF> points;
    };
    std::vector<QRectF> m_taken;
    std::vector<Outline> m_outlines;
    std::vector<Line> m_lines;
    std::vector<render::Vec2> m_corners; ///< Of the box around the shapes, in the sketch.
};

/**
 * Where the middle of the label of a dimension stands: where somebody put it, or beside the shapes and clear of what is there already
 * while there is room. Takes that place and the dimension line.
 * @param label how large it is in the view
 */
render::Vec2 labelPlace(const DimensionShape &shape, const QSizeF &label, const SketchSight &sight, DimensionRoom &room);

/**
 * From the line of a straight dimension to the middle of its label, in the sketch. The text is always level, so it stands beside a line
 * that is upright in the view, on the side of the label, and otherwise breaks the line (R-SKT-032 C4): then this is nothing.
 * @param at where the label is
 */
render::Vec2 besideLine(const DimensionShape &shape, const render::Vec2 &at, const QSizeF &label, const SketchSight &sight);

/** The lines and arrows of a dimension, in the sketch. */
struct DimensionPieces {
    std::vector<std::vector<render::Vec2>> lines;    ///< The dimension line, the extension lines and the leaders.
    std::vector<std::vector<render::Vec2>> dashes;   ///< Thin dashed lines, such as the axis lines of a radius (R-SKT-032 C5).
    std::vector<std::array<render::Vec2, 3>> arrows; ///< The point first.
};
/**
 * Lays out the lines and the arrows of a dimension.
 * @param line a place that its line goes through: where its label stands, less besideLine()
 */
DimensionPieces piecesOf(const DimensionShape &shape, const render::Vec2 &line, const SketchSight &sight);

/**
 * Adds the lines and the arrows of a dimension to a picture. The label goes over them.
 * @param line as piecesOf() has it
 * @param dashed draws the lines as dashes, for one that is not there yet
 */
void drawDimension(render::Drawing &drawing, const DimensionShape &shape, const render::Vec2 &line, const SketchSight &sight, bool dashed = false);
