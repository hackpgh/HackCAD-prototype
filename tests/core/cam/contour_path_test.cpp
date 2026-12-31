// Cutting along a contour with tabs (R-CAM-011): the bit is swept along the path through a blank of small squares.
#include "milled.h"
#include "random_shapes.h"

#include <gtest/gtest.h>

using namespace core::cam;
using namespace random_shapes;

namespace {

constexpr double R = 3.175;

/** All around a part, which is given as contours with the part on their left. */
Space around(const std::vector<Ring> &part, double wide) {
    core::cutting::Box box;
    std::vector<Ring> rings;
    for (const auto &ring : part) {
        box.add(box_of(ring));
        rings.push_back(island(ring));
    }
    rings.insert(rings.begin(), rectangle(box.low - Point{wide, wide}, box.high + Point{wide, wide}));
    return Space(rings);
}

/** The contours at the part, without the one at the outer rectangle. */
std::vector<Ring> at_part(const Space &room, double distance) {
    auto rings = room.inset(distance).value();
    std::erase_if(rings, [](const Ring &ring) { return core::cutting::area(core::cutting::trace(ring, 0.01)) > 0; });
    return rings;
}

std::vector<Tabs> with_tabs(const std::vector<Ring> &contours, int count, double width, double top) {
    std::vector<Tabs> result;
    for (const auto &ring : contours)
        result.push_back({.all = lay_tabs(ring, count, width, R), .top = top});
    return result;
}

} // namespace

// tests: R-CAM-011/TC-1
TEST(Contour, TheOutlineOfTheTableTopKeepsFourTabs) {
    const Space room = around({rectangle({0, 0}, {508, 355.6})}, 20);
    const auto contours = at_part(room, R);
    ASSERT_EQ(contours.size(), 1U);
    const auto box = box_of(contours.front());
    EXPECT_NEAR(box.low.x, -R, 1e-6);
    EXPECT_NEAR(box.width(), 508 + 2 * R, 1e-6);
    const auto tabs = with_tabs(contours, 4, 6, -17.05);
    ASSERT_EQ(tabs.front().all.size(), 4U);
    const auto path = follow(contours, tabs, {.radius = R}, {.top = 0, .floor = -19.55, .per_pass = 3.175});
    ASSERT_EQ(path.problem, "");
    EXPECT_GE(milled::nearest_to(room, path, 0), R - 0.01);
    milled::Blank blank({-15, -15}, {523, 371}, 0);
    const auto seen = milled::mill(blank, path, R);
    EXPECT_LE(seen.deepest, 3.175 + 1e-6);
    EXPECT_LE(seen.steepest, 3);
    EXPECT_EQ(seen.rapid, 0);
    EXPECT_LE(seen.plunged, 1e-6);
    EXPECT_NEAR(seen.lowest, -19.55, 1e-9);
    // Straight across the cut the tab is at least 6 mm wide all the way, and it stands 2 mm over the bottom of the blank.
    double distance = 0;
    for (const auto &tab : tabs.front().all) {
        const auto middle = point_at(contours.front(), tab.at), along = unit(point_at(contours.front(), tab.at + 0.1) - middle);
        const Point out{-along.y, along.x};
        for (double off = -R + 0.2; off < R; off += 0.25)
            for (double way = -2.8; way < 2.9; way += 0.25)
                EXPECT_NEAR(blank.height(middle + out * off + along * way), -17.05, 1e-9);
        EXPECT_NEAR(blank.height(middle + along * (3 + 2 * R)), -19.55, 1e-9);
        EXPECT_GT(tab.at, distance);
        distance = tab.at;
    }
    // The tabs are spread evenly and not in a corner.
    for (std::size_t i = 1; i < 4; ++i)
        EXPECT_NEAR(tabs.front().all[i].at - tabs.front().all[i - 1].at, length_of(contours.front()) / 4, length_of(contours.front()) / 12 + 1);
}

// tests: R-CAM-011/TC-3
TEST(Contour, TabsThatWouldTouchAreNotLaid) {
    const auto contours = at_part(around({circle({0, 0}, 20)}, 20), R);
    ASSERT_EQ(contours.size(), 1U);
    EXPECT_TRUE(lay_tabs(contours.front(), 12, 15, R).empty());
    EXPECT_EQ(lay_tabs(contours.front(), 4, 6, R).size(), 4U);
}

// tests: R-CAM-011/TC-4
TEST(Contour, ARoundOpeningHasItsSizeAndTheBitComesDownOverTheWaste) {
    const Space room({circle({0, 0}, 19.05)});
    const auto contours = room.inset(R).value();
    ASSERT_EQ(contours.size(), 1U);
    const auto path = follow(contours, {Tabs{}}, {.radius = R}, {.top = 0, .floor = -19.55, .per_pass = 3.175});
    ASSERT_EQ(path.problem, "");
    double widest = 0;
    milled::walk(path, 0.02, [&](const Move &, Point p, double z) {
        if (z < 0)
            widest = std::max(widest, std::hypot(p.x, p.y));
    });
    EXPECT_NEAR(2 * (widest + R), 38.1, 0.02);
    milled::Blank blank({-22, -22}, {22, 22}, 0);
    const auto seen = milled::mill(blank, path, R);
    EXPECT_LE(seen.steepest, 3);
    EXPECT_LE(seen.plunged, 1e-6);
    EXPECT_LE(seen.deepest, 3.175 + 1e-6);
}

TEST(Contour, AnOpeningTheBitJustFitsInNeedsABitThatCutsAtItsMiddle) {
    const auto contours = Space({circle({0, 0}, 3.4)}).inset(R).value();
    ASSERT_EQ(contours.size(), 1U);
    EXPECT_FALSE(follow(contours, {Tabs{}}, {.radius = R}, {.top = 0, .floor = -5, .per_pass = 3}).problem.empty());
    const auto marked = follow(contours, {Tabs{}}, {.radius = R, .centre_cutting = true}, {.top = 0, .floor = -5, .per_pass = 3});
    EXPECT_EQ(marked.problem, "");
}

TEST(Contour, OnRandomShapesThePartIsWholeCutFreeAndHeldByItsTabs) {
    int held = 0;
    for (unsigned seed = 1; seed <= 60; ++seed) {
        SCOPED_TRACE("shape " + std::to_string(seed));
        Source random(seed + 9000);
        const std::vector<Ring> part{area(seed).front()};
        const double radius = random.from(0.75, 6), pass = random.from(0.5, 2 * radius), thick = random.from(3, 12), width = random.from(2, 10), top = -thick + random.from(0.5, thick - 0.6);
        const Space room = around(part, 2 * radius + 4);
        const auto contours = at_part(room, radius);
        std::vector<Tabs> tabs;
        for (const auto &ring : contours)
            tabs.push_back({.all = lay_tabs(ring, 4, width, radius), .top = top});
        const auto path = follow(contours, tabs, {.radius = radius}, {.top = 0, .floor = -thick - 0.5, .per_pass = pass});
        if (!path.problem.empty())
            continue;
        EXPECT_GE(milled::nearest_to(room, path, 0), radius - 0.01);
        const auto box = box_of(part.front());
        milled::Blank blank(box.low - Point{15, 15}, box.high + Point{15, 15}, 0);
        const auto seen = milled::mill(blank, path, radius);
        EXPECT_LE(seen.deepest, pass + 1e-6);
        EXPECT_LE(seen.steepest, 3);
        EXPECT_EQ(seen.rapid, 0);
        EXPECT_LE(seen.plunged, 1e-6);
        for (std::size_t ring = 0; ring < contours.size(); ++ring) {
            const auto &contour = contours[ring];
            for (const auto &tab : tabs[ring].all) {
                ++held;
                const auto middle = point_at(contour, tab.at), along = unit(point_at(contour, tab.at + 1e-3) - point_at(contour, tab.at - 1e-3));
                const Point out{-along.y, along.x};
                for (double off = -radius + 0.2; off < radius - 0.2; off += 0.25)
                    for (double way = -width / 2 + 0.2; way < width / 2 - 0.2; way += 0.25)
                        EXPECT_GE(blank.height(middle + out * off + along * way), top - 1e-9);
            }
            // Between the tabs it is cut through.
            const double round = length_of(contour);
            for (double place = 0; place < round; place += 0.5) {
                const bool tab = std::ranges::any_of(tabs[ring].all, [&](const Tab &one) {
                    const double off = place - one.from - std::floor((place - one.from) / round) * round;
                    return off < one.to - one.from;
                });
                if (!tab) {
                    EXPECT_NEAR(blank.height(point_at(contour, place)), -thick - 0.5, 1e-9);
                }
            }
        }
        if (::testing::Test::HasFailure())
            break;
    }
    EXPECT_GT(held, 150);
}
