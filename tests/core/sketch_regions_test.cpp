// The closed regions of a sketch (R-SKT-011).
#include "core/sketch/regions.h"
#include "core/sketch/solver.h"
#include "sketch_fixtures.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

using namespace fixtures;
using sketch::regions;
using sketch::Regions;

namespace {

/** The areas, smallest first. */
std::vector<double> areas(const Regions &found) {
    std::vector<double> all;
    for (const auto &region : found.list)
        all.push_back(region.area);
    std::sort(all.begin(), all.end());
    return all;
}

/** The area of the outlines that a region is drawn with. */
double drawn_area(const sketch::Region &region) {
    double all = 0;
    for (std::size_t o = 0; o < region.outlines.size(); ++o) {
        double twice = 0;
        const auto &corners = region.outlines[o];
        for (std::size_t i = 0; i < corners.size(); ++i)
            twice += sketch::cross(corners[i], corners[(i + 1) % corners.size()]);
        all += (o == 0 ? 1 : -1) * std::abs(twice) / 2;
    }
    return all;
}

/** Lines from corner to corner and back to the first. */
Sketch outline(const std::vector<XY> &corners) {
    Sketch s;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const XY a = corners[i], b = corners[(i + 1) % corners.size()];
        s.entities.push_back(line("line-" + std::to_string(i + 1), a.x, a.y, b.x, b.y));
    }
    return s;
}

} // namespace

// R-SKT-011 TC-1: a hole is taken from the area around it, and is a region of its own.
TEST(SketchRegions, a_circle_in_a_rectangle_is_a_hole_and_a_region) {
    Sketch s = rectangle(0, 0, 100, 60);
    s.entities.push_back(circle("circle-5", 50, 30, 10));
    const auto found = regions(s);
    ASSERT_EQ(found.list.size(), 2u);
    EXPECT_NEAR(areas(found)[0], 314.16, 0.01);
    EXPECT_NEAR(areas(found)[1], 5685.84, 0.01);
    EXPECT_TRUE(found.crossings.empty());
    for (const auto &region : found.list) {
        const bool plate = region.area > 1000;
        EXPECT_EQ(region.outlines.size(), plate ? 2u : 1u);
        EXPECT_EQ(sketch::contains(region, {50, 30}), !plate);
        EXPECT_EQ(sketch::contains(region, {5, 5}), plate);
        EXPECT_FALSE(sketch::contains(region, {-5, 5}));
        EXPECT_NEAR(drawn_area(region), region.area, 1);
    }
}

// R-SKT-011 TC-2: names come from the entities, not from where they are.
TEST(SketchRegions, names_stay_when_sizes_change) {
    Sketch s = rectangle(0, 0, 100, 60);
    rule(s, "length", {whole("line-1")}, 100);
    s.entities.push_back(circle("circle-5", 50, 30, 10));
    const auto before = regions(s);
    s.constraints.back().value = 140;
    s.entities.back().numbers[0] += 10;
    const auto solved = sketch::solve(s);
    ASSERT_EQ(solved.status, sketch::Status::solved);
    const auto after = regions(solved.sketch);
    ASSERT_EQ(before.list.size(), 2u);
    ASSERT_EQ(after.list.size(), 2u);
    EXPECT_NEAR(areas(after)[1], 140 * 60 - 314.16, 0.01);
    for (const auto &region : before.list) {
        const bool kept = std::any_of(after.list.begin(), after.list.end(),
                                      [&](const auto &other) { return other.name == region.name; });
        EXPECT_TRUE(kept) << region.name;
    }
}

// R-SKT-011 TC-4, without the window: the crossing is told instead of a region.
TEST(SketchRegions, an_outline_that_crosses_itself_has_no_region) {
    const auto found = regions(outline({{0, 0}, {40, 30}, {40, 0}, {0, 30}}));
    EXPECT_TRUE(found.list.empty());
    ASSERT_EQ(found.crossings.size(), 1u);
    EXPECT_NEAR(found.crossings[0].at.x, 20, 1e-9);
    EXPECT_NEAR(found.crossings[0].at.y, 15, 1e-9);
    EXPECT_EQ(found.crossings[0].entities, (std::pair<std::string, std::string>{"line-1", "line-3"}));
}

TEST(SketchRegions, curves_that_cut_each_other_make_the_smallest_areas) {
    Sketch two;
    two.entities = {circle("circle-1", 0, 0, 10), circle("circle-2", 10, 0, 10)};
    const double lens = 100 * (2 * std::numbers::pi / 3 - std::sqrt(3.0) / 2), whole_circle = 100 * std::numbers::pi;
    const auto found = areas(regions(two));
    ASSERT_EQ(found.size(), 3u);
    EXPECT_NEAR(found[0], std::min(lens, whole_circle - lens), 1e-6);
    EXPECT_NEAR(found[0] + found[1] + found[2], 2 * whole_circle - lens, 1e-6);

    Sketch split = rectangle(0, 0, 100, 60);
    split.entities.push_back(line("line-5", 30, 0, 30, 60));
    EXPECT_EQ(regions(split).list.size(), 2u);
    split.entities.back() = line("line-5", 30, -10, 30, 70); // it also splits when it goes past the edges
    EXPECT_EQ(regions(split).list.size(), 2u);
    split.entities.back().construction = true;
    EXPECT_EQ(regions(split).list.size(), 1u);
    split.entities.back().construction = false;
    split.entities.back().reference = true; // an edge from elsewhere bounds like a drawn one (R-SKT-026 C6)
    EXPECT_EQ(regions(split).list.size(), 2u);
}

TEST(SketchRegions, ends_must_meet) {
    Sketch open = outline({{0, 0}, {40, 0}, {40, 30}});
    ASSERT_EQ(regions(open).list.size(), 1u);
    EXPECT_NEAR(regions(open).list[0].area, 600, 1e-9);
    open.entities.back().numbers[3] += 2e-6;
    EXPECT_TRUE(regions(open).list.empty());
    open.entities.back().numbers[3] -= 1.5e-6;
    EXPECT_EQ(regions(open).list.size(), 1u);
}

TEST(SketchRegions, a_region_in_a_hole_is_not_a_hole_of_the_outermost) {
    Sketch rings;
    rings.entities = {circle("circle-1", 0, 0, 30), circle("circle-2", 0, 0, 20), circle("circle-3", 0, 0, 10),
                      ellipse("ellipse-4", 100, 0, 112, 0, 5)};
    const double pi = std::numbers::pi;
    const auto found = areas(regions(rings));
    ASSERT_EQ(found.size(), 4u);
    EXPECT_NEAR(found[0], 13 * 5 * pi, 1e-9);
    EXPECT_NEAR(found[1], 100 * pi, 1e-9);
    EXPECT_NEAR(found[2], 300 * pi, 1e-9);
    EXPECT_NEAR(found[3], 500 * pi, 1e-9);
}
