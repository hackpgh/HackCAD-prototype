/**
 * @file
 * Where a library part fits on a body (R-LIB-005 C1, C2; R-ASM-006 C1 to C3): the work behind the view `part_matches` and behind the
 * offers of the workspace Assembly.
 */
#pragma once

#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::library_commands {

/** One place that a part may take on a body. */
struct Match {
    std::size_t matches = 0; ///< The round pieces of its footprint that sit in a hole.
    int degrees = 0;         ///< About the face's normal.
    std::size_t cut = 0;     ///< The piece that is joined, 1 for the first; 0 for a part that is only seated.
    std::string hole;        ///< The name of the hole; empty for a part that is only seated.
    kernel::Vec3 point;      ///< Where the hole meets the face, or where the part was dropped.
    double piece = 0, bore = 0; ///< The diameters of the two, in mm.
    kernel::Motion place;    ///< Of the part, in the axes of the body.
};

/** What fits on a face, best first. */
struct Matches {
    std::string face;       ///< Its name.
    std::size_t pieces = 0; ///< The round pieces that the part has.
    std::vector<Match> in_holes, seated; ///< `seated`: where it was dropped, in no hole, at each quarter turn.
};

/** A face, and where on it the part was dropped. */
struct Drop {
    std::string body;
    double face = 0;                ///< Its number, the first being 1.
    std::optional<kernel::Vec3> at; ///< In the axes of the body, in mm; nothing: at the middle of the face.
    std::optional<double> reach;    ///< How far from there the rim of a hole may be, in mm; nothing: anywhere.
};

/** Tries the part of a step `library_part` on a face; why not, in words for people. */
std::variant<Matches, std::string> matches_on(const Model &model, const std::string &feature, const Drop &drop);

/** The place and the joint of a match as `insert_part` and `edit_part` take them. */
json::Value place_of(const Match &match);
json::Value joint_of(const Match &match, const std::string &body, const std::string &face);

} // namespace core::library_commands
