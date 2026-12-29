/**
 * @file
 * A box with six flat sides as the 3D view draws it: its sides and its edges.
 */
#pragma once

#include "renderer.h"

#include <array>
#include <memory>

/** The sides and the edges of a box, for two layers of a picture. */
struct BoxShape {
    std::shared_ptr<const render::Body> sides, edges;
};

/** Builds a box from its corners: bit 0 of their number is x, bit 1 y and bit 2 z. Its edges are dashes this long, in mm, with this gap. */
BoxShape boxShape(const std::array<render::Vec3, 8> &corners, double dash, double gap);
