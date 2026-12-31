/**
 * @file
 * The cable is a line from corner to corner, each corner taken as a round as wide as the lines beside it leave room for.
 *
 * The chain (C5): half the travel, the half circle and an allowance for the ends, as Dynatect gives it: "Carrier Length = (Total Machine
 * Travel/2) + Curve Length + Offset" (https://dynatect.com/resources/how-to-size-your-carrier/) and "Curve Length (CL) = (pi x Radius 'R')
 * + (Pitch x 2)" (https://dynatect.com/resources/cable-carrier-terminology/), both checked 2026-12-31. Two pitches of 10 mm are the 20 mm.
 */
#include "core/electronics/cable_curve.h"

#include "core/assembly/scene.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {
namespace {

using assembly::add;
using assembly::dot;
using assembly::unit;
using kernel::Vec3;

/** Points closer than this are one, in mm; a corner that turns by less is none; one that turns back this far cannot be round. */
constexpr double SAME = 0.01, STRAIGHT = 1e-4, BACK = std::numbers::pi - 0.02;
/** How far a round turns from one point to the next. */
constexpr double STEP = std::numbers::pi / 24;

double length_of(const Vec3 &a) { return std::sqrt(dot(a, a)); }

/** A corner between two lines. */
struct Corner {
    double angle = 0; ///< By how much the cable turns here.
    double takes = 0; ///< Of each line beside it, for a radius of 1.
    double radius = std::numeric_limits<double>::infinity();
};

void add_round(CableCurve &curve, const Vec3 &at, const Vec3 &in, const Vec3 &out, const Corner &corner) {
    const double cut = corner.radius * corner.takes;
    const auto start = add(at, in, -cut);
    const auto side = unit(add(out, in, -dot(out, in))); // towards the middle of the round
    const auto steps = std::max(1.0, std::ceil(corner.angle / STEP));
    for (double step = 0; step <= steps; ++step) {
        const double turned = corner.angle * step / steps;
        curve.points.push_back(add(add(start, in, corner.radius * std::sin(turned)), side, corner.radius * (1 - std::cos(turned))));
    }
}

} // namespace

CableCurve cable_curve(const CableEnd &from, const std::vector<Vec3> &points, const CableEnd &to, double bend) {
    const double lead = STRAIGHT_LEAD + std::max(bend, STRAIGHT_LEAD);
    std::vector<Vec3> line{from.at, add(from.at, from.out, lead)};
    const auto go = [&](const Vec3 &at) {
        if (length_of(add(at, line.back(), -1)) > SAME)
            line.push_back(at);
    };
    std::ranges::for_each(points, go);
    go(add(to.at, to.out, lead));
    line.push_back(to.at);

    const auto count = line.size();
    std::vector<Vec3> ways;
    std::vector<double> lengths;
    for (std::size_t i = 0; i + 1 < count; ++i) {
        const auto way = add(line[i + 1], line[i], -1);
        lengths.push_back(length_of(way));
        ways.push_back(unit(way));
    }
    std::vector<Corner> corners(count);
    CableCurve curve{.points = {}, .length = 0, .radius = std::numeric_limits<double>::infinity(), .tightest = from.at};
    for (std::size_t i = 1; i + 1 < count; ++i) {
        auto &corner = corners[i];
        corner.angle = std::acos(std::clamp(dot(ways[i - 1], ways[i]), -1.0, 1.0));
        if (corner.angle > BACK)
            corner.radius = 0;
        else if (corner.angle > STRAIGHT)
            corner.takes = std::tan(corner.angle / 2);
    }
    for (std::size_t i = 0; i < ways.size(); ++i) {
        const bool last = i == 0 || i + 1 == ways.size();
        const double needed = corners[i].takes + corners[i + 1].takes;
        if (needed <= 0)
            continue;
        const double widest = (lengths[i] - (last ? STRAIGHT_LEAD : 0)) / needed;
        for (auto *corner : {&corners[i], &corners[i + 1]})
            if (corner->takes > 0)
                corner->radius = std::min(corner->radius, widest);
    }
    curve.points.push_back(from.at);
    for (std::size_t i = 1; i + 1 < count; ++i) {
        const auto &corner = corners[i];
        if (corner.radius < curve.radius) {
            curve.radius = corner.radius;
            curve.tightest = line[i];
        }
        if (corner.takes > 0)
            add_round(curve, line[i], ways[i - 1], ways[i], corner);
        else
            curve.points.push_back(line[i]);
    }
    curve.points.push_back(to.at);
    for (std::size_t i = 0; i < ways.size(); ++i)
        curve.length += lengths[i];
    for (const auto &corner : corners)
        if (corner.takes > 0)
            curve.length += corner.radius * (corner.angle - 2 * corner.takes);
    return curve;
}

std::optional<double> chain_radius(double bend) {
    const auto found = std::ranges::find_if(CHAIN_RADII, [&](double radius) { return radius >= bend; });
    return found == CHAIN_RADII.end() ? std::nullopt : std::optional(*found);
}

Chain chain_for(double travel, double radius) {
    const double needed = travel / 2 + std::numbers::pi * radius + CHAIN_ENDS;
    const auto links = static_cast<std::size_t>(std::ceil(needed / CHAIN_LINK - 1e-9));
    return {.radius = radius, .length = double(links) * CHAIN_LINK, .links = links};
}

std::string shown(double length) { return stock::decimals(std::round(length * 10) / 10); }

} // namespace core::electronics
