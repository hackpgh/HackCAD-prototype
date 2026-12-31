// A library part as a shape for a sketch (R-LIB-018): its outline from three sides, with rules that leave only its place free.
#include "library_work.h"

#include "core/drawing/lines.h"
#include "core/library/side_shape.h"
#include "core/sketch/curves.h"
#include "core/sketch/polygons.h"
#include "core/sketch/regions.h"
#include "core/sketch/solver.h"
#include "core/sketch/spline.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <string>
#include <variant>
#include <vector>

using namespace library_work;
using library::Side;
using sketch::Kind;

namespace {

constexpr std::array SIDES{Side::top, Side::front, Side::side};

// A part built for its sides; the test stops when it does not build.
library::SidePart seen(const library::Part &part, std::string_view size) {
    auto built = library::side_part(part, size);
    if (const auto *refusal = std::get_if<core::Refusal>(&built))
        throw std::runtime_error(refusal->reason);
    return std::get<library::SidePart>(std::move(built));
}

library::SideShape shape(const library::SidePart &part, Side side, bool inner = false) {
    auto made = library::shape_from(part, side, inner);
    if (const auto *refusal = std::get_if<core::Refusal>(&made))
        throw std::runtime_error(refusal->reason);
    return std::get<library::SideShape>(std::move(made));
}

// The entities that make edges.
std::vector<const sketch::Entity *> edges(const sketch::Sketch &sketch, Kind kind) {
    std::vector<const sketch::Entity *> list;
    for (const auto &entity : sketch.entities)
        if (!entity.construction && entity.kind == kind)
            list.push_back(&entity);
    return list;
}

struct Box {
    double left = std::numeric_limits<double>::max(), low = left, right = -left, high = -left;
    double width() const { return right - left; }
    double height() const { return high - low; }
};

// How far the edges of a sketch reach.
Box box_of(const sketch::Sketch &sketch) {
    Box box;
    constexpr int STEPS = 3600;
    for (const auto &entity : sketch.entities) {
        if (entity.construction || entity.kind == Kind::point)
            continue;
        for (const auto &curve : sketch::curves_of(sketch, entity))
            for (int i = 0; i <= STEPS; ++i) {
                const auto at = curve.at(curve.from + (curve.to - curve.from) * i / STEPS);
                box = {.left = std::min(box.left, at.x), .low = std::min(box.low, at.y), .right = std::max(box.right, at.x), .high = std::max(box.high, at.y)};
            }
    }
    return box;
}

// Circles about one middle look the same however they are turned: two ways to move are all that such a shape has.
bool turns_into_itself(const sketch::Sketch &sketch) {
    const sketch::Entity *first = nullptr;
    for (const auto &entity : sketch.entities) {
        if (entity.kind != Kind::circle)
            return false;
        if (!first)
            first = &entity;
        if (std::hypot(entity.numbers[0] - first->numbers[0], entity.numbers[1] - first->numbers[1]) > 1e-6)
            return false;
    }
    return first != nullptr;
}

// C6 and C8: only the place and the angle are free, no rule says what others say, and the named point is at 0,0. Moved and
// turned, the shape solves and keeps its form.
void expect_free_in_place_only(const library::SideShape &made, const std::string &what) {
    const auto &sketch = made.sketch;
    ASSERT_EQ(sketch::problem(sketch), std::nullopt) << what;
    const auto analysis = sketch::analyse(sketch);
    EXPECT_EQ(analysis.freedoms, turns_into_itself(sketch) ? 2 : 3) << what;
    EXPECT_TRUE(analysis.redundant.empty()) << what << ": " << analysis.redundant.size() << " redundant";
    EXPECT_TRUE(analysis.conflicting.empty()) << what;
    EXPECT_TRUE(sketch::unmet(sketch).empty()) << what;
    const auto middle = sketch::position(sketch, made.middle);
    ASSERT_TRUE(middle) << what;
    EXPECT_NEAR((*middle)[0], 0, 1e-6) << what;
    EXPECT_NEAR((*middle)[1], 0, 1e-6) << what;
    for (const auto &rule : sketch.constraints) {
        EXPECT_NE(rule.type, "lock") << what;
        EXPECT_NE(rule.type, "horizontal") << what;
        EXPECT_NE(rule.type, "vertical") << what;
    }
}

// Whether a circle with this middle and diameter is among them, exactly once.
long circles_at(const std::vector<const sketch::Entity *> &circles, double x, double y, double diameter) {
    return std::count_if(circles.begin(), circles.end(), [&](const auto *one) {
        return std::hypot(one->numbers[0] - x, one->numbers[1] - y) < 0.001 && std::abs(2 * one->numbers[2] - diameter) < 0.001;
    });
}

// The part's plate with another thickness, so thin that it has no outline from the front.
library::Part thin_plate() {
    const auto &magnet = builtin("disc-magnet");
    auto read = library::read_part(changed(magnet, [](json::Value &file) {
        for (auto &feature : std::get<json::Array>(at(at(file, "part"), "features").content))
            if (at(feature, "type").as<std::string>() && *at(feature, "type").as<std::string>() == "extrude") {
                std::get<json::Object>(feature.content).erase("formulas");
                at(at(feature, "params"), "distance") = json::Value{0.005};
            }
    }));
    if (const auto *refusal = std::get_if<core::Refusal>(&read))
        throw std::runtime_error(refusal->reason);
    return std::get<library::Part>(std::move(read));
}

class every_part_as_a_shape : public testing::TestWithParam<std::string> {};

std::vector<std::string> ids() {
    std::vector<std::string> list;
    for (const auto &part : library::builtin_library().parts)
        list.push_back(part.id);
    return list;
}

} // namespace

// R-LIB-018 TC-1 (C1, C3, C4, C5, C6, C8): a metric hex nut M3 from its three sides.
TEST(side_shape, hex_nut_from_three_sides) {
    const auto nut = seen(builtin("hex-nut-metric"), "M3");
    EXPECT_EQ(nut.name, "Hex nut (metric) M3");

    const auto top = shape(nut, Side::top);
    expect_free_in_place_only(top, "top");
    const auto sides = edges(top.sketch, Kind::line);
    ASSERT_EQ(sides.size(), 6U);
    EXPECT_TRUE(edges(top.sketch, Kind::circle).empty()); // the thread's hole is an inner edge
    ASSERT_EQ(top.sketch.polygons.size(), 1U);
    const auto polygon = sketch::polygon_of(top.sketch, {sides.front()->id});
    ASSERT_TRUE(polygon);
    EXPECT_TRUE(polygon->kept);
    EXPECT_EQ(polygon->polygon.sides.size(), 6U);
    const auto *circle = top.sketch.find(polygon->polygon.circle);
    ASSERT_TRUE(circle);
    EXPECT_NEAR(2 * circle->numbers[2], 6.351, 0.001);
    EXPECT_EQ(top.middle, (sketch::Ref{circle->id, sketch::Spot::center}));
    EXPECT_NEAR(box_of(top.sketch).width(), 6.351, 0.001);
    EXPECT_NEAR(box_of(top.sketch).height(), 5.5, 0.001);
    EXPECT_FALSE(top.held_as_one);

    for (const auto &[side, width] : {std::pair(Side::front, 6.351), std::pair(Side::side, 5.5)}) {
        const auto made = shape(nut, side);
        expect_free_in_place_only(made, library::name_of(side));
        EXPECT_EQ(edges(made.sketch, Kind::line).size(), 4U);
        EXPECT_NEAR(box_of(made.sketch).width(), width, 0.001);
        EXPECT_NEAR(box_of(made.sketch).height(), 2.4, 0.001);
        EXPECT_FALSE(made.held_as_one);
        // Two sizes and square corners make it a rectangle that people can read.
        EXPECT_EQ(std::count_if(made.sketch.constraints.begin(), made.sketch.constraints.end(), [](const auto &rule) { return rule.type == "length"; }), 2);
    }
}

// R-LIB-018 TC-1 (C4, C6): the shape moves and turns as one: its middle dragged away and one side turned, it is as wide as before.
TEST(side_shape, moves_as_one) {
    auto made = shape(seen(builtin("hex-nut-metric"), "M3"), Side::top);
    sketch::Drag drag(made.sketch, made.middle);
    const auto moved = drag.to(20, 10);
    ASSERT_EQ(moved.status, sketch::Status::solved);
    const auto *circle = moved.sketch.find(made.middle.entity);
    EXPECT_NEAR(circle->numbers[0], 20, 1e-6);
    EXPECT_NEAR(2 * circle->numbers[2], 6.351, 0.001);
}

// R-LIB-018 TC-2 (C2, C3, C5, C6): a NEMA 17 motor from its shaft side, without and with inner edges.
TEST(side_shape, motor_with_and_without_inner_edges) {
    const auto &part = builtin("stepper-motor-nema-17");
    const auto motor = seen(part, part.sizes.front().name);

    const auto outline = shape(motor, Side::top);
    expect_free_in_place_only(outline, "outline");
    EXPECT_EQ(edges(outline.sketch, Kind::line).size(), 4U);
    EXPECT_TRUE(edges(outline.sketch, Kind::circle).empty());
    EXPECT_NEAR(box_of(outline.sketch).width(), 42.3, 0.001);

    const auto whole = shape(motor, Side::top, true);
    expect_free_in_place_only(whole, "with inner edges");
    EXPECT_FALSE(whole.held_as_one);
    EXPECT_EQ(edges(whole.sketch, Kind::line).size(), 5U); // the four sides and the flat of the shaft
    const auto circles = edges(whole.sketch, Kind::circle);
    EXPECT_EQ(circles.size(), 5U); // the boss and four holes
    EXPECT_EQ(circles_at(circles, 0, 0, 22), 1);
    EXPECT_EQ(circles_at(circles, 0, 0, 5), 0);
    for (const double x : {-15.5, 15.5})
        for (const double y : {-15.5, 15.5})
            EXPECT_EQ(circles_at(circles, x, y, 3), 1) << x << ", " << y;
    EXPECT_EQ(edges(whole.sketch, Kind::arc).size(), 1U); // the round part of the shaft
}

// R-LIB-018 TC-2 (C9): a part so thin that it has no closed outline from the front says so, and still has one from the top.
TEST(side_shape, no_outline_gives_a_reason) {
    const auto plate = thin_plate();
    const auto part = seen(plate, plate.sizes.front().name);
    for (const auto side : {Side::front, Side::side}) {
        const auto made = library::shape_from(part, side, false);
        const auto *refusal = std::get_if<core::Refusal>(&made);
        ASSERT_TRUE(refusal) << library::name_of(side);
        EXPECT_EQ(refusal->reason, part.name + " has no closed outline from this side.");
    }
    EXPECT_EQ(edges(shape(part, Side::top).sketch, Kind::circle).size(), 1U);
}

// R-LIB-018 C3, C7: a round bar that leans to the right shows its upper end as an ellipse; the shape is held together and says so.
TEST(side_shape, a_leaning_bar_is_held_as_one) {
    const double lean = 0.5, c = std::cos(lean), s = std::sin(lean);
    const kernel::Plane across{{0, 0, 0}, {c, 0, -s}, {s, 0, c}};
    auto bar = kernel::extrude(kernel::Profile{{kernel::Circle{{0, 0}, 5}}, {}, across}, {s, 0, c}, 40);
    ASSERT_TRUE(bar);
    const library::SidePart part{.model = {}, .shape = *bar, .name = "Leaning bar", .turned = false};
    for (const bool inner : {false, true}) {
        const auto made = shape(part, Side::top, inner);
        expect_free_in_place_only(made, inner ? "with inner edges" : "outline");
        EXPECT_TRUE(made.held_as_one);
        EXPECT_NEAR(box_of(made.sketch).width(), 40 * s + 10 * c, 0.01);
        EXPECT_NEAR(box_of(made.sketch).height(), 10, 0.01);
        EXPECT_FALSE(sketch::regions(made.sketch).list.empty());
    }
}

// R-LIB-018 TC-3 (C1, C6, C7, V1): every built-in part at its smallest and its largest size, from three sides, without and with inner
// edges, is as large as its body is from there, with only its place free.
TEST_P(every_part_as_a_shape, is_as_large_as_the_body) {
    const auto &part = builtin(GetParam());
    std::vector<std::string> sizes{""};
    if (!part.sizes.empty()) {
        std::vector<std::pair<double, std::string>> by_length;
        for (const auto &size : part.sizes) {
            const auto measured = kernel::volume_and_box(solid(part, size.name));
            ASSERT_TRUE(measured);
            const auto &low = measured->low, &high = measured->high;
            by_length.emplace_back(std::hypot(high.x - low.x, high.y - low.y, high.z - low.z), size.name);
        }
        const auto [least, most] = std::minmax_element(by_length.begin(), by_length.end());
        sizes = {least->second};
        if (most->second != least->second)
            sizes.push_back(most->second);
    }
    for (const auto &size : sizes) {
        const auto built = seen(part, size);
        const auto body = measures(built.shape);
        for (const auto side : SIDES) {
            const auto [low, high] = core::drawing::seen_box(*core::drawing::look_of(side == Side::side ? "right" : library::name_of(side)), body.low, body.high);
            for (const bool inner : {false, true}) {
                const auto what = built.name + " " + library::name_of(side) + (inner ? " with inner edges" : "");
                const auto made = library::shape_from(built, side, inner);
                if (const auto *refusal = std::get_if<core::Refusal>(&made)) {
                    ADD_FAILURE() << what << ": " << refusal->reason; // no built-in part is without an outline
                    continue;
                }
                const auto &result = std::get<library::SideShape>(made);
                expect_free_in_place_only(result, what);
                const auto box = box_of(result.sketch);
                EXPECT_NEAR(box.width(), high.x - low.x, 0.01) << what;
                EXPECT_NEAR(box.height(), high.y - low.y, 0.01) << what;
                const bool curved = !edges(result.sketch, Kind::spline).empty() || !edges(result.sketch, Kind::ellipse).empty();
                EXPECT_EQ(result.held_as_one, curved) << what;
                EXPECT_FALSE(sketch::regions(result.sketch).list.empty()) << what;
            }
        }
    }
}

INSTANTIATE_TEST_SUITE_P(library, every_part_as_a_shape, testing::ValuesIn(ids()),
                         [](const testing::TestParamInfo<std::string> &info) {
                             auto name = info.param;
                             std::replace(name.begin(), name.end(), '-', '_');
                             return name;
                         });
