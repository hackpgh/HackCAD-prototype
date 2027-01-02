/**
 * @file
 * Where something flat goes on a face that a step picks: artwork (model_artwork.cpp) and carvings (model_carving.cpp).
 */
#pragma once

#include "core/eval/plan.h"
#include "core/kernel/face.h"
#include "core/kernel/kernel.h"
#include "core/kernel/relief.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace eval {

kernel::Vec3 across(const kernel::Vec3 &a, const kernel::Vec3 &b);
kernel::Vec3 unit(const kernel::Vec3 &v);

/**
 * The plane as a reader sees it (R-FEAT-029 C5): on a level face from the front, so that the tops of letters point to the back, and
 * on any other with the top of the project up.
 */
kernel::Plane read_plane(const kernel::Vec3 &origin, const kernel::Vec3 &normal);

/** Where it goes on the face: the middle, and how much of the face there is around it. */
struct Room {
    kernel::Plane plane;
    std::optional<kernel::Extent> extent; ///< Of a flat face, from the plane's origin.
};

/** The room on a face of a body, which is `flat` when it is; on any other, about the point `at`, three numbers in JSON. */
kernel::Result<Room> room_of(const Solid &body, const std::vector<std::uint32_t> &faces, const std::optional<kernel::FlatFace> &flat,
                             const std::string &at);

} // namespace eval
