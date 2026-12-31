/**
 * @file
 * The check for interference (R-ASM-009): which bodies share volume, which of those are meant to, how close the others come, and which
 * could not be looked at. It works on a copy of the project, so it can run beside a window, and it stops when it is told to.
 */
#pragma once

#include "core/assembly/scene.h"
#include "core/model.h"

#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace assembly {

/** Volume that is less than this, in mm³, and room that is less than this, in mm, is none (C1, C2). */
inline constexpr double LEAST_SHARED = 0.001, TOUCHING = 0.001;

/** Where the sliding joints stand (C6). */
enum class Positions { shown, open, closed };

struct Checking {
    Positions positions = Positions::shown;
    bool references = true; ///< Whether bodies that are only references count too (C5).
};

/** Two bodies. */
struct Pair {
    std::string first, second;           ///< As PlacedBody::id() has them.
    std::string first_name, second_name;
};

/** Two bodies that share volume. */
struct Overlap : Pair {
    double volume = 0; ///< In mm³.
    Box box;           ///< Around what they share.
    std::vector<std::array<Vec3, 3>> triangles; ///< The surface of what they share; none when that would be too many.
    std::string why;   ///< Why they are meant to; empty for a clash.
};

/** How close two bodies come that do not touch. */
struct Nearest : Pair {
    double distance = 0;
    Vec3 at; ///< Between them, about.
};

struct Unchecked {
    std::string id, name;
    std::string reason; ///< A sentence.
};

struct Interference {
    bool placed = false;            ///< Whether it looked at what is placed, or at the parts as they stand in Model.
    std::size_t checked = 0;        ///< Bodies.
    std::vector<Overlap> overlaps;  ///< The largest first.
    std::vector<Overlap> meant;     ///< Those of fits, threads and inserts, the largest first.
    std::optional<Nearest> nearest; ///< Nothing when all touch, or there are not two.
    std::vector<Unchecked> unchecked;
    std::vector<std::string> not_reached; ///< The joints that could not go to their limit, by what they hold.
    std::vector<std::pair<std::string, At>> stand; ///< The placed parts that stand elsewhere for the check (C6), by their id.
    std::string key;                ///< interference_key() of the project it looked at.
};

/** Nothing when it was stopped. */
std::optional<Interference> interference(const core::Model &model, const Checking &what, const std::function<bool()> &stop);

/** Differs when a part, a joint value or a fit is another one (C7). It asks for no shape. */
std::string interference_key(const core::Model &model);

} // namespace assembly
