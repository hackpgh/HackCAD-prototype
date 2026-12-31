/**
 * @file
 * The placings of a project at work (R-ASM-011): what the solver of the joints gets of them, so that joints, links and placings are
 * solved together; how a new one brings its part; and what happens to them when a part goes. No shape is needed for any of it.
 *
 * A placing is a rule of the solver. A part that no joint leads to also gets a link of its own, which lets it shift and turn in the
 * plane of the placing and nothing else: a rigid body on a plane.
 */
#pragma once

#include "core/assembly/mates.h"
#include "core/assembly/placing.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace assembly {

/** Null when there is none with this ID. */
std::shared_ptr<const Placing> find_placing(const core::Model &model, std::string_view id);
/** Takes over a placing with an ID, or adds it. */
void keep(core::Model &model, Placing placing);

/** The ends that a placing moves: the first, or all but the first of a row. */
std::vector<std::size_t> movers(const Placing &placing);
/** The first active placing with an end on a body of a sub-assembly, and where that end is in the sub-assembly. */
struct HeldBy {
    std::shared_ptr<const Placing> placing;
    kernel::Vec3 at;
};
std::optional<HeldBy> held_by(const core::Model &model, const std::string &parent, std::string_view body);
/** Whether a placing moves an instance of a sub-assembly. */
bool moves(const Placing &placing, std::string_view body);

/** One end of a placing on its plane as people look at it: to the right and up. */
struct OnPlane {
    std::array<double, 2> at{};
    std::array<double, 2> way{}; ///< Of length 1: along a line or a face, else a way of its frame.
    bool line = false;           ///< It is a line there, or a face that looks along the plane, and has no front.
    double turn = 0;             ///< Of `way`, in degrees.
};
/** All ends of a placing as they stand, seen from its base; nothing when one of them is not there. */
std::optional<std::vector<OnPlane>> on_plane(const core::Model &model, const Placing &placing);
/** The value that a placing has as its parts stand, in mm or degrees; nothing for a kind without one. */
std::optional<double> measured(const core::Model &model, const Placing &placing);
/** Where a part stands to that of the base, as Spot::seat keeps it. */
std::optional<kernel::Motion> seat_now(const core::Model &model, const Placing &placing, const Spot &spot);

/** Adds the rules of the placings of a sub-assembly to what is held there, and links for the parts that nothing else leads to. */
void hold_placings(const core::Model &model, const std::string &parent, Held &held);
/** Adds a rule that keeps the turn of the parts that only placings hold and that none of them turns. False when there is none. */
bool hold_turns(const core::Model &model, const Held &held, solver::Assembly &assembly);
/** Notes the depth of placed parts after something else has changed it. */
void note_depths(core::Model &model, const std::string &parent);
/** Moves the depth at which placings keep parts that are moved themselves. */
void shift_depths(core::Model &model, const std::vector<std::string> &ids, const kernel::Vec3 &by);

/**
 * Brings the part of a new or changed placing to where it holds it: that part alone if it can, without turning it if it need not; else
 * with all that is free to go along. Where no solution is, all stays and the clash says what is in the way.
 */
std::optional<Clash> bring(core::Model &model, const std::string &id);

/** Holds a part where it stands, against the part that stays still; false when it is that part itself. */
bool lock_here(const core::Model &model, Placing &placing);

/** After a command: takes out the placings whose part is gone, and marks those whose target is. `before` still has their names. */
void settle_placings(const core::Model &before, core::Model &after);

/** A picked thing in words: `Case`, `Screen window` or `the left edge of Case`. */
std::string spot_words(const core::Model &model, const Spot &spot);
/** A whole sentence: `Display is centred on Screen window`. */
std::string words(const core::Model &model, const Placing &placing);
/** The same in quotation marks, as a part of another sentence. */
std::string quoted(const core::Model &model, const Placing &placing);
/** What the history says: `Centre on: Display`. */
std::string short_words(const core::Model &model, const Placing &placing);

} // namespace assembly
