/**
 * @file
 * The lines through zero that an open sketch shows (R-SKT-054, SCR-SKETCH-01.E19): its own x and y, and the lines of the project's
 * origin that lie in its plane.
 */
#pragma once

#include "drawing.h"
#include "renderer.h"

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

struct ViewColours;

/** A line without ends in the plane of a sketch. */
struct SketchAxis {
    /** What it is: an axis of the sketch, also where that lies on a line of the project's origin; else a line of that origin. */
    enum class Kind { x, y, project };

    Kind kind;
    std::size_t colour;  ///< In ViewColours::axes, and the letter of its name: 0 for X, 1 for Y, 2 for Z.
    render::Vec3 through, along; ///< A point of it, and its direction with length 1.
};

/**
 * The axes of a sketch, given by its plane with its origin: always its x and then its y, each named and coloured as the line of the
 * project's origin that it lies on, else as X and Y; then the other lines of the project's origin in the plane (C1 to C3).
 */
std::vector<SketchAxis> axesOf(const render::Plane &place);

/** Draws the axes of a sketch across the whole view, whatever the camera is. */
class SketchAxes {
public:
    /** Adds them to a picture, over what is there already: at most one layer for each colour, without those that are out of sight. */
    void draw(render::View &view, const ViewColours &colours, const render::Plane &place);

private:
    std::array<std::shared_ptr<const render::Body>, 3> m_lines; ///< By colour; null where there are none.
    std::optional<render::Plane> m_place; ///< What they were made for, with the next two.
    render::Camera m_camera;
    render::Size m_size;
};
