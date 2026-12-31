// The room that a bit has in a body, read off shapes that the kernel makes (R-CAM-010, R-CAM-011).
#include "../solids.h"
#include "core/cam/workpiece.h"
#include "random_shapes.h"

#include <gtest/gtest.h>

using namespace core::cam;
using namespace random_shapes;
using core::cutting::Form;

namespace {

constexpr double R = 3.175;

kernel::Outline outline(const Ring &ring) {
    const auto on = [](Point p) { return kernel::Point2{p.x, p.y}; };
    kernel::Outline result;
    for (const auto &piece : ring)
        if (piece.form == Form::line)
            result.emplace_back(kernel::Line{on(piece.from), on(piece.to)});
        else if (core::cutting::whole(piece))
            result.emplace_back(kernel::Circle{on(piece.centre), piece.radius});
        else
            result.emplace_back(kernel::Arc{on(piece.from), on(core::cutting::at(piece, 0.5)), on(piece.to)});
    return result;
}

/** A solid over an outline from one height to another. */
kernel::Shape solid(const Ring &ring, double from, double to, const std::vector<Ring> &holes = {}) {
    kernel::Profile profile{outline(ring), {}, {{0, 0, from}, {1, 0, 0}, {0, 0, 1}}};
    for (const auto &hole : holes)
        profile.holes.push_back(outline(hole));
    return *kernel::extrude(profile, {0, 0, 1}, to - from);
}

kernel::Shape without(const kernel::Shape &shape, const kernel::Shape &tool) { return *kernel::combine(kernel::Boolean::cut, shape, tool); }

/** The part in its blank: 10 thick, with its top at 0, the blank around it with a margin and more or less than that on top. */
struct Bench {
    Workpiece piece;

    explicit Bench(const kernel::Shape &shape, double over = 0, const Frame &frame = {{0, 0, 0}}) : piece(made(shape, over, frame)) {}
    static Workpiece made(const kernel::Shape &shape, double over, const Frame &frame) {
        const auto body = core::attach::named(shape, "Part", {});
        const auto box = *kernel::bounding_box(shape);
        return *workpiece(body, {{box.low.x - 10, box.low.y - 10, box.low.z}, {box.high.x + 10, box.high.y + 10, box.high.z + over}}, frame);
    }

    /** The flat faces that look up at a height. */
    std::vector<std::uint32_t> floors(double z) const {
        std::vector<std::uint32_t> result;
        for (std::uint32_t face = 1; face <= piece.faces.size(); ++face)
            if (piece.facing(face) == 1 && std::abs(piece.heights(face).first - z) < 1e-6)
                result.push_back(face);
        return result;
    }
    /** The wall whose middle is nearest to a point. */
    std::uint32_t wall(double x, double y, double z = -5) const {
        std::uint32_t best = 0;
        double least = 1e300;
        for (std::uint32_t face = 1; face <= piece.faces.size(); ++face) {
            const auto c = piece.faces[face - 1].centre;
            if (const double off = std::hypot(c.x - x, c.y - y, c.z - z); !piece.facing(face) && off < least) {
                least = off;
                best = face;
            }
        }
        return best;
    }
    Room pocket(double z, std::optional<double> depth = {}) const { return pocket_room(piece, {floors(z), {}}, R, depth); }
};

const Ring PLATE = rectangle({0, 0}, {100, 60});

/** How far the edges of two rooms are apart at most, looked at along the first. */
double off(const Space &one, const Space &other) {
    double most = 0;
    for (const auto &ring : one.rings())
        for (const auto &piece : ring)
            for (const double t : {0.0, 0.25, 0.5, 0.75})
                most = std::max(most, other.nearest(core::cutting::at(piece, t)).distance);
    return most;
}

} // namespace

// tests: R-CAM-010/C1
TEST(Workpiece, AClosedPocketIsItsWallAndItsIslands) {
    const auto wall = rectangle({20, 10}, {80, 50}), island = circle({50, 30}, 5);
    const Bench bench(without(solid(PLATE, -10, 0), solid(wall, -4, 1, {island})));
    const auto room = bench.pocket(-4);
    ASSERT_EQ(room.problem, "");
    ASSERT_EQ(room.floors.size(), 1U);
    EXPECT_NEAR(room.floors[0].z, -4, 1e-9);
    ASSERT_EQ(room.floors[0].room.rings().size(), 2U);
    EXPECT_LT(off(room.floors[0].room, Space({wall, random_shapes::island(island)})), 1e-6);
    EXPECT_TRUE(room.floors[0].room.holds({25, 15}));
    EXPECT_FALSE(room.floors[0].room.holds({50, 30}));
    EXPECT_TRUE(room.warnings.empty());
}

// tests: R-CAM-010/C1
TEST(Workpiece, WhereAPocketHasNoWallTheBitRunsOutOverTheSide) {
    const Bench bench(without(solid(PLATE, -10, 0), solid(rectangle({40, -1}, {59, 61}), -4, 1)));
    const auto room = bench.pocket(-4);
    ASSERT_EQ(room.problem, "");
    ASSERT_EQ(room.floors.size(), 1U);
    const auto &space = room.floors[0].room;
    EXPECT_TRUE(space.holds({50, -R}));
    EXPECT_TRUE(space.holds({50, 60 + R}));
    EXPECT_FALSE(space.holds({39, 30}));
    const auto ways = space.inset(R);
    ASSERT_TRUE(ways && !ways->empty());
    double low = 1e300, high = -1e300;
    for (const auto &ring : *ways) {
        low = std::min(low, box_of(ring).low.y);
        high = std::max(high, box_of(ring).high.y);
    }
    EXPECT_LT(low, 0);
    EXPECT_GT(high, 60);
}

TEST(Workpiece, ALedgeInAPocketStandsInTheDeeperFloorOnly) {
    auto shape = without(solid(PLATE, -10, 0), solid(rectangle({20, 10}, {80, 50}), -4, 1));
    shape = without(shape, solid(rectangle({40, 20}, {60, 40}), -8, -3));
    const Bench bench(shape);
    const auto upper = bench.pocket(-4), lower = bench.pocket(-8);
    ASSERT_EQ(upper.problem + lower.problem, "");
    EXPECT_NEAR(core::cam::box_of(lower.floors.at(0).room.rings().at(0)).width(), 20, 1e-6);
    // The hole in its floor is free as well: nothing of the part is lost there.
    EXPECT_NEAR(core::cam::box_of(upper.floors.at(0).room.rings().at(0)).width(), 60, 1e-6);
    EXPECT_TRUE(upper.floors[0].room.holds({50, 30}));
    const auto both = pocket_room(bench.piece, {{bench.floors(-4).at(0), bench.floors(-8).at(0)}, {}}, R, {});
    ASSERT_EQ(both.floors.size(), 2U);
    EXPECT_GT(both.floors[0].z, both.floors[1].z);
}

TEST(Workpiece, WhatLeansOverAFloorIsLeftOutAndSaid) {
    // A slot under a lip: the bit goes as far as the lip.
    auto shape = without(solid(PLATE, -10, 0), solid(rectangle({20, 10}, {80, 50}), -6, 1));
    shape = without(shape, solid(rectangle({10, 10}, {25, 50}), -6, -3));
    const auto room = Bench(shape).pocket(-6);
    ASSERT_EQ(room.problem, "");
    ASSERT_EQ(room.warnings.size(), 1U);
    EXPECT_NEAR(core::cam::box_of(room.floors.at(0).room.rings().at(0)).width(), 60, 0.03);
    // A floor in a closed hollow cannot be reached at all.
    const auto hollow = Bench(without(solid(PLATE, -10, 0), solid(rectangle({20, 10}, {80, 50}), -6, -3))).pocket(-6);
    EXPECT_NE(hollow.problem, "");
    EXPECT_TRUE(hollow.floors.empty());
}

TEST(Workpiece, ADepthThatIsTypedCutsLessDeepAndNeverIntoThePart) {
    const Bench bench(without(solid(PLATE, -10, 0), solid(rectangle({20, 10}, {80, 50}), -4, 1)));
    EXPECT_NEAR(bench.pocket(-4, 3).floors.at(0).z, -3, 1e-9);
    EXPECT_NE(bench.pocket(-4, 5).problem, "");
    EXPECT_NE(bench.pocket(0).problem, "");
    EXPECT_EQ(Bench(solid(PLATE, -10, 0), 2).pocket(0).problem, "") << "there is something of the blank over the top";
}

// tests: R-CAM-011/C1
TEST(Workpiece, AContourGoesOutsideAroundThePartAndInsideAnOpening) {
    const Bench bench(without(solid(PLATE, -10, 0), solid(circle({50, 30}, 12), -11, 1)));
    const auto around = contour_room(bench.piece, {{bench.wall(50, 0)}, {}}, R, {});
    ASSERT_EQ(around.problem, "");
    ASSERT_EQ(around.floors.size(), 1U);
    EXPECT_TRUE(around.floors[0].through);
    EXPECT_NEAR(around.floors[0].z, -10.5, 1e-9);
    ASSERT_EQ(around.floors[0].along.size(), 1U);
    EXPECT_EQ(around.floors[0].along[0].second, Side::outside);
    EXPECT_NEAR(core::cam::box_of(around.floors[0].room.rings()[around.floors[0].along[0].first]).width(), 100, 1e-6);

    const auto opening = contour_room(bench.piece, {{bench.wall(50, 30)}, {}}, R, {});
    ASSERT_EQ(opening.problem, "");
    ASSERT_EQ(opening.floors.at(0).along.size(), 1U);
    EXPECT_EQ(opening.floors[0].along[0].second, Side::inside);
    EXPECT_NEAR(core::cam::box_of(opening.floors[0].room.rings().at(0)).width(), 24, 1e-6);

    // All four sides are one contour, and the flat top stands for the outline around it.
    EXPECT_EQ(contour_room(bench.piece, {{bench.wall(50, 0), bench.wall(100, 30), bench.wall(0, 30)}, {}}, R, {}).floors.at(0).along.size(), 1U);
    EXPECT_EQ(contour_room(bench.piece, {bench.floors(0), {}}, R, {}).floors.at(0).along.at(0).second, Side::outside);
}

TEST(Workpiece, AContourGetsBelowABevelAtTheFootOfItsWall) {
    // The part gets narrower at its foot: the outline that counts is the wide one above it.
    const kernel::Outline side{kernel::Line{{0, 0}, {98, 0}}, kernel::Line{{98, 0}, {100, 2}}, kernel::Line{{100, 2}, {100, 10}}, kernel::Line{{100, 10}, {0, 10}}, kernel::Line{{0, 10}, {0, 0}}};
    const Bench bench(*kernel::extrude({side, {}, {{0, 0, -10}, {1, 0, 0}, {0, -1, 0}}}, {0, 1, 0}, 60));
    const auto room = contour_room(bench.piece, {{bench.wall(100, 30, -4)}, {}}, R, {});
    ASSERT_EQ(room.problem, "");
    ASSERT_EQ(room.floors.size(), 1U);
    EXPECT_TRUE(room.floors[0].through);
    EXPECT_NEAR(core::cam::box_of(room.floors[0].room.rings()[room.floors[0].along.at(0).first]).width(), 100, 0.02);
}

TEST(Workpiece, TurnedOverTheSameFaceLooksUp) {
    const auto shape = without(solid(PLATE, -10, 0), solid(rectangle({20, 10}, {80, 30}), -11, -6));
    const Bench upright(shape);
    const Bench turned(shape, 0, {{0, 60, -10}, {1, 0, 0}, {0, -1, 0}, {0, 0, -1}});
    ASSERT_TRUE(upright.floors(-6).empty());
    const auto room = turned.pocket(-4);
    ASSERT_EQ(room.problem, "");
    const auto box = core::cam::box_of(room.floors.at(0).room.rings().at(0));
    EXPECT_NEAR(box.low.y, 30, 1e-6);
    EXPECT_NEAR(box.high.y, 50, 1e-6);
    std::uint32_t below = 0;
    for (std::uint32_t face = 1; face <= upright.piece.faces.size(); ++face)
        if (upright.piece.facing(face) == -1)
            below = face;
    EXPECT_NE(pocket_room(upright.piece, {{below}, {}}, R, {}).problem.find("another setup"), std::string::npos);
}

// tests: R-CAM-010/C1
TEST(Workpiece, PocketsOfAnyShapeAreReadAsTheyAre) {
    int read = 0;
    for (unsigned seed = 1; seed <= 25; ++seed) {
        const auto area = random_shapes::area(seed);
        const Space wanted(area);
        core::cutting::Box box;
        for (const auto &ring : area)
            box.add(core::cam::box_of(ring));
        const auto plate = rectangle(box.low - Point{10, 10}, box.high + Point{10, 10});
        const auto tool = solid(area.front(), -4, 1, {area.begin() + 1, area.end()});
        const Bench bench(without(solid(plate, -10, 0), tool));
        const auto floors = bench.floors(-4);
        ASSERT_FALSE(floors.empty()) << seed;
        const auto room = pocket_room(bench.piece, {floors, {}}, R, {});
        ASSERT_EQ(room.problem, "") << seed;
        ASSERT_EQ(room.floors.size(), floors.size()) << seed;
        for (const auto &floor : room.floors)
            EXPECT_LT(off(floor.room, wanted), 1e-4) << seed;
        if (floors.size() == 1) {
            EXPECT_LT(off(wanted, room.floors[0].room), 1e-4) << seed;
            ++read;
        }
        Source random(seed + 1000);
        for (int i = 0; i < 200; ++i) {
            const Point p{random.from(box.low.x, box.high.x), random.from(box.low.y, box.high.y)};
            if (wanted.nearest(p).distance > 0.01) {
                EXPECT_EQ(std::ranges::any_of(room.floors, [&](const Floor &floor) { return floor.room.holds(p); }), wanted.holds(p)) << seed;
            }
        }
    }
    EXPECT_GT(read, 15);
}
