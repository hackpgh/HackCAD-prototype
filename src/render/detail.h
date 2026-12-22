/**
 * @file
 * Lighter meshes for the frames in which the camera moves (R-APP-912 C2 to C4, R-APP-024 C3). No graphics device and no Qt.
 */
#pragma once

#include "camera.h"
#include "scene.h"

#include <cstddef>
#include <memory>

namespace render {

/** How many triangles of the model a frame draws at most while the camera moves (R-APP-912 C2). */
inline constexpr std::size_t MOVING_LIMIT = 500000;
/**
 * How far, in pixels, the outline of a lighter mesh may be from that of the full one. Half of the one pixel of R-APP-912 C4, so that
 * where the edge of a pixel falls cannot take it over.
 */
inline constexpr double OUTLINE_PIXELS = 0.5;

/** A lighter version of a body's mesh. */
struct Level {
    std::shared_ptr<const Body> body; ///< With the same numbers of faces, edges and corners as the full one.
    double error = 0;                 ///< How far its points are at most from the full mesh, and those of the full mesh from it, in mm.
};

/** What a moving camera shows of a scene. */
struct Lightened {
    Scene scene;               ///< The same IDs; a body is the full one, or one of its levels; bodies out of view may be left out.
    std::size_t triangles = 0; ///< Of all bodies in it.
    std::size_t lighter = 0;   ///< How many of them are lighter than the full ones.
    double worst = 0;          ///< The largest error of a lighter one, in pixels where it is nearest to the eye.
};

/**
 * The scene as it is drawn while the camera moves. While the bodies in view have no more than `limit` triangles, they are the full
 * ones. Otherwise each in view gets the lightest level whose error is within OUTLINE_PIXELS, and when they still have too many, those
 * smallest on the screen get lighter ones until they fit. Bodies out of view are then left out.
 */
Lightened lighten(const Scene &scene, const Camera &camera, const Size &size, std::size_t limit = MOVING_LIMIT);

} // namespace render
