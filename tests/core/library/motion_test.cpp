// The shelves Motion and Profiles (R-LIB-014): their sizes measured at their connectors, their holes in a plate, their lengths
// and processes; and a V-wheel kit repeated on a carriage (R-LIB-015).
#include "core/library/insert_commands.h"
#include "core/library/part.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "insert_work.h"

namespace {

using namespace insert_work;

// The distance from a place to the first wall along x, which is the radius when it is the middle of a round hole or bar.
double to_wall(const kernel::Shape &shape, kernel::Vec3 from) {
    const auto along = kernel::crossings(shape, from, {1, 0, 0});
    EXPECT_TRUE(along);
    if (along)
        for (const double one : *along)
            if (one > 1e-6)
                return one;
    ADD_FAILURE() << "no wall from " << from.x << ", " << from.y << ", " << from.z;
    return 0;
}

// The place of a connector.
kernel::Vec3 place_at(const library::Part &part, const std::string &size, const std::string &name) {
    const auto *found = library::connector_of(part, name);
    if (!found || found->name != name)
        throw std::runtime_error(part.id + " has no connector " + name);
    return std::get<kernel::Vec3>(library::place_of(*found, part, size));
}

// A round wall about a connector, `along` its axis from it.
struct Bore {
    std::string connector;
    double diameter, along;
};
struct Measured {
    std::string id, size;
    double x, y, below, above;                    // Its box: along x and y, and from the seat down and up.
    std::vector<Bore> bores = {};
    std::vector<std::array<double, 2>> holes = {}; // The middles of its screw holes, from the part's origin.
    double through = 0;                            // How wide those are in the host.
    double pilot = 0;                              // The hole in the middle of them, with the play or the press of its fit.
};

// The speeds of Pololu's low-power motors at 6 V, without load (pololu.com/category/60/micro-metal-gearmotors, checked 2026-12-30).
const std::vector<std::pair<std::string, int>> SPEEDS = {{"5:1", 2500}, {"10:1", 1300}, {"15:1", 860}, {"30:1", 450}, {"50:1", 270}, {"75:1", 180}, {"100:1", 130},
                                                         {"150:1", 90}, {"210:1", 65}, {"250:1", 54}, {"298:1", 45}, {"380:1", 36}, {"1000:1", 13}};

// The N20 with a gearing and a speed has the size of the one without.
std::vector<Measured> with_speeds(std::vector<Measured> rows) {
    const auto first = std::ranges::find(rows, "gear-motor-n20", &Measured::id) - rows.begin();
    for (const auto &[gears, speed] : SPEEDS) {
        auto row = rows[static_cast<std::size_t>(first + (gears == "1000:1" ? 1 : 0))];
        row.size = gears + ", 6 V, " + std::to_string(speed) + " rpm";
        rows.push_back(std::move(row));
    }
    return rows;
}

/*
 * V1. From the makers' documents (checked 2026-12-25): the motors from Changzhou Songyang's drawings SY35ST28-0504A,
 * SY42STH47-1206A and SY57STH56-2006A, the N20 gear motor from Pololu's drawing of 3 April 2024 (checked 2026-12-28), the wheel, the eccentric spacer, the outside of the V-slot and C-beam and the hole spacing of the
 * nut block from the pages of OpenBuilds, the bearings from ISO 15. Usual sizes, without a maker's document: the MGN rails and
 * carriages, LM8UU, the flange nut, pulleys, idlers and the belt.
 */
const std::vector<Measured> TABLE = with_speeds({
    {"stepper-motor-nema-14", "28 mm long", 35.2, 35.2, 21, 28, {{"axis", 22, -1}, {"axis", 5, -10}, {"hole 1", 3, 1}},
     {{13, 13}, {-13, 13}, {-13, -13}, {13, -13}}, 3.4, 22.4},
    {"stepper-motor-nema-17", "47 mm long", 42.3, 42.3, 24, 47, {{"axis", 22, -1}, {"axis", 5, -10}, {"hole 1", 3, 1}},
     {{15.5, 15.5}, {-15.5, 15.5}, {-15.5, -15.5}, {15.5, -15.5}}, 3.4, 22.4},
    {"stepper-motor-nema-23", "56 mm long", 56.4, 56.4, 20.6, 56, {{"axis", 38.1, -1}, {"axis", 6.35, -10}, {"hole 1", 5, 1}},
     {{23.57, 23.57}, {-23.57, 23.57}, {-23.57, -23.57}, {23.57, -23.57}}, 5, 38.5},
    {"gear-motor-n20", "Up to 380:1", 12, 10, 10, 24, {{"axis", 4, -0.3}, {"axis", 3, -5}}, {{4.5, 0}, {-4.5, 0}}, 2, 4.4},
    {"gear-motor-n20", "1000:1", 12, 10, 10, 27.5, {{"axis", 4, -0.3}, {"axis", 3, -5}}, {{4.5, 0}, {-4.5, 0}}, 2, 4.4},
    {"linear-rail-mgn9", "MGN9", 300, 9, 0, 6.5, {{"axis", 3.5, 1}, {"axis", 6, 5}, {"last hole", 3.5, 1}},
     {{0, 0}, {20, 0}, {260, 0}, {280, 0}}, 3.4},
    {"linear-rail-mgn12", "MGN12", 300, 12, 0, 8, {{"axis", 3.5, 1}, {"axis", 6, 5}, {"last hole", 3.5, 1}},
     {{0, 0}, {25, 0}, {250, 0}, {275, 0}}, 3.4},
    {"v-wheel-kit", "Solid V-wheel, 6 mm spacer", 23.9, 23.9, 0, 17.23, {{"axis", 5, 1}, {"wheel", 5, 0}}, {{0, 0}}, 5.5},
    {"v-wheel-kit-eccentric", "Solid V-wheel, 6 mm spacer", 23.9, 23.9, 2.5, 17.23, {{"wheel", 5, 0}}, {{0, 0}}, 7.2},
    {"linear-carriage-mgn9c", "MGN9C", 28.9, 20, 0, 8, {{"hole 1", 3, 1}}, {{5, 7.5}, {-5, 7.5}, {-5, -7.5}, {5, -7.5}}, 3.4},
    {"linear-carriage-mgn9h", "MGN9H", 39.9, 20, 0, 8, {{"hole 1", 3, 1}}, {{8, 7.5}, {-8, 7.5}, {-8, -7.5}, {8, -7.5}}, 3.4},
    {"linear-carriage-mgn12c", "MGN12C", 34.7, 27, 0, 10, {{"hole 1", 3, 1}}, {{7.5, 10}, {-7.5, 10}, {-7.5, -10}, {7.5, -10}}, 3.4},
    {"linear-carriage-mgn12h", "MGN12H", 45.4, 27, 0, 10, {{"hole 1", 3, 1}}, {{10, 10}, {-10, 10}, {-10, -10}, {10, -10}}, 3.4},
    {"lead-nut-tr8", "TR8 × 2", 22, 22, 10, 5, {{"axis", 8, 1}, {"hole 1", 3.5, 1}}, {{8, 0}, {0, 8}, {-8, 0}, {0, -8}}, 3.4, 10.7},
    {"lead-nut-tr8", "TR8 × 4", 22, 22, 10, 5, {{"axis", 8, 1}, {"hole 1", 3.5, 1}}, {{8, 0}, {0, 8}, {-8, 0}, {0, -8}}, 3.4, 10.7},
    {"lead-nut-tr8", "TR8 × 8", 22, 22, 10, 5, {{"axis", 8, 1}, {"hole 1", 3.5, 1}}, {{8, 0}, {0, 8}, {-8, 0}, {0, -8}}, 3.4, 10.7},
    {"anti-backlash-nut-block-tr8", "TR8 × 2", 34, 33, 0, 12, {{"hole 1", 5, 1}, {"hole 2", 5, 1}}, {{10, 0}, {-10, 0}}, 5.5},
    {"anti-backlash-nut-block-tr8", "TR8 × 4", 34, 33, 0, 12, {{"hole 1", 5, 1}, {"hole 2", 5, 1}}, {{10, 0}, {-10, 0}}, 5.5},
    {"anti-backlash-nut-block-tr8", "TR8 × 8", 34, 33, 0, 12, {{"hole 1", 5, 1}, {"hole 2", 5, 1}}, {{10, 0}, {-10, 0}}, 5.5},
    {"linear-bearing-lm8uu", "LM8UU", 15, 15, 24, 0, {{"axis", 8, -1}, {"far end", 8, 1}}, {}, 0, 15.4},
    {"ball-bearing-608", "608", 22, 22, 7, 0, {{"axis", 8, -1}}, {}, 0, 21.95},
    {"ball-bearing-608", "625", 16, 16, 5, 0, {{"axis", 5, -1}}, {}, 0, 15.95},
    {"ball-bearing-608", "688", 16, 16, 5, 0, {{"axis", 8, -1}}, {}, 0, 15.95},
    {"lead-screw-tr8", "TR8 × 2", 8, 8, 0, 300},
    {"lead-screw-tr8", "TR8 × 4", 8, 8, 0, 300},
    {"lead-screw-tr8", "TR8 × 8", 8, 8, 0, 300},
    {"smooth-rod-8", "8 mm", 8, 8, 0, 300},
    {"gt2-pulley", "16 teeth", 13, 13, 0, 14.5, {{"axis", 5, 1}}},
    {"gt2-pulley", "20 teeth", 16, 16, 0, 14.5, {{"axis", 5, 1}}},
    {"gt2-pulley", "40 teeth", 28, 28, 0, 14.5, {{"axis", 8, 1}}},
    {"gt2-pulley", "60 teeth", 42, 42, 0, 14.5, {{"axis", 8, 1}}},
    {"gt2-idler", "16 teeth", 13, 13, 0, 9, {{"axis", 5, 1}}},
    {"gt2-idler", "20 teeth", 18, 18, 0, 9, {{"axis", 5, 1}}},
    {"gt2-idler", "60 teeth", 42, 42, 0, 9, {{"axis", 5, 1}}},
    {"gt2-belt", "6 mm wide", 500, 6, 0, 1.38},
    {"gt2-belt-clamp", "6 mm belt", 20, 18, 0, 10},
    {"gt2-belt-loop", "150 mm", 48.5, 48.5, 0, 6},
    {"gt2-belt-loop", "152 mm", 49.14, 49.14, 0, 6},
    {"gt2-belt-loop", "180 mm", 58.05, 58.05, 0, 6},
    {"gt2-belt-loop", "188 mm", 60.59, 60.59, 0, 6},
    {"gt2-belt-loop", "200 mm", 64.41, 64.41, 0, 6},
    {"gt2-belt-loop", "202 mm", 65.05, 65.05, 0, 6},
    {"gt2-belt-loop", "208 mm", 66.96, 66.96, 0, 6},
    {"gt2-belt-loop", "232 mm", 74.6, 74.6, 0, 6},
    {"gt2-belt-loop", "264 mm", 84.79, 84.79, 0, 6},
    {"gt2-belt-loop", "280 mm", 89.88, 89.88, 0, 6},
    {"gt2-belt-loop", "450 mm", 143.99, 143.99, 0, 6},
    {"gt2-belt-loop", "600 mm", 191.74, 191.74, 0, 6},
    {"gt2-belt-loop", "616 mm", 196.83, 196.83, 0, 6},
    {"gt2-belt-loop", "640 mm", 204.47, 204.47, 0, 6},
    {"gt2-belt-loop", "660 mm", 210.84, 210.84, 0, 6},
    {"gt2-belt-loop", "752 mm", 240.12, 240.12, 0, 6},
    {"gt2-belt-loop", "784 mm", 250.31, 250.31, 0, 6},
    {"gt2-belt-loop", "848 mm", 270.68, 270.68, 0, 6},
    {"gt2-belt-loop", "930 mm", 296.78, 296.78, 0, 6},
    {"gt2-belt-loop", "1100 mm", 350.89, 350.89, 0, 6},
    {"gt2-belt-loop", "1140 mm", 363.63, 363.63, 0, 6},
    {"gt2-belt-loop", "1164 mm", 371.26, 371.26, 0, 6},
    {"gt2-belt-loop", "1220 mm", 389.09, 389.09, 0, 6},
    {"gt2-belt-loop", "1228 mm", 391.64, 391.64, 0, 6},
    {"gt2-belt-loop", "1850 mm", 589.63, 589.63, 0, 6},
    {"gt2-belt-loop", "2400 mm", 764.7, 764.7, 0, 6},
    {"v-slot-2020", "2020", 20, 20, 0, 500, {{"bore 1", 4.2, 1}}, {{0, 0}}, 5.5},
    {"v-slot-2040", "2040", 20, 40, 0, 500, {{"bore 1", 4.2, 1}, {"bore 2", 4.2, 1}}, {{0, -10}, {0, 10}}, 5.5},
    {"c-beam-40x80", "40 × 80", 80, 40, 0, 500, {{"bore 1", 4.2, 1}, {"bore 6", 4.2, 1}},
     {{-30, -10}, {-10, -10}, {10, -10}, {30, -10}, {-30, 10}, {30, 10}}, 5.5},
});

// A plate 400 x 200 x 6 whose top a part is put on, at (60, 100).
void plate(Work &work) {
    work.good(commands::part("Plate"));
    work.good(commands::extrude("part-1", 400, 200, 6));
}

} // namespace

// R-LIB-014 TC-2 (C1 to C3, C5), V1: every size of every part, measured at its connectors, agrees with the table within 0.05 mm.
TEST(motion_shelf, parts_have_the_sizes_of_their_documents) {
    for (const auto &row : TABLE) {
        SCOPED_TRACE(row.id + " " + row.size);
        const auto &part = builtin(row.id);
        const auto shape = library_work::solid(part, row.size);
        const auto box = library_work::measures(shape);
        EXPECT_NEAR(box.high.x - box.low.x, row.x, 0.05);
        EXPECT_NEAR(box.high.y - box.low.y, row.y, 0.05);
        EXPECT_NEAR(-box.low.z, row.below, 0.05);
        EXPECT_NEAR(box.high.z, row.above, 0.05);
        for (const auto &bore : row.bores) {
            SCOPED_TRACE(bore.connector);
            auto from = place_at(part, row.size, bore.connector);
            from.z += bore.along;
            EXPECT_NEAR(2 * to_wall(shape, from), bore.diameter, 0.05);
        }
    }
}

// Every part of the two shelves is in the table, in every size: a part that comes later gets its row too.
TEST(motion_shelf, every_part_is_in_the_table) {
    for (const auto &part : library::builtin_library().parts)
        if (part.shelf == "motion" || part.shelf == "profiles")
            for (const auto &size : part.sizes)
                EXPECT_TRUE(std::any_of(TABLE.begin(), TABLE.end(), [&](const Measured &row) { return row.id == part.id && row.size == size.name; }))
                    << part.id << " " << size.name;
}

// The speed that a motor takes from its part (R-MOT-002 C1).
TEST(motion_shelf, the_gear_motor_states_its_speed) {
    const auto &part = builtin("gear-motor-n20");
    for (const auto &[gears, speed] : SPEEDS) {
        const auto values = library::values_of(part, gears + ", 6 V, " + std::to_string(speed) + " rpm", {});
        ASSERT_TRUE((std::holds_alternative<std::map<std::string, double, std::less<>>>(values))) << gears;
        EXPECT_EQ(std::get<0>(values).at("speed"), speed) << gears;
    }
}

// R-LIB-014 TC-2 (C5): what is put on a plate as a footprint cuts its holes where the table has them, all through the plate.
TEST(motion_shelf, holes_in_a_plate) {
    for (const auto &row : TABLE) {
        if (row.holes.empty() && row.pilot == 0)
            continue;
        SCOPED_TRACE(row.id + " " + row.size);
        Work work;
        plate(work);
        ASSERT_EQ(work.insert(builtin(row.id).text, R"("as":"footprint","size":")" + row.size + R"(","joint":)" + TOP + "," + place(60, 100, 6)), "ok");
        const auto cut = work.shape("extrude-1");
        for (const auto &hole : row.holes)
            for (const double z : {0.5, 5.5})
                EXPECT_NEAR(2 * to_wall(cut, {60 + hole[0], 100 + hole[1], z}), row.through, 0.05) << hole[0] << ", " << hole[1];
        if (row.pilot > 0)
            EXPECT_NEAR(2 * to_wall(cut, {60, 100, 5.5}), row.pilot, 0.05);
    }
}

// R-LIB-014 TC-1 (C1, C4): lengths that follow the project's settings, the process of what is cut and of what is bought, and limits.
TEST(motion_shelf, lengths_follow_settings_and_are_cut) {
    Work work;
    work.good(commands::part("Frame"));
    work.good(commands::make("add_parameter", R"({"name":"rail_len","formula":"600 mm"})"));
    work.good(commands::make("add_parameter", R"({"name":"rail_y","formula":"620 mm"})"));
    const auto add = [&](const std::string &id, const std::string &size, const std::string &length, double x) {
        return work.insert(builtin(id).text, R"("into":"part-1","size":")" + size + "\"" +
                                                 (length.empty() ? "" : R"(,"settings":{"length":")" + length + "\"}") + "," + place(x, 0, 0));
    };
    ASSERT_EQ(add("v-slot-2040", "2040", "=rail_len", 0), "ok");
    ASSERT_EQ(add("c-beam-40x80", "40 × 80", "=rail_y", 100), "ok");
    ASSERT_EQ(add("c-beam-40x80", "40 × 80", "=rail_y", 200), "ok");
    ASSERT_EQ(add("lead-screw-tr8", "TR8 × 8", "=rail_y - 40", 300), "ok");
    ASSERT_EQ(add("lead-screw-tr8", "TR8 × 8", "=rail_y - 40", 320), "ok");
    ASSERT_EQ(add("lead-nut-tr8", "TR8 × 8", "", 340), "ok");
    ASSERT_EQ(add("anti-backlash-nut-block-tr8", "TR8 × 8", "", 400), "ok");
    const std::vector<std::pair<std::string, double>> lengths = {{"1", 600}, {"2", 620}, {"3", 620}, {"4", 580}, {"5", 580}};
    for (const auto &[number, length] : lengths) {
        const auto box = work.measures("library_part-" + number);
        EXPECT_NEAR(box.high.z - box.low.z, length, 1e-6) << number;
    }
    const auto expect = [&](const std::string &part, double count, double length, const std::string &process) {
        SCOPED_TRACE(part);
        const auto rows = listed(work, part);
        ASSERT_EQ(rows.size(), 1U);
        EXPECT_EQ(rows.front().count, count);
        EXPECT_NEAR(rows.front().length, length, 1e-6);
        EXPECT_EQ(rows.front().process, process);
    };
    expect("v-slot-2040", 1, 600, "cut");
    expect("c-beam-40x80", 2, 620, "cut");
    expect("lead-screw-tr8", 2, 580, "cut");
    expect("lead-nut-tr8", 1, 0, "bought");
    expect("anti-backlash-nut-block-tr8", 1, 0, "bought");
    work.good(commands::make("edit_parameter", R"({"parameter":"parameter-2","formula":"640 mm"})"));
    expect("c-beam-40x80", 2, 640, "cut");
    for (const char *length : {"5 mm", "3001 mm"}) {
        const auto refused = add("v-slot-2040", "2040", length, 500);
        EXPECT_NE(refused, "ok") << length;
        EXPECT_NE(refused.find(std::string(length) == "5 mm" ? "10" : "3000"), std::string::npos) << refused;
    }
}

// R-LIB-014 C4: what is sawn to length is cut and everything else on the two shelves is bought, but for the belt clamp, which is printed.
TEST(motion_shelf, every_part_is_cut_or_bought) {
    int cut = 0, bought = 0;
    for (const auto &part : library::builtin_library().parts) {
        if (part.shelf != "motion" && part.shelf != "profiles")
            continue;
        SCOPED_TRACE(part.id);
        if (part.process == "print") {
            EXPECT_EQ(part.id, "gt2-belt-clamp");
            EXPECT_FALSE(part.bought);
            continue;
        }
        const bool sawn = std::find(part.exposed.begin(), part.exposed.end(), "length") != part.exposed.end();
        EXPECT_EQ(part.process, sawn ? "cut" : "");
        EXPECT_EQ(part.bought, !sawn);
        ++(sawn ? cut : bought);
    }
    EXPECT_EQ(cut, 8);
    EXPECT_EQ(bought, 17);
}

// F-LIB-1 N2: the process of a part is where it starts; people choose another one for the body, and its own one again.
TEST(motion_shelf, the_process_can_be_changed) {
    Work work;
    work.good(commands::part("Frame"));
    ASSERT_EQ(work.insert(builtin("smooth-rod-8").text, R"("into":"part-1",)" + place(0, 0, 0)), "ok");
    const auto process = [&](const std::string &chosen) {
        work.good(commands::make("set_process", R"({"bodies":["library_part-1"],"process":")" + chosen + "\"}"));
        return listed(work, "smooth-rod-8").at(0).process;
    };
    EXPECT_EQ(listed(work, "smooth-rod-8").at(0).process, "cut");
    EXPECT_EQ(process("print"), "print");
    EXPECT_EQ(process("cut"), "cut");
}

// R-LIB-014 TC-3 (C6): the holes of a rail are as many as go on its length, the same distance from both ends, and those in the host with them.
TEST(motion_shelf, a_rail_has_the_holes_that_fit) {
    const std::vector<std::pair<std::string, int>> lengths = {{"10 mm", 1}, {"34 mm", 1}, {"35 mm", 2}, {"100 mm", 5}, {"300 mm", 15}, {"1000 mm", 50}};
    const auto &rail = builtin("linear-rail-mgn9");
    for (const auto &[length, count] : lengths) {
        SCOPED_TRACE(length);
        const library::Settings settings{{"length", length}};
        const auto last = std::get<kernel::Vec3>(library::place_of(*library::connector_of(rail, "last hole"), rail, "MGN9", settings));
        EXPECT_NEAR(last.x, (count - 1) * 20, 1e-9);
        const auto shape = std::get<kernel::Shape>(library::build(rail, "MGN9", settings));
        const auto box = library_work::measures(shape);
        EXPECT_NEAR(-box.low.x, box.high.x - last.x, 1e-6) << "both ends alike";
        EXPECT_NEAR(to_wall(shape, {last.x, 0, 1}), 1.75, 1e-3);
        EXPECT_EQ(library_work::measures(std::get<kernel::Shape>(library::footprint(rail, "MGN9", settings))).solids, count);
    }
}

// R-LIB-015 TC-1 (C1, C3, C4): the wheels of a carriage plate, 2 x 2, their holes and their number in the parts list.
TEST(motion_shelf, wheels_of_a_carriage) {
    Work work;
    work.good(commands::part("Carriage"));
    work.good(commands::extrude("part-1", 120, 120, 6));
    const double whole = work.measures("extrude-1").volume;
    ASSERT_EQ(work.insert(builtin("v-wheel-kit").text, R"("joint":)" + TOP + "," + place(20, 20, 6)), "ok") << "a footprint unless people choose";
    const auto holes = [&] { return (whole - work.measures("extrude-1").volume) / (PI / 4 * 5.5 * 5.5 * 6); };
    const auto kits = [&] { return listed(work, "v-wheel-kit").at(0); };
    EXPECT_NEAR(holes(), 1, 1e-3);
    work.good(commands::make("add_pattern", R"({"part":"part-1","items":"body","body":"library_part-1","kind":"linear","direction1":[1,0,0],"count1":2,)"
                                            R"("spacing1":80,"direction2":[0,1,0],"count2":2,"spacing2":80})"));
    const auto drilled = [&](double spacing) {
        const auto shape = work.shape("extrude-1");
        for (const double x : {20.0, 20 + spacing})
            for (const double y : {20.0, 20 + spacing})
                EXPECT_NEAR(2 * to_wall(shape, {x, y, 3}), 5.5, 0.01) << x << ", " << y;
    };
    EXPECT_NEAR(holes(), 4, 1e-3);
    drilled(80);
    EXPECT_EQ(kits().count, 4);
    EXPECT_EQ(kits().process, "bought");
    work.good(commands::make("edit_pattern", R"({"feature":"pattern-1","spacing1":70,"spacing2":70})"));
    EXPECT_NEAR(holes(), 4, 1e-3);
    drilled(70);
    work.good(commands::make("edit_pattern", R"({"feature":"pattern-1","skip":["2,2"]})"));
    EXPECT_NEAR(holes(), 3, 1e-3);
    EXPECT_EQ(kits().count, 3);
}
