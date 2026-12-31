// Facing, engraving and carving on parts (R-CAM-014, R-CAM-015): what comes from the model, what is said to the member, and that no path does harm.
#include "../drawing_parts.h"
#include "../hole_parts.h"
#include "machined.h"
#include "random_shapes.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;
using core::cam::Motion;
using core::cutting::Point;

namespace {

/** A V-bit in mm. */
cam::Bit pointed_bit(double diameter, double angle, double tip, double reach) {
    auto result = flat(diameter, reach);
    result.type = "v_bit";
    result.angle = angle;
    result.tip_width = tip;
    result.centre_cutting = false;
    return result;
}

/** A shape with straight sides that is cut into the top of a plate or stands on it. */
std::vector<std::string> on_top(double height, const std::vector<Point> &corners, double distance, bool cuts) {
    std::string lines, region;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto id = "line-" + std::to_string(i + 1);
        const auto next = corners[(i + 1) % corners.size()];
        lines += (i ? "," : "") + std::string(R"({"id":")") + id + R"(","kind":"line","start":)" + drawings::at(corners[i].x, corners[i].y) + R"(,"end":)" + drawings::at(next.x, next.y) + "}";
        region += (i ? "+" : "") + id;
    }
    return {commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":)" + std::to_string(height) + R"(},"entities":[)" + lines + R"(],"constraints":[]})"),
            commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-SKETCH","regions":[")" + region + R"("],"distance":)" + std::to_string(distance) + R"(,"operation":")" + (cuts ? R"(cut","reverse":true)" : R"(join")") + R"(,"body":"extrude-1"})")};
}

std::vector<Point> box(double left, double front, double right, double back) { return {{left, front}, {right, front}, {right, back}, {left, back}}; }

/** A plate with shapes in or on its top. */
std::vector<std::string> shaped(double width, double depth, double height, const std::vector<std::pair<std::vector<Point>, double>> &shapes) {
    auto steps = drawings::plate({}, width, depth, height);
    int number = 1;
    for (const auto &[corners, distance] : shapes)
        for (auto &one : on_top(height, corners, std::abs(distance), distance < 0)) {
            if (const auto place = one.find("SKETCH"); place != std::string::npos)
                one.replace(place, 6, std::to_string(number++));
            steps.push_back(std::move(one));
        }
    return steps;
}

bool says(const cam::Toolpath &path, const std::string &words) {
    return std::ranges::any_of(path.warnings, [&](const std::string &one) { return one.find(words) != std::string::npos; });
}

} // namespace

// tests: R-CAM-015/TC-1
TEST(facing, two_passes_take_off_what_is_above_the_part_from_beside_it) {
    Machined mill(drawings::plate({}, 200, 120, 10), {.margin = 0, .above = 2});
    auto bit = flat(12.7);
    bit.centre_cutting = false;
    mill.add("face", {}, bit, cutting({{"passes", num(2)}, {"stepover", num(90)}}));
    const auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    EXPECT_EQ(path.layers, 2);
    EXPECT_NEAR(path.numbers.depth.value(), 1, 1e-9);
    expect_safe(*mill.piece, path, bit);
    const auto left = harm_of(*mill.piece, path, end_of(bit)).left;
    const auto &block = mill.piece->block;
    for (double x = block.low.x + 0.5; x < block.high.x; x += 1.7)
        for (double y = block.low.y + 0.5; y < block.high.y; y += 1.7)
            ASSERT_NEAR(left.height({x, y}), mill.piece->top, 1e-6) << x << ", " << y;
    bool first = true;
    for (std::size_t i = 1; i < path.paths.at(0)->moves.size() && first; ++i)
        if (const auto &move = path.paths.at(0)->moves[i]; move.z < mill.piece->blank_top - 1e-6) {
            first = false;
            EXPECT_TRUE(move.to.x <= block.low.x - 6.35 || move.to.y <= block.low.y - 6.35 || move.to.x >= block.high.x + 6.35 || move.to.y >= block.high.y + 6.35);
        }
}

// tests: R-CAM-015/TC-2
TEST(facing, a_wall_beside_the_face_stays_and_the_strip_is_reported) {
    Machined mill(shaped(200, 120, 10, {{box(0, 110, 200, 120), 10}}));
    auto bit = flat(12.7);
    mill.add("face", mill.floors(), bit);
    const auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    EXPECT_TRUE(says(path, "The bit stays 0.5 mm off the wall beside this face. A strip as wide is not cut there."));
    expect_safe(*mill.piece, path, bit);
}

// trace: R-CAM-015.C2
TEST(facing, a_blank_as_high_as_the_part_has_nothing_to_take_off) {
    Machined mill(drawings::plate({}, 100, 60, 10));
    mill.add("face", {}, flat(12.7));
    EXPECT_NE(mill.last().problem.find("nothing to take off"), std::string::npos);
}

// tests: R-CAM-014/TC-1
TEST(engraving, lines_of_the_model_are_as_wide_as_drawn) {
    Machined mill(shaped(80, 40, 10, {{box(10, 10, 70, 10.508), -0.5}, {box(10, 20, 70, 20.508), -0.5}}));
    const auto bit = pointed_bit(6.35, 60, 0, 15);
    mill.add("engrave", mill.floors(), bit);
    const auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    ASSERT_FALSE(path.floors.empty());
    for (const double floor : path.floors)
        EXPECT_NEAR(mill.piece->top - floor, 0.44, 0.005);
    expect_safe(*mill.piece, path, bit);
}

// tests: R-CAM-014/TC-4
TEST(engraving, a_line_narrower_than_the_tip_is_reported_with_both_widths) {
    Machined mill(shaped(80, 40, 10, {{box(10, 10, 70, 10.1), -0.5}}));
    mill.add("engrave", mill.floors(), pointed_bit(6.35, 60, 0.2, 15));
    const auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    EXPECT_TRUE(says(path, "wider than drawn: 0.2 mm instead of 0.1 mm")) << (path.warnings.empty() ? "" : path.warnings[0]);
    EXPECT_FALSE(path.unreached.empty());
}

// tests: R-CAM-014/TC-3
TEST(carving, a_wide_stroke_gets_a_flat_floor_above_the_underside) {
    Machined mill(shaped(120, 80, 12, {{box(20, 20, 100, 60), -11.5}}));
    const auto bit = pointed_bit(12.7, 60, 0, 15);
    mill.add("v_carve", mill.floors(), bit);
    const auto path = mill.last();
    ASSERT_EQ(path.problem, "");
    EXPECT_LE(mill.piece->top - path.floors.at(0), 11 + 1e-6);
    EXPECT_GT(mill.piece->top - path.floors.at(0), 10.99);
    EXPECT_TRUE(says(path, "The floor is flat there"));
    expect_safe(*mill.piece, path, bit);
}

// trace: R-CAM-014.C2
TEST(engraving, a_bit_without_an_angle_or_a_point_is_refused) {
    Machined mill(shaped(80, 40, 10, {{box(10, 10, 70, 10.508), -0.5}}));
    mill.add("engrave", mill.floors(), flat(3));
    EXPECT_NE(mill.last().problem.find("Only a V-bit"), std::string::npos);
    auto bit = pointed_bit(6, 60, 0, 15);
    bit.angle = {};
    mill.add("engrave", mill.floors(), bit);
    EXPECT_NE(mill.last().problem.find("angle"), std::string::npos);
}

namespace {

struct RandomTops : testing::TestWithParam<unsigned> {};

} // namespace

// tests: R-CAM-014/TC-5, R-CAM-015/TC-3
// trace: A-CAM-1.K3
TEST_P(RandomTops, no_path_that_is_ready_does_harm) {
    random_shapes::Source random(GetParam());
    const double high = random.from(4, 20);
    // A shape with slanting sides in the left half, and a wall at the right.
    const double left = random.from(5, 12), right = random.from(25, 45), back = random.from(8, 30);
    const std::vector<Point> corners{{left, 5}, {right, random.from(5, 7)}, {right - random.from(0, 10), 5 + back}, {left + random.from(0, 8), 5 + random.from(3, 30)}};
    const double wall = random.from(1, 8);
    Machined mill(shaped(80, 45, high, {{corners, -random.from(0.3, high * 0.9)}}), {.margin = random.from(0, 10), .above = random.below(2) ? random.from(0.2, 4) : 0, .under = random.below(2) ? 2.0 : 0.0});
    Machined walled(shaped(80, 45, high, {{box(80 - random.from(4, 20), 0, 80, 45), wall}}), {.margin = random.from(0, 10), .above = random.below(2) ? random.from(0, 3) : 0});
    int ready = 0;
    const auto check = [&](Machined &on, const std::string &type, json::Array geometry, const cam::Bit &bit, json::Object settings, json::Object need = {}) {
        on.add(type, std::move(geometry), bit, std::move(settings), std::move(need));
        const auto path = on.last();
        SCOPED_TRACE(type + " with " + std::to_string(bit.width()) + " and " + std::to_string(bit.cutting_length) + " long");
        if (path.progress != cam::Progress::ready) {
            EXPECT_NE(path.problem, "");
            return;
        }
        ++ready;
        expect_safe(*on.piece, path, bit, {.deeper = says(path, "The model has them only")});
    };
    for (int turn = 0; turn < 2; ++turn) {
        auto bit = pointed_bit(random.from(3, 20), random.from(20, 120), random.below(2) ? random.from(0, 0.5) : 0, random.from(3, 25));
        check(mill, "v_carve", mill.floors(), bit, cutting({{"depthPerPass", num(random.from(0.5, 3))}}));
        check(mill, "engrave", mill.floors(), bit, cutting(), {{"line", num(random.from(0.6, 3))}});
        auto wide = flat(random.from(3, 25), random.from(3, 25));
        wide.centre_cutting = random.below(2) == 0;
        auto settings = cutting({{"stepover", num(random.from(5, 90))}});
        if (random.below(2))
            settings.emplace("passes", num(1 + random.below(4)));
        check(walled, "face", turn ? walled.floors() : json::Array{}, wide, settings);
    }
    RecordProperty("ready", ready);
}

INSTANTIATE_TEST_SUITE_P(parts, RandomTops, testing::Range(1U, 25U));
