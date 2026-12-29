/**
 * @file
 * The instances of a project (R-ASM-001, R-ASM-002): reading and writing them, where each one stands in the project, and the solids at
 * their places. A place in the project is named by an occurrence: the IDs of the instances from the outside in, such as `inst-4/inst-2`
 * for the part inst-2 in the sub-assembly that inst-4 places; a body there is `inst-4/inst-2:extrude-1`.
 */
#pragma once

#include "core/assembly/instance.h"
#include "core/eval/cache.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace assembly {

/** The most parts that the sub-assemblies of a project may place: sub-assemblies in one another multiply. Our own limit. */
inline constexpr std::size_t MOST_LEAVES = 20000;
/** How many sub-assemblies may lie in one another. Our own limit; R-ASM-002 C4 asks for 8. */
inline constexpr std::size_t DEEPEST = 32;

kernel::Motion motion_of(const At &at);
/** The numbers of a motion, its turn made exact again when rounding had begun to bend it. */
At at_of(const kernel::Motion &motion);
/** The motion that undoes one. */
kernel::Motion back(const kernel::Motion &motion);

json::Value to_json(const Instance &instance);
json::Value to_json(const SubAssembly &group);
/** Reads what fits `instance` or `sub_assembly` in the schema. */
Instance instance_of(const json::Value &value);
SubAssembly sub_assembly_of(const json::Value &value);

/** Null when there is none with this ID. */
std::shared_ptr<const Instance> find(const core::Model &model, std::string_view id);
std::shared_ptr<const SubAssembly> find_group(const core::Model &model, std::string_view id);

/**
 * The sub-assemblies from one down to another that it contains, both included; empty when it does not contain it. One contains itself.
 */
std::vector<std::string> chain(const core::Model &model, const std::string &from, const std::string &to);

/** Why the instances of a model cannot be used: one names a parent that is not there, one contains itself, or there are too many. */
std::optional<core::Refusal> wrong_in(const core::Model &model);

/** A part at one of its places in the project, through all sub-assemblies. */
struct Leaf {
    std::string path; ///< The IDs of the instances, from the outside in, with `/` between them.
    std::shared_ptr<const Instance> instance;
    kernel::Motion at; ///< In the project.
    bool missing = false;
    bool hidden = false;    ///< It, or a sub-assembly around it, is.
    bool reference = false; ///< It, or a sub-assembly around it, is.
};
/** All of them, in the order of the project; none when wrong_in() has something to say. */
std::vector<Leaf> leaves(const core::Model &model);

/** Where the instance of a path stands in the project; nothing when there is no such path. That of an empty path is no motion. */
std::optional<kernel::Motion> stands(const core::Model &model, const std::string &path);

/** Whether the source of an instance is in the project. */
bool is_missing(const core::Model &model, const Instance &instance);

/** The bodies of a part, in history order, without those that became part of another. */
std::vector<const eval::Body *> bodies_of(const eval::Plan &plan, std::string_view part);

/** The two sides of `inst-4/inst-2:extrude-1`; nothing for a name that is not one of a body at a place. */
struct Placed {
    std::string path, body;
};
std::optional<Placed> placed_in(const std::string &name);
std::string name_of(const std::string &path, const std::string &body);

/** All bodies at all places that are not references, as placed_in() reads them: what an export of the assembly has. */
std::vector<std::string> all_placed(const core::Model &model);

/** A solid at a place, with the names of its faces, which are those of the source. */
kernel::Result<std::shared_ptr<const eval::Solid>> placed(const eval::Solid &solid, const kernel::Motion &at);

} // namespace assembly
