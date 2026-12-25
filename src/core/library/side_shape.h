/**
 * @file
 * A library part as a shape for a sketch (R-LIB-018): its outline as it is seen from the top, the front or a side at a chosen size, at
 * true size, with rules and sizes that leave only its place and its angle free. A copy: nothing in it points back to the library.
 *
 *     const auto seen = library::side_part(part, "M3");                           // builds the part once
 *     const auto shape = library::shape_from(std::get<library::SidePart>(seen), library::Side::top, false);
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/library/build.h"
#include "core/library/part.h"
#include "core/model.h"
#include "core/refusal.h"
#include "core/sketch/sketch.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace library {

/** From where a part is looked at, in its own frame (C1): against its z axis, along its y axis, against its x axis. */
enum class Side { top, front, side };

/** `top`, `front` or `side`. */
const char *name_of(Side side);
/** The side with a name; nothing for another one. */
std::optional<Side> side_named(std::string_view name);

/** A part built at a size with its settings, to be looked at from each side. */
struct SidePart {
    core::Model model;   ///< The part alone as a project, whose sketches have the sizes of the chosen size.
    kernel::Shape shape;
    std::string name;    ///< The part and its size, such as `Hex nut (metric) M3`.
    bool turned = false; ///< Whether its top is seen from below (Part::seen_from_below).
};

/** A shape for a sketch. */
struct SideShape {
    /** Entities, rules with their values as numbers, and polygons; no lock, no formula, nothing measured from the origin. */
    sketch::Sketch sketch;
    sketch::Ref middle;       ///< The point of it at 0,0: the axis seen from the top, the middle of the extent from the front and the side (C8).
    bool held_as_one = false; ///< It has curves that cannot have sizes, so distances between its points keep it as it is (C7).
};

/** Builds a part at a size, for shape_from(); refused as build() is. */
std::variant<SidePart, core::Refusal> side_part(const Part &part, std::string_view size, const Settings &settings = {});

/**
 * What the part looks like from a side: its outer outline, with `inner_edges` also the edges that are seen inside it (C2). Refused
 * with a sentence for people when no closed outline is seen from there (C9).
 */
std::variant<SideShape, core::Refusal> shape_from(const SidePart &part, Side side, bool inner_edges);

} // namespace library
