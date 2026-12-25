/**
 * @file
 * Corners of a body, found again. A corner has no name of its own: it is an end of a named edge through it.
 */
#pragma once

#include "core/attach/body.h"
#include "core/kernel/anatomy.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace core::attach {

/** How far two points are from each other, in mm. */
double distance(const kernel::Vec3 &a, const kernel::Vec3 &b);

/** The one part a name stands for now; nothing when it is gone or could be more than one. */
std::optional<std::uint32_t> found_one(const Body &body, kernel::Part part, const PartName &name);

/** The corner within a hundredth of a mm of a place; nothing when none is. */
std::optional<std::uint32_t> corner_at(const kernel::Shape &shape, const kernel::Anatomy &anatomy, const kernel::Vec3 &at);

/** The end of an edge that is nearest a place. */
std::optional<std::uint32_t> end_of(const kernel::Shape &shape, const kernel::Anatomy &anatomy, std::uint32_t edge,
                                    const kernel::Vec3 &at);

/** The names of the edges that end at a corner and have one, at most so many. */
std::vector<PartName> edges_at(const Body &body, const kernel::Anatomy &anatomy, std::uint32_t corner, const std::string &feature,
                               std::size_t most);

} // namespace core::attach
