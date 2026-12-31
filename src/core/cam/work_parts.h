/**
 * @file
 * What the works of all kinds of operations share: numbers from settings, one key for one path, and what comes of a path.
 */
#pragma once

#include "core/cam/path.h"
#include "core/cam/space.h"
#include "core/cam/toolpath.h"
#include "core/cam/workpiece.h"
#include "core/eval/key.h"
#include "core/json.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** The distance of two ways as a part of the width of the bit in percent, unless somebody typed another (R-CAM-010 C2). */
inline constexpr double USUAL_STEPOVER = 40;

std::optional<double> number_in(const json::Object &object, const char *name);

/** Lengths this close give the same path; the same shape has them a little different after a change elsewhere in the part. */
double rounded(double value);
/** The same rings, each from its lowest point on and in an order of their own, whichever way the kernel walked around them. */
Space sorted(const Space &room);
void add(eval::Hasher &hash, const std::vector<Ring> &rings);
void add(eval::Hasher &hash, const Cutter &cutter, const Depths &depths);

/** How long a path takes, in seconds. A move through the air counts as fast as the machine may feed, for nobody said how fast it is there. */
std::optional<double> time_of(const Path &path, const Numbers &numbers, const Limits &limits);

/** The numbers of an operation, with what somebody typed. */
Numbers numbers_of(const Shop &shop, const Operation &operation, const Bit &bit);
/** Why the bit has no depth for a pass, or one that is deeper than it cuts (R-CAM-010 C3); empty when it has a good one. */
std::string depth_problem(const Shop &shop, const Bit &bit, const Numbers &numbers);

/** Whether something that stays matters: not where the bit runs out over the side of the part, and beside a contour only at its wall. */
bool matters(const Floor &floor, const Unreached &one);

/** Says something once. */
void warn(Toolpath &result, std::string text);
/** Adds a path that is ready; false, and nothing added, when it was stopped or has a problem. */
bool take_path(Toolpath &result, const Shop &shop, const std::shared_ptr<const Path> &path);

/** Makes holes: `drill`, `peck_drill`, `spot`, `tap`, `bore` and `countersink`. What is wrong goes to `problem` of the result. */
void cut_holes(const Shop &shop, const Operation &operation, const Workpiece &piece, const Chosen &chosen, const Bit &bit, Toolpath &result);
/** What holes ask of a bit, for a kind of operation; returns why they cannot be cut, or nothing. */
std::string ask_of_holes(Need &need, const Model &model, const Workpiece &piece, const std::string &type, const Chosen &chosen);
/** Whether an operation is one of these. */
bool is_hole_work(const std::string &type);

/** Takes the top off: `face`. */
void cut_face(const Shop &shop, const Operation &operation, const Workpiece &piece, const Chosen &chosen, const Bit &bit, Toolpath &result);

/** Draws and carves with a pointed bit: `engrave` and `v_carve`. */
void cut_lines(const Shop &shop, const Operation &operation, const Workpiece &piece, const Chosen &chosen, const Bit &bit, Toolpath &result);
bool is_line_work(const std::string &type);

} // namespace core::cam
