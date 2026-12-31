// A blank while bits cut it from above and from below (R-CAM-040 C6): held against a blank of small squares.
#include "core/cam/blank_left.h"
#include "milled.h"
#include "one_cut.h"
#include "random_shapes.h"

#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace core::cam;
using core::cutting::Point;

namespace {

const Box WHOLE{{0, 0, 0}, {60, 40, 15}};

using Moves = std::vector<Move>;
std::vector<std::shared_ptr<const Path>> path(Moves moves) { return {std::make_shared<const Path>(Path{.moves = std::move(moves)})}; }
Move to(double x, double y, double z, Motion motion = Motion::cut) { return {.motion = motion, .to = {x, y}, .z = z}; }

/** Ways side by side over a rectangle, in the model seen from above. */
Moves rows(Point low, Point high, double z, double apart) {
    Moves result{to(low.x, low.y, 20, Motion::rapid)};
    result.push_back(to(low.x, low.y, z, Motion::plunge));
    bool back = false;
    for (double y = low.y;; y += apart, back = !back) {
        y = std::min(y, high.y);
        result.push_back(to(back ? high.x : low.x, y, z));
        result.push_back(to(back ? low.x : high.x, y, z));
        if (y >= high.y)
            return result;
    }
}

const Frame ABOVE = {};
const Frame BELOW_IT = frame_of(WHOLE, {}, "x");

} // namespace

// trace: R-CAM-040/TC-14
TEST(blank_left, two_cuts_side_by_side_take_the_top_off_and_one_does_not) {
    CutBlank blank(WHOLE);
    const auto left = blank.cut(path(rows({0, 0}, {30, 40}, 12, 4)), cam_work::flat(6), ABOVE);
    EXPECT_EQ(blank.outermost(Face::top).height, 15);
    blank.cut(path(rows({30, 0}, {60, 40}, 11, 4)), cam_work::flat(6), ABOVE);
    EXPECT_NEAR(blank.outermost(Face::top).height, 12, 1e-9);
    EXPECT_EQ(blank.outermost(Face::underside).height, 0);
    std::vector<bool> only(2, false);
    only[left] = true;
    EXPECT_EQ(blank.outermost(Face::top, only).height, 15);
}

// trace: R-CAM-040/TC-16
TEST(blank_left, a_sliver_between_two_cuts_is_seen) {
    CutBlank blank(WHOLE);
    blank.cut(path(rows({0, 0}, {27, 40}, 12, 4)), cam_work::flat(6), ABOVE);
    blank.cut(path(rows({33.2, 0}, {60, 40}, 12, 4)), cam_work::flat(6), ABOVE);
    const auto level = blank.level(Face::top, blank.plan(), 10);
    EXPECT_NEAR(level.outer, 15, 1e-9);
    EXPECT_NEAR(level.inner, 12, 1e-9) << "0.2 mm of wood carries nothing";
}

TEST(blank_left, a_corner_that_a_round_bit_does_not_reach_stays) {
    CutBlank blank(WHOLE);
    blank.cut(path(rows({3, 3}, {57, 37}, 12, 4)), cam_work::flat(6), ABOVE);
    EXPECT_NEAR(blank.outermost(Face::top).height, 15, 1e-9);
    EXPECT_NEAR(blank.level(Face::top, blank.plan(), 10).inner, 12, 1e-9);
}

TEST(blank_left, a_way_down_is_only_as_deep_as_it_begins) {
    CutBlank blank(WHOLE);
    blank.cut(path({to(10, 20, 15), to(50, 20, 5, Motion::ramp)}), cam_work::flat(6), ABOVE);
    const auto spot = blank.at(Face::top, {30, 20});
    EXPECT_NEAR(spot.level.outer, 15, 1e-9);
    EXPECT_NEAR(spot.level.inner, 5, 1e-9);
    blank.cut(path({to(30, 20, 20, Motion::rapid), to(30, 20, 7, Motion::plunge)}), cam_work::flat(6), ABOVE);
    EXPECT_NEAR(blank.at(Face::top, {30, 20}).level.outer, 7, 1e-9);
}

// trace: R-CAM-040/TC-18
TEST(blank_left, cuts_from_both_sides_that_meet_leave_nothing) {
    CutBlank blank(WHOLE);
    blank.cut(path({to(10, 10, 20, Motion::rapid), to(10, 10, 6, Motion::plunge)}), cam_work::flat(6), ABOVE);
    EXPECT_FALSE(blank.at(Face::top, {10, 10}).may_be_gone);
    const auto under = BELOW_IT.in_machine({10, 10, 7});
    blank.cut(path({to(under.x, under.y, 5, Motion::rapid), to(under.x, under.y, under.z, Motion::plunge)}), cam_work::flat(6), BELOW_IT);
    EXPECT_TRUE(blank.at(Face::top, {10, 10}).gone);
    EXPECT_TRUE(blank.at(Face::underside, {10, 10}).gone);
    EXPECT_FALSE(blank.at(Face::top, {20, 10}).may_be_gone);
}

// Random cuts with arcs, from both sides: never less than what a sweep in small squares leaves, and what is certain is there.
TEST(blank_left, holds_for_random_cuts) {
    int settled = 0;
    for (unsigned seed = 1; seed <= 60; ++seed) {
        SCOPED_TRACE(seed);
        random_shapes::Source random(seed);
        CutBlank blank(WHOLE);
        constexpr double CELL = 0.25;
        const int wide = 240, high = 160;
        std::vector<double> up(static_cast<std::size_t>(wide * high), 15), down(up.size(), 0);
        for (int i = 0; i < 6; ++i) {
            const bool under = random.below(3) == 0;
            const Frame &frame = under ? BELOW_IT : ABOVE;
            const auto bit = cam_work::flat(random.from(6, 20));
            const double z = under ? random.from(1, 6) : random.from(7, 14);
            const Point low{random.from(-3, 40), random.from(-3, 25)};
            auto moves = rows(low, low + Point{random.from(5, 50), random.from(5, 30)}, z, bit.width() * 0.4);
            const Point centre = moves.back().to + Point{0, 5};
            moves.push_back({.motion = Motion::cut, .to = centre + Point{5, 0}, .z = z, .sweep = core::cutting::TURN / 4, .centre = centre});
            for (auto &move : moves) {
                const auto a = frame.in_machine({move.to.x, move.to.y, move.z}), b = frame.in_machine({move.centre.x, move.centre.y, 0});
                move.to = {a.x, a.y};
                move.centre = {b.x, b.y};
                move.z = move.motion == Motion::rapid ? 30 : a.z;
                move.sweep = under ? -move.sweep : move.sweep;
            }
            const auto one = path(moves);
            blank.cut(one, bit, frame);
            milled::walk(*one[0], 0.1, [&](const Move &move, Point p, double height) {
                if (move.motion == Motion::rapid)
                    return;
                const auto at = frame.in_model({p.x, p.y, height});
                const double r = bit.width() / 2;
                for (int y = std::max(0, static_cast<int>((at.y - r) / CELL)); y < std::min(high, static_cast<int>((at.y + r) / CELL) + 1); ++y)
                    for (int x = std::max(0, static_cast<int>((at.x - r) / CELL)); x < std::min(wide, static_cast<int>((at.x + r) / CELL) + 1); ++x)
                        if (std::hypot((x + 0.5) * CELL - at.x, (y + 0.5) * CELL - at.y) < r) {
                            const auto cell = static_cast<std::size_t>(y * wide + x);
                            if (under)
                                down[cell] = std::max(down[cell], at.z);
                            else
                                up[cell] = std::min(up[cell], at.z);
                        }
            });
        }
        double top = 0, bottom = 15;
        for (std::size_t i = 0; i < up.size(); ++i)
            if (up[i] > down[i] + 1e-9) {
                top = std::max(top, up[i]);
                bottom = std::min(bottom, down[i]);
            }
        EXPECT_GE(blank.outermost(Face::top).height, top - 1e-6);
        EXPECT_LE(blank.outermost(Face::underside).height, bottom + 1e-6);
        EXPECT_NEAR(blank.level(Face::top, blank.plan(), 0).outer, blank.outermost(Face::top).height, 1e-9);
        settled += std::abs(blank.outermost(Face::top).height - top) < 1e-6;
        for (int i = 0; i < 40; ++i) {
            const int x = random.below(wide - 2) + 1, y = random.below(high - 2) + 1;
            const auto cell = static_cast<std::size_t>(y * wide + x);
            const auto spot = blank.at(Face::top, {(x + 0.5) * CELL, (y + 0.5) * CELL});
            if (up[cell] <= down[cell] + 1e-9) {
                EXPECT_TRUE(spot.may_be_gone);
                continue;
            }
            EXPECT_FALSE(spot.gone);
            EXPECT_GE(spot.level.outer, up[cell] - 1e-6);
            EXPECT_LE(spot.level.inner, up[cell] + 1e-6);
        }
    }
    EXPECT_GE(settled, 50) << "a safe answer is no use when it is always the thickest";
}

// trace: R-CAM-040/TC-19
TEST(blank_left, a_large_blank_takes_no_long_time) {
    CutBlank blank({{0, 0, 0}, {1200, 600, 18}});
    const auto start = std::chrono::steady_clock::now();
    blank.cut(path(rows({0, 0}, {600, 600}, 15, 2.4)), cam_work::flat(6), ABOVE);
    blank.cut(path(rows({600, 0}, {1200, 600}, 15, 2.4)), cam_work::flat(6), ABOVE);
    const double top = blank.outermost(Face::top).height;
    const std::chrono::duration<double> took = std::chrono::steady_clock::now() - start;
    RecordProperty("seconds", std::to_string(took.count()));
    RecordProperty("top", std::to_string(top));
    EXPECT_LT(took.count(), 5);
    EXPECT_TRUE(std::abs(top - 15) < 1e-6 || std::abs(top - 18) < 1e-6);
}
