/**
 * @file
 * What takes room on a sheet so far: its views, its dimensions and its title block. Dimensions that are imported and the tags of
 * a hole table look for their places on it.
 */
#pragma once

#include "core/drawing/dimension_room.h"
#include "core/drawing/sections.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {

/** A flat view that dimensions can go into. */
struct Flat {
    std::string kind;
    bool taken = false; ///< A section or a detail.
    Place place;
    std::shared_ptr<const ViewLines> lines;
    std::size_t in_room = 0; ///< In Room::views.
    std::size_t holding = 0; ///< How many dimensions it has.
};

/** What the sheet shows so far. */
struct Page {
    Room room;
    std::vector<Flat> views;
    std::vector<std::pair<std::string, Measured>> shown; ///< The dimensions, with the kinds of their views.
};

/** Without its hole tables, whose room lay_out() in hole_tables.h takes; nothing when it was stopped. */
std::optional<Page> page_of(const Evaluated &evaluated, const Sheet &sheet, const std::function<bool()> &stop);

} // namespace core::drawing
