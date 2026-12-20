/**
 * @file
 * A section through a mesh: the lines where a plane cuts its triangles, as the Shell tool shows them (R-FEAT-013 C4). Needs neither
 * Qt nor a graphics device.
 */
#pragma once

#include "drawing.h"
#include "scene.h"

#include <cstdint>
#include <utility>
#include <vector>

namespace render {

/** The pieces of lines where a plane cuts a mesh, in millimetres from the origin of the plane along its x and y. */
struct Section {
    std::vector<std::pair<Vec2, Vec2>> pieces;
    Vec2 low, high; ///< The box around the pieces; both zero when there are none.
};

/** The plane through the middle of a box seen from the front: x to the right, y up (+Z), its normal towards the eye. */
Plane middle_front(const Bounds &bounds);

/** Where a plane cuts the triangles of a body, but for those of the faces left out (by face number), as those a shell opens. */
Section section(const Body &body, const Plane &plane, const std::vector<std::uint32_t> &leave_out = {});

/** Adds the pieces of another section of the same plane to one, and widens its box around them. */
void join(Section &into, const Section &more);

/** Where the pieces of a section cross the line at this height, from left to right; where two pieces meet on it, once. */
std::vector<double> crossings(const Section &section, double height);

} // namespace render
