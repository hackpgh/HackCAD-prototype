// The shapes of the built-in parts (R-LIB-001 C7, R-LIB-003): every size builds, the sizes are right, the footprints fit.
#include "library_work.h"

#include "core/kernel/history.h"
#include "core/library/plate.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

using namespace library_work;

namespace {

// The IDs of the built-in parts.
std::vector<std::string> builtin_ids() {
    std::vector<std::string> ids;
    for (const auto &part : library::builtin_library().parts)
        ids.push_back(part.id);
    return ids;
}

// A shape of what two shapes have in common, as its volume; 0 when they only touch.
double overlap(const kernel::Shape &first, const kernel::Shape &second) {
    const auto common = kernel::combine(kernel::Boolean::intersect, first, second);
    if (!common)
        return 0; // nothing in common
    const auto measured = kernel::volume_and_box(*common);
    return measured ? measured->volume : 0;
}

class every_builtin_part : public testing::TestWithParam<std::string> {};

} // namespace

// R-LIB-001 TC-4 (C7): every size of every built-in part is one sound solid, with its footprint if it has one, and the part
// names its source.
TEST_P(every_builtin_part, builds_in_every_size) {
    const auto &part = builtin(GetParam());
    EXPECT_NE(library::source_of(part), library::NO_SOURCE);
    if (part.machine || part.shelf == library::ROUTER_SHELF || part.electronic) { // one size: machines_, routers_ and electronic_test.cpp have the measures
        const auto built = library::build(part, "");
        ASSERT_TRUE(std::holds_alternative<kernel::Shape>(built)) << std::get<core::Refusal>(built).reason;
        EXPECT_EQ(measures(std::get<kernel::Shape>(built)).solids, 1);
        if (part.shelf == library::ROUTER_SHELF)
            EXPECT_TRUE(std::holds_alternative<kernel::Shape>(library::footprint(part, "")));
        return;
    }
    ASSERT_FALSE(part.sizes.empty());
    for (const auto &size : part.sizes) {
        auto built = library::build(part, size.name);
        ASSERT_TRUE(std::holds_alternative<kernel::Shape>(built)) << std::get<core::Refusal>(built).reason;
        const auto measured = measures(std::get<kernel::Shape>(built));
        EXPECT_EQ(measured.solids, 1) << size.name;
        EXPECT_GT(measured.volume, 0) << size.name;
        if (part.footprint.empty()) // a screw, a rod, a pulley or a belt goes into no host
            continue;
        const auto cut = library::footprint(part, size.name);
        EXPECT_TRUE(std::holds_alternative<kernel::Shape>(cut)) << size.name << ": " << std::get<core::Refusal>(cut).reason;
    }
}

INSTANTIATE_TEST_SUITE_P(library, every_builtin_part, testing::ValuesIn(builtin_ids()),
                         [](const testing::TestParamInfo<std::string> &info) {
                             auto name = info.param;
                             std::replace(name.begin(), name.end(), '-', '_');
                             return name;
                         });

// R-LIB-003 TC-1: dimensions within 0.01 mm of the standard's nominal ones.
TEST(library_shapes, nominal_dimensions) {
    const auto screw = measures(solid(builtin("socket-head-cap-screw-metric"), "M3 × 10"));
    EXPECT_NEAR(screw.high.x - screw.low.x, 5.5, 0.01); // head diameter
    EXPECT_NEAR(screw.high.z, 3, 0.01);                 // head height, above the seat
    const auto nut = measures(solid(builtin("hex-nut-metric"), "M3"));
    EXPECT_NEAR(std::min(nut.high.x - nut.low.x, nut.high.y - nut.low.y), 5.5, 0.01); // across the flats
    EXPECT_NEAR(nut.high.z - nut.low.z, 2.4, 0.01);
    const auto bearing = measures(solid(builtin("ball-bearing-608"), "608"));
    EXPECT_NEAR(bearing.high.x - bearing.low.x, 22, 0.01);
    EXPECT_NEAR(bearing.high.z - bearing.low.z, 7, 0.01);
    // The bore: what is left of the ring of 22 mm is that of a bore of 8 mm, within 0.01 mm of its diameter.
    const auto ring = [](double bore) { return std::numbers::pi / 4 * (22 * 22 - bore * bore) * 7; };
    EXPECT_LT(bearing.volume, ring(7.99));
    EXPECT_GT(bearing.volume, ring(8.01));
}

// R-LIB-003 TC-2 (C4): in a block of 20 mm, or of the part's own `depth`, the footprint of one size of each family takes the part without overlap; a
// heat-set insert is the exception: its hole is smaller than it, for the plastic that it melts.
TEST(library_shapes, footprints_take_their_parts) {
    for (const auto &part : library::builtin_library().parts) {
        SCOPED_TRACE(part.id);
        if (part.footprint.empty()) // a machine, a screw, a rod, a pulley or a belt
            continue;
        const auto names = {"M3 × 10", "M3", "#6-32 × 1/2 in", "#6-32"};
        static const library::Size only{}; // a part without sizes, as a router plate
        const auto *size = part.sizes.empty() ? &only : &part.sizes.front();
        for (const auto *name : names)
            if (const auto *found = library::find_size(part, name)) {
                size = found;
                break;
            }
        // Placed by its connectors: the axis is the z axis, the seat the top of the block.
        const auto has = [&](const char *kind) {
            return std::any_of(part.connectors.begin(), part.connectors.end(), [&](const library::Connector &connector) {
                return connector.kind == kind && connector.at == std::array<double, 3>{0, 0, 0};
            });
        };
        EXPECT_TRUE(has("axis"));
        EXPECT_TRUE(has("seat"));
        // The block is as thick as the plate that the part is for, so that a shaft or a boss reaches out of it behind.
        const auto settings = std::get<0>(library::values_of(part, size->name));
        const double thick = settings.contains("depth") ? settings.at("depth") : 20;
        const auto block = kernel::moved(*kernel::box(400, 100, thick), {-60, -50, -thick}); // its top is the seat, z = 0
        ASSERT_TRUE(block);
        const auto cut = library::footprint(part, size->name);
        ASSERT_TRUE(std::holds_alternative<kernel::Shape>(cut));
        const auto host = kernel::combine(kernel::Boolean::cut, *block, std::get<kernel::Shape>(cut));
        ASSERT_TRUE(host);
        const auto shared = overlap(solid(part, size->name), *host);
        if (part.id == "heat-set-insert")
            EXPECT_GT(shared, 1) << size->name;
        else
            EXPECT_LT(shared, 0.001) << size->name;
    }
}
