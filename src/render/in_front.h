/**
 * @file
 * Which bodies stand between the eye and some others (R-VIEW-008). Knows nothing of windows, input or graphics.
 */
#pragma once

#include "camera.h"
#include "scene.h"

#include <atomic>
#include <set>
#include <string>

namespace render {

/** What is looked for. */
struct Behind {
    Camera camera;
    Size size;                      ///< Of the view, in pixels.
    double scale = 1;               ///< Pixels per unit of the desktop.
    std::set<std::string> selected; ///< The bodies that should be seen, by their ID.
    std::set<std::string> before;   ///< Those that were found the last time and are still drawn see-through.
};

/**
 * The bodies that hide something of the selected ones on the screen, as far as the plane of a section leaves both.
 *
 * It draws the selected bodies in cells of a pixel, or of a 400th of their longer side when they are large, and looks whether another
 * body is nearer to the eye in one of them. So that nothing flickers when the camera rocks around the place where a body begins to
 * hide them, one that was found before stays until there are about two units of the desktop between the two on the screen, and more
 * the farther it is in front: as much as a turn of one degree moves it. A body has to cover more than the outermost cell to be found.
 *
 * Any thread may ask it of its own copy of a scene whose slice() was made. With `stop` set it returns early, with nothing of use.
 */
std::set<std::string> find_in_front(const Scene &scene, const Behind &wanted, const std::atomic<bool> *stop = nullptr);

} // namespace render
