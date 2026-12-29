/**
 * @file
 * What an assembly is made of (M-ASM-1, R-ASM-001, R-ASM-002): instances, each a source and a place, and sub-assemblies, each a name.
 * An instance never holds geometry. What a sub-assembly contains are the instances that name it as their parent; it can itself be the
 * source of instances, so one sub-assembly can stand at several places.
 */
#pragma once

#include "core/json.h"

#include <array>
#include <string>

namespace assembly {

/** Nine numbers of a turn, by rows, and the three of a shift in mm: as library parts and imports have theirs. */
using At = std::array<double, 12>;
inline constexpr At HERE{1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};

/** One placed part or sub-assembly. */
struct Instance {
    std::string id;                ///< `inst-` and a number.
    std::string name;              ///< What people see; no other instance beside it has the same.
    std::string parent = {};       ///< The ID of the sub-assembly it belongs to; empty in the assembly of the project.
    std::string kind = "part";     ///< Of its source: `part`, `assembly`, or one that this HackCAD keeps and cannot show.
    std::string source = {};       ///< The ID of its source.
    At at = HERE;                  ///< Where it is in its parent.
    std::string mode = "part";     ///< `reference` for one that is left out of exports, `part`, or `footprint`.
    bool hidden = false;           ///< Left out of the view.
    bool grounded = false;         ///< It stays still and joints move the others; of several beside each other the first counts (R-ASM-004 C10).
    bool loose = false;            ///< A member took away the joint that HackCAD had made for it, so none is made again (R-ASM-006 C6).
    json::Object source_unknown = {}; ///< Fields of the source that a newer HackCAD wrote, kept.
    json::Object unknown = {};     ///< The same of the instance.
};

/** A sub-assembly: what the instances that belong to it have in common. */
struct SubAssembly {
    std::string id;   ///< `assembly-` and a number.
    std::string name; ///< What people see.
    json::Object unknown = {};
};

} // namespace assembly
