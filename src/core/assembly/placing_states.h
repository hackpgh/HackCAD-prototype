/**
 * @file
 * How far the parts of an assembly are placed (R-ASM-012): held completely, free in some directions, or free. Whoever lays parts out
 * by itself asks here which of them it may move, and where to.
 */
#pragma once

#include "core/kernel/motion.h"
#include "core/model.h"

#include <string>
#include <string_view>
#include <vector>

namespace assembly {

enum class State { placed, partly, free };

/** One direction in which a part can still go, against the part that its sub-assembly counts from. */
struct NamedWay {
    std::string name; ///< `left-right`, `up-down`, `in-out`, `slanting`, `turn` or `tilt`.
    bool turns = false;
    kernel::Vec3 way = {};     ///< Along it, or about it.
    kernel::Vec3 through = {}; ///< Of a turn: a point of its axis.
};

struct Stand {
    std::string instance;
    State state = State::free;
    std::vector<NamedWay> ways = {}; ///< Of one that is partly placed.
};

/** All parts and sub-assemblies that stand directly in a sub-assembly, in their order; the empty ID is the assembly of the project. */
std::vector<Stand> states(const core::Model &model, const std::string &parent);

/** `placed`, `partly` or `free`. */
std::string_view name_of(State state);
/** `Placed`, `Partly placed: can slide left and right, and turn` or `Free`. */
std::string words(const Stand &stand);

} // namespace assembly
