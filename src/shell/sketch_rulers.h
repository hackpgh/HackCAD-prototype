/**
 * @file
 * The rulers of an open sketch (R-SKT-055, SCR-SKETCH-01.E17): what the lines of its grid are worth, along the bottom and the left
 * edge of the view.
 */
#pragma once

#include "drawing.h"
#include "renderer.h"

#include <QColor>
#include <QHash>
#include <QString>

#include <cstddef>
#include <memory>
#include <vector>

class Project;
struct ViewColours;

/** What a ruler writes at an edge of the view. Lengths are in pixels of the screen, from the upper left corner of the view. */
struct RulerLabel {
    QString text;
    bool isAtBottom; ///< Else at the left edge.
    bool isName;     ///< The name of the axis at the end of the edge; else the coordinate of a line.
    double value;    ///< In millimetres from the origin; 0 for a name.
    double line;     ///< Where the line meets the edge, along it; for a name the middle of its box.
    render::Rectangle box;
};

/** How a sketch calls its x (0) or y (1): as the project calls the line of its origin that it is, where the two are the same; else x or y. */
QString axisName(const render::Plane &place, std::size_t axis);

/** Writes the coordinates of the grid lines of a sketch along two edges of the view, and names its axes at their ends. */
class SketchRulers {
public:
    /**
     * Adds the rulers to a picture, over the layers that it has and under those that come later. There are none while the view does
     * not look straight at the plane, as the lines of the grid do not stand on the edges then.
     * @param step between two lines of the grid, in millimetres
     * @param origin the point of the plane that the coordinates count from; lines of the grid go through it
     */
    void draw(render::View &view, const ViewColours &colours, const Project &project, const render::Plane &place, double step,
              const render::Vec2 &origin = {});
    /** What the last picture has, from left to right and from top to bottom at each edge. */
    const std::vector<RulerLabel> &labels() const { return m_labels; }

private:
    /** One of the two edges, for a picture. */
    struct Edge;
    /** Which lines of a grid an edge labels: every one of `every`, as long as the grid is the same. */
    struct Choice {
        double step = 0;
        int every = 0;
    };
    /** What the pictures of the texts were painted for. */
    struct Look {
        QColor ink, paper;
        double scale = 0; ///< Pixels of a unit of the desktop.
        bool operator==(const Look &) const = default;
    };

    void drawEdge(render::View &view, const Project &project, const Edge &edge, double step, Choice &choice);
    void add(render::View &view, const RulerLabel &label) const;
    std::shared_ptr<const render::Image> picture(const RulerLabel &label) const;

    std::vector<RulerLabel> m_labels;
    Choice m_bottom, m_left;
    Look m_look;
    std::shared_ptr<const render::Image> m_ticks[2]; ///< At the left edge, and at the bottom.
    mutable QHash<QString, std::shared_ptr<const render::Image>> m_pictures; ///< By their text; the names are bold.
};
