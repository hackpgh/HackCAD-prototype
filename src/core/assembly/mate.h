/**
 * @file
 * A joint of an assembly (M-ASM-2, R-ASM-004, R-ASM-005): what holds two instances together and lets them move. The code says
 * `mate`, people read "Joint"; the joints of woodwork, which cut wood, are the module src/core/joints and have nothing to do with it.
 *
 * Each end names a place in the sub-assembly that the joint belongs to, and what was picked there with its frame, in the axes of the
 * source part: so a joint stays where it is while a shape is worked out, and when its source is gone. With all values at 0 the parts
 * stand as they stood when the joint was made.
 */
#pragma once

#include "core/assembly/instance.h"
#include "core/assembly/solver.h"
#include "core/attach/body.h"
#include "core/json.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace assembly {

/** What a pick is good for: a whole part, a line (a straight edge, the axis of something round), a flat face, or a point. */
enum class Sort { whole, line, plane, point };

/** One of the two sides of a joint. */
struct End {
    std::string place = {};         ///< The IDs of instances from the sub-assembly of the joint inwards: `inst-4/inst-2`.
    std::string on = "part";        ///< `part` for all of it, else `face`, `edge` or `corner`.
    core::attach::PartName name = {}; ///< Of what was picked; empty for a whole part.
    Sort sort = Sort::whole;
    At frame = HERE;                ///< In the axes of the source part; z is the line, or the normal that looks out of the part.
    std::string state = {};         ///< `likely` or `lost` when the pick was not found again; the frame is then the last one. Of a placing also `gone`.

    /** The instance that moves: the first of the place. */
    std::string body() const { return place.substr(0, place.find('/')); }
};

/** One end of what a free movement may reach. */
struct Limit {
    double value = 0;                        ///< In mm or degrees.
    std::optional<json::Value> formula = {}; ///< As Feature::formulas keeps one; nothing for a plain value.
};
struct Limits {
    std::optional<Limit> lowest = {}, highest = {};
};

struct Mate {
    std::string id = {};       ///< `mate-` and a number.
    std::string parent = {};   ///< The ID of the sub-assembly it belongs to; empty in the assembly of the project.
    solver::Type type = solver::Type::fastened;
    End still = {}, moving = {};
    At offset = HERE;          ///< Where the frame of the moving end is in that of the still one, with all values at 0.
    solver::Values values{};   ///< How far it has moved, in the order of solver::freedoms().
    std::array<Limits, 3> limits = {};
    bool automatic = false;    ///< HackCAD made it because two parts touch (R-ASM-006 C6).
    std::string name = {};     ///< As a member called it, such as `Corner`; empty for one named after its two parts.
    json::Object unknown = {}; ///< Fields that a newer HackCAD wrote, kept.
};

/** Its name in files: `fastened`, `revolute`, `slider`, `cylindrical`, `planar` or `ball`. */
std::string_view name_of(solver::Type type);
std::optional<solver::Type> type_named(std::string_view name);
/** What people read: `Fixed` for `fastened`, else the same with a capital. */
std::string said(solver::Type type);
std::string_view name_of(Sort sort);

/** Which free movement of a type has a name; nothing when it has none such. */
std::optional<std::size_t> freedom_named(solver::Type type, std::string_view name);

json::Value to_json(const Mate &mate);
json::Value to_json(const End &end);
json::Value to_json(const Limit &limit);
/** Read what fits `mate_end`, `mate_kept_limit` and `import_place` in the schema; a missing place is that of the axes themselves. */
End end_of(const json::Value &value);
std::optional<Limit> limit_of(const json::Value &value, const char *name);
At numbers_in(const json::Value *value);
/** Reads what fits `mate` in the schema. */
Mate mate_of(const json::Value &value);

} // namespace assembly
