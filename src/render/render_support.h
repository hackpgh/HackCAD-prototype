/**
 * @file
 * What the renderer works out on the processor before the graphics device is told: the view and paint tables, the marked
 * items and the flat shapes (A-REND-1). No WebGPU here.
 */
#pragma once

#include "renderer.h"

#include <array>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace render {

/** The View of the shaders. */
struct ViewData {
    std::array<float, 16> matrix;
    float size[4], right[4], up[4], back[4], eye[4], pixel[4];
};

/** The Paint of the shaders; a device wants each at a multiple of 256 bytes. */
struct alignas(256) PaintData {
    float colour[4], shape[4];
};

/** Which Paint is for what. */
enum Paint : std::uint32_t {
    FACE, HOVER_FACE, SELECTED_FACE, EDGE, HOVER_EDGE, SELECTED_EDGE, HOVER_DOT, SELECTED_DOT, PLANE, PLANE_EDGE, PAINTS
};

/** One rectangle over the model. */
struct FlatData {
    float place[4], colour[4];
};

/** A hovered or selected item that the scene has. */
struct Marked {
    const Item *item;
    bool selected;
};

/** The dots at marked corners, hovered ones first, as segments of no length. */
struct Dots {
    std::vector<Body::Segment> corners;
    std::uint32_t hovered = 0, selected = 0;
};

/** The View of the shaders for a view of a scene. */
ViewData view_data(const Scene &scene, const View &view);

/** All Paints of a style, at a scale, and after them two for each layer: its fill and its lines. */
std::array<PaintData, PAINTS + 2 * LAYERS> paint_table(const View &view);

/** What is marked, hovered before selected. */
std::vector<Marked> marked_items(const Scene &scene, const View &view);

/** The dots for the marked corners. */
Dots corner_dots(const Scene &scene, const std::vector<Marked> &marked);

/** The areas, then the labels, as rectangles. */
std::vector<FlatData> flat_shapes(const View &view);

/** The three origin planes, front (XZ), right (YZ) and top (XY), as squares with this half side; the last one is kept for the next picture. */
std::shared_ptr<const Body> origin_planes(double half);

} // namespace render
