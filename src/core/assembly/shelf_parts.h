#pragma once

/**
 * @file
 * Parts of the library as an assembly has them placed: their settings and connectors, and what their shapes run into. Motors, gears,
 * belts and rail ends look at them (R-MOT-005 to R-MOT-007). Only this module uses it.
 */

#include "core/assembly/mates.h"
#include "core/assembly/placed_parts.h"
#include "core/attach/body.h"
#include "core/eval/plan.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/library/build.h"
#include "core/library/part.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace assembly {

/** One axis of a place: 0 for x, 1 for y, 2 for z. */
kernel::Vec3 column(const kernel::Motion &at, std::size_t which);

/** Null when there is none with this ID. */
std::shared_ptr<const core::Part> part_with(const core::Model &model, std::string_view id);
/** The step that puts a part of the library into a part of the project; null when that has none. */
std::shared_ptr<const core::Feature> library_part_of(const core::Model &model, const std::string &source);
/** Where a library part stands in the part of the project that it is in. */
kernel::Motion own_place(const core::Feature &feature);

/** A part of the project that is one of the library. */
struct ShelfPart {
    std::string body; ///< The ID of its body.
    library::Part part;
    std::string size;
    library::Settings settings;
    std::map<std::string, double, std::less<>> values; ///< What its settings are worth.
    kernel::Motion at;                                 ///< Of the library part in the part of the project.

    /** A setting; 0 when it has none of this name. */
    double value(std::string_view name) const;
    bool tagged(std::string_view tag) const;
    /** The place of a connector in the axes of the part of the project, its z the direction; nothing when there is none. */
    std::optional<kernel::Motion> connector(std::string_view name) const;
};
/** Nothing for a part of one's own. */
std::optional<ShelfPart> shelf_part(const core::Model &model, const eval::Plan &plan, const std::string &source);
/** The same of the instance at a place in a sub-assembly. */
std::optional<ShelfPart> shelf_part_at(const core::Model &model, const std::string &parent, const std::string &place);

/** Where the instance of a place in a sub-assembly stands in that sub-assembly. */
std::optional<kernel::Motion> stands_in(const core::Model &model, const std::string &parent, const std::string &place);
/** What the instance of a place in a sub-assembly fills, along the axes of that, or along others that `into` leads to; nothing when it has no solid. */
std::optional<Box> box_in(const core::Model &model, const core::attach::Bodies &bodies, const std::string &parent, const std::string &place,
                          const kernel::Motion &into = {});
/** The way to an instance from a sub-assembly inwards: `inst-4/inst-2`; empty when it is not in there. */
std::string way_to(const core::Model &model, const std::string &parent, const std::string &instance);

/** Holds an instance of a sub-assembly to another part, where both stand now; the ID of the joint. */
std::string fasten(core::Model &model, const std::string &parent, const std::string &still, const std::string &moving);

/** What insert() takes for a part file and its size in the arguments of a command. */
json::Object shelf_source(const json::Value &given);

/** The bodies that a shape in the project shares room with, each part once. */
struct Met {
    std::string path, name;
};
std::vector<Met> met_by(const PlacedParts &all, const kernel::Shape &shape, const std::function<bool(const PlacedBody &)> &skip);

/** A length as people read it, with at most two decimals. */
std::string mm(double length);
/** `A, B and C` */
std::string listed(const std::vector<std::string> &names);

} // namespace assembly
