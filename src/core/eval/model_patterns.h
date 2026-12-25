/**
 * @file
 * The steps of patterns, mirrors and combined bodies (R-FEAT-018 to R-FEAT-020, R-FEAT-035), and what plan_of() takes from
 * their features. Only steps.cpp, which lists them in registry(), and the tests use this.
 *
 * A pattern or a mirror repeats either a whole body (`items` is `body`) or steps before it on its body (Step::repeats): it then
 * gets what each of them added and took away, and does that again at each place. Each copy is named by naming::copied(), after
 * the step and the copy: `pattern-9/2,1/…` by its place in the grid, which does not change when the pattern grows; a mirror
 * has the one copy `1`.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/kernel/motion.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace eval::model_patterns {

/** What a pattern says when copies miss the part, such as "2 copies do not touch the part." (SCR-MODEL-11 S3). */
std::string missing_text(std::size_t count);
/** What a merged pattern or mirror says when its copies stay separate (R-FEAT-018 C6, SCR-MODEL-11 S4). */
inline constexpr std::string_view APART = "These bodies do not touch, so they stay separate.";
/** Why a body cannot be made an idler end (R-FEAT-020 C4). */
inline constexpr std::string_view IDLER_WHY = "Works on a copy of a motor mount";

/** Copies of steps or of a body in a grid, around an axis or along a path. */
kernel::Result<Solid> pattern(const Inputs &inputs);
/** Places a pattern onto its body; one of a library part also cuts the part's footprint at every copy (R-LIB-015 C1, C2). */
void place_pattern(Plan &plan, Step step, std::string_view part);
/** Whether a pattern places the original anew too, or takes it away: one fitted evenly, or with a count of 0. */
bool places_all(const Step &step);
/** How many copies a pattern makes with the original and without those switched off; 1 when its counts are not worked out. */
std::size_t copies_of(const Step &step);
/** Takes the kind, the directions, the counts, the axis or the path and what is repeated of a pattern. */
void read_pattern(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** A copy mirrored about a plane, a flat face or the middle of a body. */
kernel::Result<Solid> mirror(const Inputs &inputs);
/** Takes the plane and what is mirrored, or the copy that was kept when it is no longer linked. */
void read_mirror(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
/** A mirror of a body is a body of its own; of steps, it goes onto their body. */
void place_mirror(Plan &plan, Step step, std::string_view part);

/** Joins, cuts or intersects bodies with the body of the step (R-FEAT-035). */
kernel::Result<Solid> combine(const Inputs &inputs);
/** Takes the bodies and how they are combined. */
void read_combine(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
/** Onto the first body; the others, unless they are kept, are part of it from then on. */
void place_combine(Plan &plan, Step step, std::string_view part);

/** A motor mount made an idler end: the bore and the screw holes of the motor become one slot (R-FEAT-020). */
kernel::Result<Solid> idler_end(const Inputs &inputs);
/** Takes the mirror it changes and the slot's sizes. */
void read_idler_end(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

// Shared by the steps of patterns and mirrors (model_patterns.cpp, model_mirrors.cpp).

/** What a repeated step did to its body: the material it added and the material it took away, with their names. */
struct Piece {
    std::optional<Solid> added, removed;
};
/** What each of the repeated steps did; `bad_input` when the step repeats none. */
kernel::Result<std::vector<Piece>> pieces_of(const Inputs &inputs);
/** Does the pieces again after a motion, as the copy with a label; `missed` is set, and the body left, when no piece touches it. */
kernel::Result<Solid> with_copy(const Solid &body, const std::vector<Piece> &pieces, const kernel::Motion &motion,
                                std::string_view step, std::string_view label, bool *missed = nullptr);
/** A whole body after a motion, named as the copy with a label. */
kernel::Result<Solid> copy_of(const Solid &body, const kernel::Motion &motion, std::string_view step, std::string_view label);
/** Joins copies of a body to it one after the other, or keeps them beside it; says when they stay apart. */
kernel::Result<Solid> with_bodies(const Solid &body, const std::vector<Solid> &copies, bool merge);
/** The steps that a feature repeats, into Step::repeats, and their body into references["body"]; or with `items` `body`, the body. */
void take_items(Step &step, const core::Feature &feature, const Plan &plan, std::string_view part);

/** The motor footprint of a body that idler_end() can change: a bore of about 22 mm with four M3 holes on a 31 mm square. */
struct Footprint {
    kernel::Bore bore;
    std::vector<kernel::Bore> screws;
};
/** Finds the footprint; false when the body has none. */
kernel::Result<bool> motor_footprint(const kernel::Shape &shape, Footprint *found = nullptr);

} // namespace eval::model_patterns
