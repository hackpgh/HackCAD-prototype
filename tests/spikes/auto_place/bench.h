// A board as the auto-placement spike sees it (R-ELEC-019): parts with their pads in four turns, and where they are.
#pragma once

#include "core/kernel/kernel.h"
#include "core/model.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace auto_place {

using kernel::Point2;

struct Pad {
    std::string pin; // Such as U1.D9.
    Point2 at;       // From the middle of the part, turned.
    double radius = 0;
    int net = -1; // In Bench::nets; -1 for a pin that is on none.
};

// A part in one of its four turns.
struct Turned {
    std::vector<Point2> outline;
    std::vector<Pad> pads;
    Point2 low, high; // The rectangle round both.
};

enum class Role { none, edge, centre }; // Connectors and switches belong to the edge, the controller to the middle (R-ELEC-040 C4).

struct Item {
    std::string part;
    std::array<Turned, 4> turns;
    Role role = Role::none;
    bool fixed = false;
};

struct Place {
    Point2 at;
    int turn = 0; // Quarter turns, counter-clockwise.
    bool operator==(const Place &other) const { return at.x == other.at.x && at.y == other.at.y && turn == other.turn; }
};
using Places = std::vector<Place>; // One for each item.

struct Bench {
    double width = 0, height = 0;
    std::vector<std::string> nets; // IDs.
    std::vector<Item> items;
    Places start;
};

// Reads the milled board that is the last layout of a model. All parts are on the top, have round pads and lie at right angles.
Bench bench_of(const core::Model &model, const std::vector<std::string> &fixed);

// The model with the parts at other places on that board.
core::Model moved_to(const core::Model &model, const Bench &bench, const Places &places);

// An item from outline and pads, for tests and bench_of().
Item item_of(const std::string &part, const std::vector<Point2> &outline, const std::vector<Pad> &pads);

} // namespace auto_place
