// The modules of the library, and the standoffs that hold them on a face (R-ELEC-023, R-LIB-017).
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "core/electronics/standoffs.h"
#include "core/history/history.h"
#include "core/library/electronic.h"
#include "core/library/part.h"
#include "insert_work.h"
#include "plain_module.h"

namespace {

using namespace insert_work;

const library::Part *listed_module(const std::string &id) {
    for (const auto &part : library::builtin_library().parts)
        if (part.id == id)
            return &part;
    return nullptr;
}

std::string on_plate(double x, double y) { return R"("as":"mount",)" + place(x, y, 3) + R"(,"joint":)" + TOP; }

/** A plate of 100 x 100 x 3 mm. */
void plate(Work &work) {
    work.good(commands::part("Plate"));
    work.good(commands::extrude("part-1", 100, 100, 3));
}

double volume(const Work &work) { return work.measures("extrude-1").volume; }
double height_at(const Work &work, double x, double y) { return 50 - work.first_material("extrude-1", x, y, 50).value_or(-1); }

} // namespace

// R-ELEC-023 TC-1
TEST(modules, the_shelf_has_nine_modules_with_their_facts) {
    const std::map<std::string, std::string> named = {{"esp32-devkitc-v4", "usb"}, {"esp32-c3-supermini", "usb"}, {"tmc2209-driver", "warm"},
                                                      {"dm542t-driver", ""},       {"buck-converter-5v", ""},      {"relay-module", ""},
                                                      {"drv8833-driver", "warm"},  {"fluidnc-4-axes", "usb"},      {"ws2812b-stick-8", ""}};
    for (const auto &[id, wants] : named) {
        SCOPED_TRACE(id);
        const auto *part = listed_module(id);
        ASSERT_NE(part, nullptr);
        ASSERT_TRUE(part->electronic && part->electronic->board);
        const auto &facts = *part->electronic;
        EXPECT_GE(facts.outline.size(), 4U);
        EXPECT_GT(facts.height.value_or(0), 0);
        const auto told = std::count_if(facts.pins.begin(), facts.pins.end(), [](const auto &pin) { return !pin.name.empty() && !pin.role.empty(); });
        EXPECT_GE(told, 2);
        EXPECT_NE(part->source.find("checked 2026-12-30"), std::string::npos) << part->source;
        const auto usb = std::count_if(facts.ports.begin(), facts.ports.end(), [](const auto &port) { return port.name == "USB" && port.up; });
        EXPECT_EQ(usb, wants == "usb" ? 1 : 0);
        if (wants == "warm")
            EXPECT_TRUE(facts.warm);
        EXPECT_TRUE(part->mount && part->mount->name == "Standoffs");
    }
}

// R-LIB-017 TC-1: the tables of the makers' drawings.
TEST(modules, sizes_and_holes_are_those_of_the_drawings) {
    struct Row {
        std::string id;
        double width, length;
        std::vector<std::pair<double, double>> holes;
        double hole;
    };
    const std::vector<Row> table = {
        {"esp32-devkitc-v4", 27.94, 48.26, {}, 0},
        {"tmc2209-driver", 15.24, 20.32, {}, 0},
        {"a4988-driver", 15.24, 20.32, {}, 0},
        {"buck-converter-5v", 17.8, 17.8, {{-6.6, 6.6}, {6.6, -6.6}}, 2.18},
        {"relay-module", 29.2, 25.4, {{-12.065, -10.16}, {12.065, -10.16}, {-12.065, 10.16}, {12.065, 10.16}}, 2.18},
        {"l298n-driver", 43, 43, {{-18.5, -18.5}, {18.5, -18.5}, {-18.5, 18.5}, {18.5, 18.5}}, 3},
        {"dm542t-driver", 118, 75.5, {{-56, -12.45}, {56, -12.45}, {-56, 10.05}, {56, 10.05}}, 3.5},
        {"fluidnc-4-axes", 100, 75, {{-46.75, -34.25}, {46.75, -34.25}, {-46.75, 34.25}, {46.75, 34.25}}, 3.56},
    };
    for (const auto &row : table) {
        SCOPED_TRACE(row.id);
        const auto *part = listed_module(row.id);
        ASSERT_NE(part, nullptr);
        ASSERT_TRUE(part->electronic && part->electronic->board);
        const auto &facts = *part->electronic;
        const auto around = core::electronics::corners_around(facts.board->corners.empty() ? facts.outline : facts.board->corners);
        EXPECT_NEAR(around[2].x - around[0].x, row.width, 0.1);
        EXPECT_NEAR(around[2].y - around[0].y, row.length, 0.1);
        ASSERT_EQ(facts.holes.size(), row.holes.size());
        for (std::size_t i = 0; i < row.holes.size(); ++i) {
            EXPECT_NEAR(facts.holes[i].at.x, row.holes[i].first, 0.1);
            EXPECT_NEAR(facts.holes[i].at.y, row.holes[i].second, 0.1);
            EXPECT_NEAR(facts.holes[i].size, row.hole, 0.1);
        }
        EXPECT_FALSE(facts.board->version.empty());
    }
}

// R-ELEC-023 TC-2
TEST(modules, stand_on_a_standoff_under_each_hole) {
    Work work;
    plate(work);
    const double before = volume(work);
    ASSERT_EQ(work.insert(recipes::plain_module(true), on_plate(50, 50)), "ok");
    EXPECT_NEAR(work.measures("library_part-1").low.z, 8, 1e-6); // 5 mm above the plate
    const auto standoff = core::electronics::fixing_for(3.2).value();
    EXPECT_EQ(standoff.size, "M3");
    const double ring = PI / 4 * (std::pow(standoff.outside, 2) - std::pow(standoff.pilot, 2)) * 5;
    EXPECT_NEAR(volume(work), before + 4 * ring, 0.01);
    const auto stand = [&](double x) {
        for (const double side : {-16.0, 16.0})
            for (const double along : {-11.0, 11.0}) {
                const double out = standoff.outside / 2 - 0.01;
                for (const double way : {-1.0, 1.0}) { // it ends as far from the axis of the hole on both sides
                    EXPECT_NEAR(height_at(work, x + side + way * out, 50 + along), 8, 1e-6);
                    EXPECT_NEAR(height_at(work, x + side + way * (out + 0.02), 50 + along), 3, 1e-6);
                    EXPECT_NEAR(height_at(work, x + side, 50 + along + way * out), 8, 1e-6);
                }
            }
    };
    stand(50);
    work.edit("library_part-1", place(60, 50, 3));
    stand(60);
    EXPECT_NEAR(volume(work), before + 4 * ring, 0.01);
    work.good(commands::make("delete_feature", R"({"feature":"library_part-1"})"));
    EXPECT_NEAR(volume(work), before, 1e-6);
}

// R-ELEC-023 TC-2, C4
TEST(modules, without_holes_stand_on_four_corner_supports) {
    Work work;
    plate(work);
    ASSERT_EQ(work.insert(recipes::plain_module(false), on_plate(50, 50)), "ok");
    EXPECT_NEAR(work.measures("library_part-1").low.z, 8, 1e-6);
    for (const double x : {-1.0, 1.0})
        for (const double y : {-1.0, 1.0}) {
            const auto corner = [&](double in) { return height_at(work, 50 + x * (20 - in), 50 + y * (15 - in)); };
            EXPECT_NEAR(corner(1.99), 8, 1e-6);  // under the board
            EXPECT_NEAR(corner(2.01), 3, 1e-6);  // no farther than 2 mm
            EXPECT_NEAR(corner(-1), 9.6, 1e-6);  // beside it as high as the board: it cannot slide
        }
}

// Every module of the library has standoffs that do not run into it, and the height can be typed.
TEST(modules, of_the_library_all_stand_free) {
    for (const auto &part : library::builtin_library().parts) {
        if (!part.electronic || !part.electronic->board)
            continue;
        SCOPED_TRACE(part.id);
        Work work;
        bracket(work, 3);
        const bool big = part.electronic->board->corners.empty() && core::electronics::corners_around(part.electronic->outline)[2].x > 38;
        if (big)
            continue; // does not fit on the small plate
        ASSERT_EQ(work.insert(part.text, on_plate(40, 40) + R"(,"settings":{"standoff":"12 mm"})"), "ok");
        const auto host = work.shape("extrude-1"), module = work.shape("library_part-1");
        EXPECT_NEAR(kernel::bounding_box(module)->low.z, 15, 1e-6);
        const auto apart = kernel::gap(host, module);
        ASSERT_TRUE(apart);
        EXPECT_NEAR(*apart, 0, 1e-6);
        const auto both = kernel::combine(kernel::Boolean::intersect, host, module);
        EXPECT_TRUE(!both || kernel::measure(*both)->volume < 1e-6);
    }
}
