/**
 * @file
 * The extrude feature (A-EVAL-1, R-FEAT-001, R-FEAT-002).
 */
#pragma once

#include "core/kernel/history.h"
#include "core/naming/names.h"

#include <string>
#include <string_view>
#include <vector>

namespace features {

/** What an extrude is made from. */
struct ExtrudeInputs {
    kernel::Profile profile;
};

/** Which ways an extrude goes from where it starts (R-FEAT-002 C2). */
enum class Direction {
    one_side,      ///< `distance` along the normal, or against it when reversed.
    symmetric,     ///< `distance` in all, half each way.
    two_distances, ///< `distance` one way and `distance2` the other.
};

/** The settings of an extrude. */
struct ExtrudeParams {
    double distance = 0; ///< Along the normal of the profile's plane, in millimetres.
    double taper = 0;    ///< In degrees, from -45 to 45: a positive one makes the section smaller as it goes (C4).
    Direction direction = Direction::one_side;
    double distance2 = 0; ///< The other way, for Direction::two_distances.
    double offset = 0;    ///< Where it starts: this far from the plane, in the way it goes (C3).
    bool reverse = false; ///< Against the normal.
};

/** The solid of an extrude. A pure function: it reads nothing but its inputs and settings, and changes nothing. */
kernel::Result<kernel::Made> evaluate(const ExtrudeInputs &inputs, const ExtrudeParams &params);

/**
 * The names of its faces: `step/line-3/side`, and `step/region(line-1,...)/start` and `end`.
 * @param region the name of the region as it was chosen: a cap keeps it when a piece of the outline is drawn anew
 * @param pieces the IDs of the pieces of each outline, the outer one first, in the order of the profile
 */
naming::FaceNames names(const kernel::Made &made, std::string_view step, const std::string &region,
                        const std::vector<std::vector<std::string>> &pieces);

/** A region of a sketch as an extrude takes it. */
struct Region {
    kernel::Profile profile;
    std::string name;                             ///< As the sketch calls it, such as `region(line-1,line-2,arc-1)`.
    std::vector<std::vector<std::string>> pieces; ///< The IDs of the pieces of each outline, as names() takes them.
};

/** A shape with the names of its faces. */
struct Named {
    kernel::Shape shape;
    naming::FaceNames faces;
};

/** All regions extruded in one step and joined, with the names of their faces (C1). */
kernel::Result<Named> extrude(const std::vector<Region> &regions, const ExtrudeParams &params, std::string_view step);

} // namespace features
