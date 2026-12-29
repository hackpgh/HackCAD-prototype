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
    float size[4], right[4], up[4], back[4], eye[4], pixel[4], cut[4];
};

/** The Paint of the shaders; a device wants each at a multiple of 256 bytes. */
struct alignas(256) PaintData {
    float colour[4], shape[4];
};

/** The Stand of the shaders, at the same steps as a Paint. */
struct alignas(256) StandData {
    float rows[12];
};

/** Which Paint is for what. */
enum Paint : std::uint32_t {
    FACE, HOVER_FACE, SELECTED_FACE, EDGE, HOVER_EDGE, SELECTED_EDGE, HOVER_DOT, SELECTED_DOT, PLANE, PLANE_EDGE, CAP, PAINTS
};

/** The Paints of a body with a colour of its own (View::colours): as it is, hovered and selected; of its edges the same if it is see-through; and of its cut face. */
enum BodyPaint : std::uint32_t { OWN_FACE, OWN_HOVER_FACE, OWN_SELECTED_FACE, OWN_EDGE, OWN_HOVER_EDGE, OWN_SELECTED_EDGE, OWN_CAP, BODY_PAINTS };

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

/** What the display of a view leaves of the opacity of a body: 1 where it draws it as it is. */
float fade_of(const View &view, const std::string &id, const Body &body);

/** The view with the colours that its display gives the bodies; nothing when they keep those they have. */
std::optional<View> dressed(const Scene &scene, const View &view);

/** The View of the shaders for a view of a scene. */
ViewData view_data(const Scene &scene, const View &view);

/**
 * All Paints of a style, at a scale; from PAINTS on two for each layer, its fill and its lines; and from LOOKS on the BodyPaints of each
 * of View::colours, in their order; after them one for each of View::face_colours. The view is one that is dressed().
 */
std::vector<PaintData> paint_table(const Scene &scene, const View &view);

/** The first Stand, for all that is where its mesh has it, and one for each other body of a scene, in their order. */
std::vector<StandData> stand_table(const Scene &scene);

/** Where the Paints of single bodies begin in the table. */
inline constexpr std::size_t LOOKS = PAINTS + 2 * LAYERS;

/** What is marked, hovered before selected. */
std::vector<Marked> marked_items(const Scene &scene, const View &view);

/** The dots for the marked corners. */
Dots corner_dots(const Scene &scene, const std::vector<Marked> &marked);

/** The areas, then the labels, as rectangles. */
std::vector<FlatData> flat_shapes(const View &view);

/** The three origin planes, front (XZ), right (YZ) and top (XY), as squares with this half side; the last one is kept for the next picture. */
std::shared_ptr<const Body> origin_planes(double half);

} // namespace render
