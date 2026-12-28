// The shelf Router bases (R-LIB-016 C1): what every entry says, and the holes and recesses that they cut.
#include "core/kernel/kernel.h"
#include "core/library/build.h"
#include "core/library/part.h"
#include "core/library/plate.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "library_work.h"

namespace {

using namespace library_work;

std::vector<const library::Part *> shelf() {
    std::vector<const library::Part *> found;
    for (const auto &part : library::builtin_library().parts)
        if (part.shelf == library::ROUTER_SHELF)
            found.push_back(&part);
    return found;
}

bool is_base(const library::Part &part) { return part.id.starts_with("router-base-"); }

} // namespace

// C1: size, holes, screw, opening and source of every one, and a body that has them.
TEST(library_routers, every_entry_is_complete) {
    const auto all = shelf();
    EXPECT_EQ(std::ranges::count_if(all, [](const auto *part) { return is_base(*part); }), 16);
    EXPECT_EQ(all.size(), 20u);
    for (const auto *part : all) {
        SCOPED_TRACE(part->id);
        EXPECT_NE(part->source.find("; checked 20"), std::string::npos) << part->source;
        const auto box = measures(solid(*part, ""));
        EXPECT_GT(box.volume, 0);
        const auto holes = library::round_holes_of(*part, "");
        if (!is_base(*part)) {
            EXPECT_TRUE(holes.empty()) << "a recess, and no holes";
            continue;
        }
        EXPECT_FALSE(part->screw.empty());
        ASSERT_GE(holes.size(), 4u) << "three holes or more, and the opening";
        const auto &opening = holes.back();
        EXPECT_EQ(std::hypot(opening.x, opening.y), 0);
        for (std::size_t i = 0; i + 1 < holes.size(); ++i) {
            EXPECT_EQ(holes[i].diameter, holes[0].diameter);
            EXPECT_GT(std::hypot(holes[i].x, holes[i].y), (holes[i].diameter + opening.diameter) / 2) << "free of the opening";
        }
    }
}

// TC-1: the listed base with four holes on a 5 1/2 in circle.
TEST(library_routers, four_holes_on_a_five_and_a_half_inch_circle) {
    const auto holes = library::round_holes_of(builtin("router-base-milwaukee"), "");
    ASSERT_EQ(holes.size(), 5u);
    for (std::size_t i = 0; i < 4; ++i) {
        EXPECT_NEAR(std::hypot(holes[i].x, holes[i].y) * 2, 139.7, 0.01);
        EXPECT_NEAR(std::abs(holes[i].x), std::abs(holes[i].y), 1e-6) << "at 45 degrees";
    }
}

// Some patterns against the makers' numbers, so that a slip in a row or in the direction of a hole is found.
TEST(library_routers, patterns_as_published) {
    const auto at = [](const char *id, double x, double y) {
        const auto holes = library::round_holes_of(builtin(id), "");
        EXPECT_EQ(std::ranges::count_if(holes, [&](const auto &hole) { return std::hypot(hole.x - x * 25.4, hole.y - y * 25.4) < 1e-3; }), 1)
            << id << " at " << x << ", " << y;
    };
    at("router-base-bosch-1604-1617evs", 1.921875, 1.921875);
    at("router-base-dewalt-610", 0, 2.5);
    at("router-base-dewalt-610", 2.171875, -1.234375);
    at("router-base-porter-cable-690", 0, 2.3125);
    at("router-base-porter-cable-690", 2.3125 * std::sqrt(3) / 2, -2.3125 / 2);
    at("router-base-porter-cable-7518", 2.875 / std::numbers::sqrt2, 2.875 / std::numbers::sqrt2);
    at("router-base-ryobi-180", -2.046875, -1.46875);
}

// A plate's recess has the plate's outline with its rounded corners, as deep as the plate is thick.
TEST(library_routers, a_recess_with_rounded_corners) {
    const auto &part = builtin("router-plate-jessem-03100");
    const auto box = measures(solid(part, ""));
    const auto cut = library::footprint(part, "");
    ASSERT_TRUE(std::holds_alternative<kernel::Shape>(cut));
    const double r = 0.75 * 25.4, area = 9.25 * 11.75 * 25.4 * 25.4 - (4 - std::numbers::pi) * r * r;
    EXPECT_NEAR(measures(std::get<kernel::Shape>(cut)).volume, area * 0.375 * 25.4, 0.5);
    EXPECT_NEAR(box.volume, (area - std::numbers::pi * 31.75 * 31.75) * 0.375 * 25.4, 0.5);
}
