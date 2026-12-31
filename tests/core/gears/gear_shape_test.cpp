// The teeth of a gear against the formulas of the involute and against a rack that cuts them, for random gears (R-MOT-004 TC-1).
#include "core/features/gear.h"
#include "core/kernel/kernel.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>
#include <string>
#include <variant>
#include <vector>

namespace {

using features::gear::Teeth;
using kernel::Point2;
using std::numbers::pi;

/** The same gears on every platform: the engine is the same everywhere, the distributions of the library are not. */
class RandomGears {
  public:
    Teeth next() {
        Teeth teeth{.count = 12 + static_cast<int>(random_() % 49)};
        teeth.module = 0.5 + 0.05 * static_cast<double>(random_() % 40);
        teeth.angle = 14.5 + 0.5 * static_cast<double>(random_() % 22);
        teeth.backlash = teeth.module * 0.01 * static_cast<double>(random_() % 31);
        return teeth;
    }

  private:
    std::mt19937 random_{109};
};

std::string said(const Teeth &teeth) {
    return std::to_string(teeth.count) + " teeth, module " + std::to_string(teeth.module) + ", " + std::to_string(teeth.angle) + "°, backlash " +
           std::to_string(teeth.backlash);
}

/** Half the angle of a tooth by the textbook, with nothing of the program: s / d + inv(20°) - inv(angle at the radius). */
double half_by_the_book(const Teeth &teeth, double radius) {
    const double a = teeth.angle * pi / 180, pitch = teeth.module * teeth.count / 2, base = pitch * std::cos(a);
    const double thick = pi * teeth.module / 2 - teeth.backlash / 2, at = std::acos(std::min(1.0, base / radius));
    return thick / (2 * pitch) + (std::tan(a) - a) - (std::tan(at) - at);
}

TEST(GearShape, TheFlanksAreTheTrueCurve) {
    RandomGears random;
    for (int i = 0; i < 60; ++i) {
        const auto teeth = i == 0 ? Teeth{20, 1, 20, 0.1} : i == 1 ? Teeth{60, 1, 20, 0.1} : random.next();
        SCOPED_TRACE(said(teeth));
        const double form = features::gear::form_radius(teeth), tip = features::gear::tip_radius(teeth);
        EXPECT_NEAR(tip, teeth.module * (teeth.count + 2) / 2, 1e-12);
        std::size_t looked = 0;
        for (const auto &curve : features::gear::outline(teeth)) {
            const auto *bezier = std::get_if<kernel::Bezier>(&curve);
            if (!bezier)
                continue;
            for (int k = 0; k <= 10; ++k) {
                const auto point = kernel::point_on(*bezier, k / 10.0);
                const double radius = std::hypot(point.x, point.y);
                if (radius < form + 0.01)
                    continue;
                const double pitch = 2 * pi / teeth.count, angle = std::remainder(std::atan2(point.y, point.x), pitch);
                EXPECT_NEAR(std::abs(angle) * radius, half_by_the_book(teeth, radius) * radius, 0.01);
                ++looked;
            }
        }
        EXPECT_GE(looked, 10U * static_cast<std::size_t>(teeth.count));
    }
}

/** How far a point is inside the rack that cuts the gear, turned to `angle`; below 0 outside. The rack has sharp corners here. */
double inside_the_rack(const Teeth &teeth, const Point2 &point, double angle) {
    const double pitch = teeth.module * teeth.count / 2, a = teeth.angle * pi / 180, whole = pi * teeth.module;
    const double c = std::cos(angle), s = std::sin(angle);
    const double x = c * point.x - s * point.y, y = s * point.x + c * point.y;
    const double above = x - pitch;                                       // the rack comes from +x, its teeth point to the middle
    const double along = std::remainder(y - pitch * angle - whole / 2, whole); // from the middle of a tooth of the rack
    const double half = whole / 4 + teeth.backlash / 4 + above * std::tan(a);
    return std::min((half - std::abs(along)) * std::cos(a), above + 1.25 * teeth.module);
}

TEST(GearShape, NoToothIsWhereTheRackThatCutsItWas) {
    RandomGears random;
    int undercut = 0;
    for (int i = 0; i < 40; ++i) {
        const auto teeth = i < 6 ? Teeth{12 + i, 1, 20, 0.2} : random.next();
        SCOPED_TRACE(said(teeth));
        undercut += features::gear::is_undercut(teeth) ? 1 : 0;
        const double corner = 0.38 * teeth.module; // the round corner of the real rack leaves a little more than a sharp one
        double deepest = 0, flank = 0;
        for (const auto &point : features::gear::tooth_points(teeth, 0.001))
            for (int k = -300; k <= 300; ++k) {
                const double deep = inside_the_rack(teeth, point, k * 0.004);
                deepest = std::max(deepest, deep);
                if (std::hypot(point.x, point.y) >= features::gear::form_radius(teeth))
                    flank = std::max(flank, deep);
            }
        EXPECT_LT(flank, 0.01);
        EXPECT_LT(deepest, corner * 0.3);
    }
    EXPECT_GT(undercut, 6);
}

TEST(GearShape, FewTeethAreUndercut) {
    // At 20° a sharp rack undercuts below 17.1 teeth (the KHK pages: 17); the round corner of the rack starts a little earlier or later, never by more than one.
    for (int count = 12; count <= 16; ++count)
        EXPECT_TRUE(features::gear::is_undercut({count, 1, 20, 0})) << count;
    for (int count = 18; count <= 40; ++count)
        EXPECT_FALSE(features::gear::is_undercut({count, 1, 20, 0})) << count;
}

TEST(GearShape, TheOutlineIsClosedAndItsPointsLieOnIt) {
    RandomGears random;
    for (int i = 0; i < 30; ++i) {
        const auto teeth = random.next();
        SCOPED_TRACE(said(teeth));
        const auto outline = features::gear::outline(teeth);
        const auto end_of = [](const kernel::Curve &curve, bool last) {
            if (const auto *bezier = std::get_if<kernel::Bezier>(&curve))
                return last ? bezier->poles.back() : bezier->poles.front();
            const auto &arc = std::get<kernel::Arc>(curve);
            return last ? arc.to : arc.from;
        };
        for (std::size_t k = 0; k < outline.size(); ++k) {
            const auto from = end_of(outline[k], true), to = end_of(outline[(k + 1) % outline.size()], false);
            EXPECT_EQ(from.x, to.x);
            EXPECT_EQ(from.y, to.y);
        }
        // Few curves: a gear must stay light to turn.
        EXPECT_LE(outline.size(), 16U * static_cast<std::size_t>(teeth.count));
        const auto shape = kernel::extrude({.outer = outline, .holes = {}, .plane = {}}, {0, 0, 1}, 5);
        ASSERT_TRUE(shape) << shape.failure().reason;
        const auto measured = kernel::measure(*shape);
        ASSERT_TRUE(measured);
        double area = 0;
        const auto points = features::gear::tooth_points(teeth, 0.0005);
        for (std::size_t k = 1; k < points.size(); ++k)
            area += (points[k - 1].x * points[k].y - points[k].x * points[k - 1].y) / 2;
        EXPECT_NEAR(measured->volume / 5, area * teeth.count, 0.002 * 2 * pi * features::gear::tip_radius(teeth));
        const auto box = kernel::bounding_box(*shape);
        ASSERT_TRUE(box);
        EXPECT_NEAR(box->high.x, features::gear::tip_radius(teeth), 1e-3);
    }
}

TEST(GearShape, WhatCannotBeAGearIsRefusedWithTheRange) {
    EXPECT_EQ(features::gear::problem_of({20, 1, 20, 0.1}), "");
    EXPECT_NE(features::gear::problem_of({11, 1, 20, 0.1}).find("from 12 to 200 teeth"), std::string::npos);
    EXPECT_NE(features::gear::problem_of({20, 1, 40, 0.1}).find("from 14.5 to 25°"), std::string::npos);
    EXPECT_NE(features::gear::problem_of({20, 0.1, 20, 0.1}).find("from 0.3 to 10 mm"), std::string::npos);
    EXPECT_NE(features::gear::problem_of({20, 1, 20, 0.6}).find("from 0 to 0.5 mm"), std::string::npos);
}

TEST(GearShape, AFlatIsMeasuredFromTheOppositeSide) {
    const auto shape = kernel::extrude({.outer = features::gear::bore(5, 4.5), .holes = {}, .plane = {}}, {0, 0, 1}, 1);
    ASSERT_TRUE(shape);
    const auto box = kernel::bounding_box(*shape);
    ASSERT_TRUE(box);
    EXPECT_NEAR(box->high.x, 2, 1e-3);
    EXPECT_NEAR(box->low.x, -2.5, 1e-3);
    EXPECT_EQ(features::gear::bore(5, 0).size(), 1U);
}

TEST(GearShape, TeethInContactByTheBook) {
    // The contact ratio of 20 and 60 teeth at 20°: 1.67 by the formula of the standards with the numbers put in by hand.
    const double ratio = features::gear::contact_ratio({20, 1, 20, 0}, {60, 1, 20, 0}, 40);
    const auto along = [](double tip, double base) { return std::sqrt(tip * tip - base * base); };
    const double c = std::cos(pi / 9), s = std::sin(pi / 9);
    EXPECT_NEAR(ratio, (along(11, 10 * c) + along(31, 30 * c) - 40 * s) / (pi * c), 1e-9);
    EXPECT_NEAR(ratio, 1.67, 0.01);
    EXPECT_EQ(features::gear::contact_ratio({20, 1, 20, 0}, {60, 1, 20, 0}, 43), 0);
}

} // namespace
