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

/** How fast a move that cuts goes in mm/min; the numbers have a feed. */
double feed_of(const Move &move, double from_z, const Numbers &numbers);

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
/** What holes ask of a bit, for an operation; returns why they cannot be cut, or nothing. How deep a point goes is exact once the bit is known. */
std::string ask_of_holes(Need &need, const Model &model, const Workpiece &piece, const Operation &operation, const Chosen &chosen, const Bit *bit);
/** Whether an operation is one of these. */
bool is_hole_work(const std::string &type);

/** The flat faces that are the top of the part. */
std::vector<std::uint32_t> top_faces(const Workpiece &piece);
/** Where a bit takes the blank off above some faces: so far beside the part that it goes down beside the blank, wherever the part lies in it. */
Room face_room(const Workpiece &piece, const std::vector<std::uint32_t> &faces, double radius, std::optional<double> depth);
/** Takes the top off: `face`. */
void cut_face(const Shop &shop, const Operation &operation, const Workpiece &piece, const Chosen &chosen, const Bit &bit, Toolpath &result);

/** Draws and carves with a pointed bit: `engrave` and `v_carve`. */
void cut_lines(const Shop &shop, const Operation &operation, const Workpiece &piece, const Chosen &chosen, const Bit &bit, Toolpath &result);
bool is_line_work(const std::string &type);
/** Where the model has the lowest floor of a V-carve; the bit gets down to it where the shape is wide enough. */
std::optional<double> carving_floor(const Workpiece &piece, const Operation &operation);
/** How deep a V-bit goes into the part for a line of this width, in mm. */
double engraved_depth(const Bit &bit, double line);

} // namespace core::cam
