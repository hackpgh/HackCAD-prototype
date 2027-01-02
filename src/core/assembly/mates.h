/**
 * @file
 * The joints of a project at work (R-ASM-004, R-ASM-005): what the solver gets of a sub-assembly, what becomes of its answer, and what
 * happens to joints when the instances that they name are moved, grouped or deleted. No shape is needed for any of it; the frames of
 * picks come from mate_frames.h. Each sub-assembly is solved on its own, so it is one rigid body where it is placed.
 */
#pragma once

#include "core/assembly/instances.h"
#include "core/assembly/mate.h"
#include "core/assembly/solver.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace assembly {

/** Null when there is none with this ID. */
std::shared_ptr<const Mate> find_mate(const core::Model &model, std::string_view id);

/** What a place in a sub-assembly leads to: the last instance of the way, and where it stands in the first one. */
struct Reached {
    std::shared_ptr<const Instance> instance;
    kernel::Motion in_body;
};
std::optional<Reached> reached(const core::Model &model, const std::string &parent, const std::string &place);

/** The instance of a sub-assembly that stays still: the one that a member chose, else the first; empty when it has none. */
std::string still_in(const core::Model &model, const std::string &parent);

/** The instances and the joints of one sub-assembly as the solver takes them. A joint that names what is not there is left out. */
struct Held {
    solver::Assembly assembly;
    std::vector<std::string> bodies, mates; ///< The IDs, in the order of `assembly.bodies` and of `assembly.links`.
    std::vector<std::string> by;       ///< The placings that the links after those of the joints belong to.
    std::vector<std::string> placings; ///< In the order of `assembly.rules`.

    std::optional<std::size_t> body(std::string_view id) const;
    std::optional<std::size_t> link(std::string_view id) const;
};
Held held(const core::Model &model, const std::string &parent);

/** The sub-assemblies that have joints or placings, each once. */
std::vector<std::string> jointed(const core::Model &model);

/** Takes over where the instances and joints are now. What moved by less than a ten thousandth of a micrometre stays as it is. */
void put(core::Model &model, const Held &held, const solver::Solved &solved);

/** Sets one instance somewhere in its sub-assembly. The joints are not asked. */
void put_body(core::Model &model, const std::string &id, const kernel::Motion &at);

/** Why something about joints cannot be done, with the joints and placings that are in the way. */
struct Clash {
    std::string reason;
    std::vector<std::string> mates = {};
    std::vector<std::string> placings = {};
    std::optional<double> measured = {}; ///< What a placing that was refused has for a value where the parts stand.
};

/** Solves a sub-assembly; the smallest set of joints and placings that disagree when there is no solution, and then nothing changes. */
std::optional<Clash> solve(core::Model &model, const std::string &parent, std::string_view newest = {});

/** The joints and placings of a sub-assembly that contradict each other as they are; nothing when all are held. */
std::optional<Clash> disagreement(const core::Model &model, const std::string &parent);
/** The others of a clash that one is part of, by their IDs and in words; none when it has no part in it. */
struct Against {
    std::vector<std::string> ids;
    std::string words;
};
Against against_one(const core::Model &model, const Clash &clash, const std::string &id);

/**
 * Moves instances of one sub-assembly as far as their joints let them (R-ASM-005 C8). One that others are reckoned from takes along all
 * that is joined to it. Joints that HackCAD made by itself let go of a part that is moved.
 * @param by   in the axes of the sub-assembly
 * @param grip where they were taken, in the same axes: only that point then follows; else they also keep their turn if they can
 */
std::optional<Clash> move(core::Model &model, const std::vector<std::string> &ids, const kernel::Motion &by, const std::optional<kernel::Vec3> &grip = {});

/** What a joint is called: the name that it was given, else such as `Carriage on Rail`; and with the type before it. */
std::string pair_words(const core::Model &model, const Mate &mate);
std::string words(const core::Model &model, const Mate &mate);
/** The name of the last instance of a place. */
std::string name_at(const core::Model &model, const std::string &place);

/** To be called after every command: holds the joints of what may have changed. */
void settle(const core::Model &before, core::Model &after);

/** A value of a free movement with its unit, such as `500 mm` or `90°`. */
std::string value_words(const core::Model &model, std::string_view freedom, double value);

/** Where a driven movement ended before the value that was asked for, and what stops it there: a limit, or parts that cannot go on. */
std::string stopped_words(const core::Model &model, const Held &held, const solver::Way &way, const solver::Solved &solved);

/** What a command did beside what was asked: parts that new limits moved (R-ASM-005 C5), as sentences. */
std::vector<std::string> notices(const core::Model &before, const core::Model &after);

/** Takes out the joints that name an instance that is no longer there, or one place twice. */
void sweep_mates(core::Model &model);

/** Instances became the members of a sub-assembly that stands where they were (R-ASM-002 C2). */
void mates_grouped(core::Model &model, const std::vector<std::string> &ids, const std::string &placed);
/** A sub-assembly was replaced by its members, which may have new IDs (R-ASM-002 C6). `before` still has it. */
void mates_dissolved(core::Model &model, const core::Model &before, const Instance &group, const std::map<std::string, std::string> &became);
/** Instances went from one sub-assembly to another, both given by a way from the project. `before` has them where they were. */
void mates_regrouped(core::Model &model, const core::Model &before, const std::vector<std::string> &ids, const std::string &from, const std::string &into);

} // namespace assembly
