// Edge profiles (R-FEAT-026): a sketch profile run round picked edges as a cut, a join or a body of its own, through the
// commands that a member's clicks become.
#include "core/attach/body.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"
#include "core/kernel/rounds.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"

namespace {

using pattern_work::number;

// A point of a profile sketch: x into the face the edge bounds, y along the other face.
using Point = std::pair<double, double>;

// The stepped profile of TC-1: slopes of 0.7 and 2.15 mm at 45° and an upright part between them.
std::vector<Point> stepped(double upright = 1.8) {
    return {{0, 0}, {2.85, 0}, {0.7, 2.15}, {0.7, 2.15 + upright}, {0, 2.85 + upright}};
}

struct Bench : pattern_work::Work {
    int drawn = 0, features = 0;

    // A block from the origin with rounded corners in a sketch on the top plane; gives the ID of its extrude.
    std::string rounded(double width, double depth, double height, double corner) {
        const auto at = [](double u, double v) { return "[" + number(u) + "," + number(v) + "]"; };
        const auto line = [&](int n, double u0, double v0, double u1, double v1) {
            return R"({"id":"line-)" + std::to_string(n) + R"(","kind":"line","start":)" + at(u0, v0) + R"(,"end":)" + at(u1, v1) + "}";
        };
        const auto sketch = "sketch-" + std::to_string(++drawn);
        good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" +
                                              line(1, 0, 0, width, 0) + "," + line(2, width, 0, width, depth) + "," +
                                              line(3, width, depth, 0, depth) + "," + line(4, 0, depth, 0, 0) + R"(],"constraints":[]})"));
        if (corner > 0)
            good(commands::make("set_corners", R"({"feature":")" + sketch + R"(","entity":"line-1","preset":"each","value":)" +
                                                   number(corner) + "}"));
        good(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch + R"(","regions":[")" + region(sketch) +
                                               R"("],"distance":)" + number(height) + "}"));
        return "extrude-" + std::to_string(++extrudes);
    }

    // The name of the first region of a sketch.
    std::string region(const std::string &sketch) const {
        for (const auto &feature : model().parts[0]->features)
            if (feature->id == sketch) {
                const auto read = sketch::from_json(feature->params);
                const auto regions = sketch::regions(std::get<sketch::Sketch>(read)).list;
                return regions.empty() ? std::string() : regions[0].name;
            }
        return {};
    }

    // A profile sketch of straight lines through the points; closed unless `open`. Gives its ID.
    std::string profile(const std::vector<Point> &points, bool open = false) {
        std::string entities;
        const std::size_t count = open ? points.size() - 1 : points.size();
        for (std::size_t i = 0; i < count; ++i) {
            const auto &a = points[i], &b = points[(i + 1) % points.size()];
            entities += std::string(i ? "," : "") + R"({"id":"line-)" + std::to_string(i + 1) + R"(","kind":"line","start":[)" +
                        number(a.first) + "," + number(a.second) + R"(],"end":[)" + number(b.first) + "," + number(b.second) + "]}";
        }
        // The corners are joined, so that dragging one keeps the profile closed.
        std::string joins;
        for (std::size_t i = 0; i + 1 < count + (open ? 0 : 1); ++i)
            joins += std::string(i ? "," : "") + R"({"id":"j-)" + std::to_string(i + 1) + R"(","type":"coincident","refs":[{"entity":"line-)" +
                     std::to_string(i + 1) + R"(","at":"end"},{"entity":"line-)" + std::to_string((i + 1) % count + 1) + R"(","at":"start"}]})";
        good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"front","offset":0},"entities":[)" + entities +
                                              R"(],"constraints":[)" + joins + "]}"));
        return "sketch-" + std::to_string(++drawn);
    }

    // The edges round the top of a body, as picks: with `chain` the tangent chain from the top edge over line-1, else all.
    std::string top_loop(const std::string &extrude, bool chain = true) const {
        const auto body = core::attach::bodies_of(model())(extrude);
        EXPECT_TRUE(body);
        if (!body)
            return "[]";
        std::vector<std::uint32_t> edges;
        const auto count = kernel::measure(body->shape());
        for (std::uint32_t i = 1; count && i <= static_cast<std::uint32_t>(count->edges); ++i)
            if (const auto name = body->name_of(kernel::Part::edge, i, extrude);
                name && name->path.find("/end") != std::string::npos && (!chain || name->path.find("line-1/side") != std::string::npos))
                edges.push_back(i);
        if (chain && !edges.empty()) {
            const auto found = kernel::tangent_chain(body->shape(), edges.front());
            EXPECT_TRUE(found);
            if (found)
                edges = *found;
        }
        std::string picks;
        for (const auto edge : edges)
            if (const auto name = body->name_of(kernel::Part::edge, edge, extrude))
                picks += std::string(picks.empty() ? "" : ",") + R"({"feature":")" + extrude + R"(","path":")" + name->path + "\"}";
        return "[" + picks + "]";
    }

    // Runs a profile round edges; gives the ID of the feature.
    std::string run_profile(const std::string &sketch, const std::string &edges, const std::string &more = "") {
        good(commands::make("add_edge_profile", R"({"part":"part-1","sketch":")" + sketch + R"(","edges":)" + edges + more + "}"));
        return "edge_profile-" + std::to_string(++features);
    }

    // How far a line from a point outside, `outside` mm from the body, first goes into it; -1 when it misses.
    double depth(const std::string &body, const kernel::Vec3 &from, const kernel::Vec3 &direction, double outside) const {
        const auto hits = along(body, from, direction);
        return hits.empty() ? -1 : hits.front() - outside;
    }
};

// How far the cut of the stepped profile reaches into a side, at a depth below the top.
double expected_cut(double down, double upright = 1.8) {
    if (down <= 2.15)
        return 2.85 - down;
    if (down <= 2.15 + upright)
        return 0.7;
    return 0.7 - (down - 2.15 - upright);
}

} // namespace

// R-FEAT-026 TC-1: the stepped profile cut round the top loop of a block with rounded corners.
TEST(EdgeProfile, GridfinityCell) {
    Bench bench;
    const auto block = bench.rounded(42, 42, 5, 4);
    const auto profile = bench.profile(stepped());
    const auto loop = bench.top_loop(block);
    const auto cell = bench.run_profile(profile, loop, R"(,"operation":"cut")");
    EXPECT_EQ(bench.error(block, cell), "");
    EXPECT_EQ(bench.measures(block).solids, 1);

    // Sections through the middle of the four sides, from outside, at depths below the top.
    for (const double down : {0.1, 1.0, 2.0, 3.0, 4.3, 4.9}) {
        const double z = 5 - down;
        const double sides[] = {bench.depth(block, {21, -10, z}, {0, 1, 0}, 10), bench.depth(block, {52, 21, z}, {-1, 0, 0}, 10),
                                bench.depth(block, {21, 52, z}, {0, -1, 0}, 10), bench.depth(block, {-10, 21, z}, {1, 0, 0}, 10)};
        const double want = down < 4.65 ? expected_cut(down) : 0;
        for (const double side : sides) {
            EXPECT_NEAR(side, sides[0], 0.001) << "at " << down << " mm down";
            EXPECT_NEAR(side, want, 0.001) << "at " << down << " mm down";
        }
    }
    // In a corner, along the diagonal towards the centre of its arc: the slope is 45°.
    const double r = std::numbers::sqrt2 / 2;
    const auto radial = [&](double down) {
        return bench.depth(block, {4 - 10 * r, 4 - 10 * r, 5 - down}, {r, r, 0}, 10 - 4); // the rim is 4 mm from the centre
    };
    const double upper = radial(0.5), lower = radial(1.5);
    EXPECT_NEAR(std::atan2(upper - lower, 1.0) * 180 / std::numbers::pi, 45, 0.1);
}

// R-FEAT-026 TC-2: the foot from the same sketch with Clearance sits in the cell with the gap all round, also after the
// sketch changes.
TEST(EdgeProfile, MatchingFoot) {
    Bench bench;
    const auto block = bench.rounded(42, 42, 5, 4);
    const auto profile = bench.profile(stepped());
    const auto loop = bench.top_loop(block);
    const auto foot = bench.run_profile(profile, loop, R"(,"operation":"new_body","fit":"clearance")");
    const auto cell = bench.run_profile(profile, loop, R"(,"operation":"cut")");
    const auto check = [&](double upright) {
        const auto bin = bench.body(block), made = bench.body(foot);
        ASSERT_TRUE(bin.up_to_date) << bin.failed;
        ASSERT_TRUE(made.up_to_date) << made.failed << ": " << (bench.step(foot, foot).failure ? bench.step(foot, foot).failure->reason : "");
        ASSERT_TRUE(bin.solid && made.solid);
        const auto apart = kernel::gap(bin.solid->shape, made.solid->shape);
        ASSERT_TRUE(apart);
        EXPECT_NEAR(*apart, 0.25, 0.005) << "upright " << upright;
        // Points on the foot in the middle of the side over line-1: on the upper slope, the upright part and the lower slope.
        const double shift = 0.25 * std::numbers::sqrt2;
        const kernel::Vec3 points[] = {{21, 1.85 - shift, 5 - 1.0},
                                       {21, 0.45, 5 - (2.15 + upright / 2)},
                                       {21, 0.35, 5 - (2.85 + upright - shift - 0.35)}};
        for (const auto &point : points) {
            const auto on_foot = kernel::distance_to(made.solid->shape, point);
            const auto to_cell = kernel::distance_to(bin.solid->shape, point);
            ASSERT_TRUE(on_foot && to_cell);
            EXPECT_NEAR(*on_foot, 0, 0.005) << point.y << ", " << point.z;
            EXPECT_NEAR(*to_cell, 0.25, 0.005) << point.y << ", " << point.z;
        }
        // The cell has the height of the profile.
        EXPECT_NEAR(bench.depth(block, {21, -10, 5 - (2.15 + upright - 0.1)}, {0, 1, 0}, 10), 0.7, 0.001);
    };
    check(1.8);
    // The upright part becomes 2.3 mm: the lower slope moves down 0.5 mm.
    bench.good(commands::make("drag_sketch", R"({"feature":")" + profile + R"(","entity":"line-3","at":"end","to":[0.7,4.45]})"));
    bench.good(commands::make("drag_sketch", R"({"feature":")" + profile + R"(","entity":"line-4","at":"end","to":[0,5.15]})"));
    check(2.3);
    EXPECT_EQ(bench.error(block, cell), "");
}

// R-FEAT-026 TC-3: the lip joined upside down, a box with sharp corners, an open profile and a corner too tight.
TEST(EdgeProfile, LipSharpCornersAndErrors) {
    {
        Bench bench;
        const auto block = bench.rounded(42, 42, 5, 4);
        const auto profile = bench.profile(stepped());
        const auto lip = bench.run_profile(profile, bench.top_loop(block), R"(,"operation":"join","upsideDown":true)");
        EXPECT_EQ(bench.error(block, lip), "");
        const auto measured = bench.measures(block);
        EXPECT_EQ(measured.solids, 1) << "the lip is one body with the bin";
        EXPECT_NEAR(measured.high.z, 5 + 4.65, 1e-3);
    }
    {
        Bench bench;
        const auto box = bench.rounded(30, 20, 10, 0);
        const auto profile = bench.profile({{0, 0}, {2, 0}, {2, 2}, {0, 2}});
        const auto edges = bench.top_loop(box, false);
        EXPECT_EQ(json::parse(edges)->as<json::Array>()->size(), 4u);
        const auto cut = bench.run_profile(profile, edges, R"(,"operation":"cut")");
        EXPECT_EQ(bench.error(box, cut), "");
        // Mitred corners: the ring cut off is 2 mm square all round, no corner left and none cut twice.
        EXPECT_NEAR(bench.measures(box).volume, 30 * 20 * 10 - (30 * 20 - 26 * 16) * 2, 1e-3);
        for (const auto &[x, y] : {std::pair{1.0, 1.0}, {29.5, 0.5}, {29.0, 19.5}, {0.5, 19.0}}) {
            const auto hits = bench.along(box, {x, y, 100}, {0, 0, -1});
            ASSERT_FALSE(hits.empty());
            EXPECT_NEAR(hits.front(), 100 - 8, 1e-3) << x << ", " << y;
        }
    }
    {
        Bench bench;
        const auto block = bench.rounded(30, 30, 10, 2);
        const auto open = bench.profile({{0, 0}, {2, 0}, {2, 2}, {0, 2}}, true);
        const auto failed = bench.run_profile(open, bench.top_loop(block), R"(,"operation":"cut")");
        EXPECT_EQ(bench.error(block, failed), "open_profile");
        const auto report = bench.step(block, failed);
        ASSERT_TRUE(report.failure);
        EXPECT_NE(report.failure->reason.find("This profile is open"), std::string::npos) << report.failure->reason;
    }
    {
        // 5 mm wide towards the axis of a corner of 2 mm: the inner side of the bend.
        Bench bench;
        const auto block = bench.rounded(30, 30, 10, 2);
        const auto wide = bench.profile({{0, 0}, {5, 0}, {5, 1}, {0, 1}});
        const auto tight = bench.run_profile(wide, bench.top_loop(block), R"(,"operation":"cut")");
        EXPECT_EQ(bench.error(block, tight), "corner_too_tight");
        const auto report = bench.step(block, tight);
        ASSERT_TRUE(report.failure);
        EXPECT_NE(report.failure->part, 0u) << "the corner";
        EXPECT_NE(report.failure->reason.find("Profile too wide for this corner: "), std::string::npos) << report.failure->reason;
        EXPECT_NE(report.failure->reason.find("Edge between Top face and Side"), std::string::npos) << "names the corner: " << report.failure->reason;
        EXPECT_NE(report.failure->reason.find("reaches 5 mm towards the axis of a corner of 2 mm"), std::string::npos) << report.failure->reason;
    }
}

// Inset moves the profile away from the edge, and Other side turns it over the edge.
TEST(EdgeProfile, InsetAndOtherSide) {
    Bench bench;
    const auto box = bench.rounded(30, 20, 10, 0);
    const auto profile = bench.profile({{0, 0}, {2, 0}, {2, 2}, {0, 2}});
    const auto groove = bench.run_profile(profile, bench.top_loop(box, false), R"(,"operation":"cut","inset":3)");
    EXPECT_EQ(bench.error(box, groove), "");
    const auto in_groove = bench.along(box, {4, 10, 100}, {0, 0, -1}), on_rim = bench.along(box, {1, 10, 100}, {0, 0, -1});
    ASSERT_FALSE(in_groove.empty() || on_rim.empty());
    EXPECT_NEAR(in_groove.front(), 100 - 8, 1e-3) << "a groove 3 to 5 mm in";
    EXPECT_NEAR(on_rim.front(), 100 - 10, 1e-3) << "the rim is left";

    Bench outside;
    const auto other = outside.rounded(30, 20, 10, 0);
    const auto square = outside.profile({{0, 0}, {2, 0}, {2, 2}, {0, 2}});
    const auto band = outside.run_profile(square, outside.top_loop(other, false), R"(,"operation":"join","otherSide":true)");
    EXPECT_EQ(outside.error(other, band), "");
    const auto measured = outside.measures(other);
    EXPECT_NEAR(measured.low.x, -2, 1e-3) << "a band round the top, outside the box";
    EXPECT_NEAR(measured.high.z, 10, 1e-3);
}

// R-FEAT-026 C1: as a body of its own, the profile goes all the way round the loop and stays in the block's outline.
TEST(EdgeProfile, NewBodyGoesRoundTheLoop) {
    Bench bench;
    const auto block = bench.rounded(42, 42, 5, 4);
    const auto profile = bench.profile(stepped());
    const auto ring = bench.run_profile(profile, bench.top_loop(block), R"(,"operation":"new_body")");
    EXPECT_EQ(bench.error(ring, ring), "");
    const auto measured = bench.measures(ring);
    EXPECT_EQ(measured.solids, 1);
    EXPECT_NEAR(measured.low.x, 0, 1e-3);
    EXPECT_NEAR(measured.low.y, 0, 1e-3);
    EXPECT_NEAR(measured.high.x, 42, 1e-3);
    EXPECT_NEAR(measured.high.y, 42, 1e-3);
    EXPECT_NEAR(measured.low.z, 5 - 4.65, 1e-3);
    EXPECT_NEAR(measured.high.z, 5, 1e-3);
}
