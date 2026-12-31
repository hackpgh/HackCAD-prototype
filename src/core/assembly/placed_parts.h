/**
 * @file
 * The bodies of a project where they stand: those of every placed part at each of its places, or the parts as they stand in Model while
 * nothing is placed. The exploded view of an assembly (R-ASM-008) and the check for interference (R-ASM-009) look at them.
 */
#pragma once

#include "core/assembly/build_order.h"
#include "core/assembly/scene.h"
#include "core/kernel/motion.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace assembly {

/** A body at one place. */
struct PlacedBody {
    std::string path; ///< Of its part, as in Leaf; empty while nothing is placed.
    std::string body; ///< Its ID; empty for a part that is no longer there.
    std::string name; ///< What people read.
    std::string process;
    std::string owner;      ///< As in Item.
    bool reference = false; ///< It, or what it is placed in, is only a reference.
    bool hidden = false;    ///< It is not drawn, but it is there: the check looks at it, and it is no step of the order.
    std::shared_ptr<const eval::Solid> solid; ///< In the axes of its part, after the last step that could be made; null when it has no shape.
    std::shared_ptr<const kernel::Mesh> mesh; ///< Of `solid`.
    std::string trouble;                      ///< Why it is not as it should be, as a sentence; empty when all is well.
    kernel::Motion at;                        ///< In the project.
    Box box;                                  ///< Around it at its place.

    /** As name_of() has it; that of the body while nothing is placed. */
    std::string id() const;
};

struct PlacedParts {
    eval::Plan plan;
    bool placed = false; ///< Whether anything is placed.
    std::vector<PlacedBody> bodies; ///< Without hidden ones.
};

/** Nothing when it was stopped. */
std::optional<PlacedParts> placed_parts(const core::Model &model, const std::function<bool()> &stop);

/** The parts of an assembly, or whole sub-assemblies, in the order they are put together. The IDs in it are paths. */
struct PlacedOrder {
    Scene scene; ///< Its items are what moves as one.
    std::vector<Added> steps;
};
/**
 * The build order of what is placed (R-ASM-008); nothing when it was stopped.
 * @param open the paths of the sub-assemblies whose parts are steps of their own; every other one is one step
 */
std::optional<PlacedOrder> placed_order(const core::Model &model, const std::vector<std::string> &open, const std::function<bool()> &stop);

} // namespace assembly
