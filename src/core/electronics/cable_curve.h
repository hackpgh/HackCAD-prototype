/**
 * @file
 * The curve that a cable takes between two connectors (R-ELEC-037 C2) and the cable chain that carries it (C5): plain geometry.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** How far a cable leaves a connector straight, in mm (C2). HackCAD's own value: no source for it was found. */
inline constexpr double STRAIGHT_LEAD = 5;

/** The radii that a cable chain is chosen from, in mm (C5). Assumed: common sizes that no source confirms, so a member checks the chain that is bought. */
inline constexpr std::array CHAIN_RADII{18.0, 28.0, 38.0};
/** What one link of a chain is long, and what is added for the two ends, in mm. */
inline constexpr double CHAIN_LINK = 10, CHAIN_ENDS = 20;

/** A connector: where the cable begins and which way it leaves, of length 1. */
struct CableEnd {
    kernel::Vec3 at, out;
};

struct CableCurve {
    std::vector<kernel::Vec3> points; ///< Close enough together to draw it and to look what it passes through.
    double length = 0;
    double radius = 0;      ///< Where it is bent most; no limit (infinity) for a straight cable.
    kernel::Vec3 tightest;  ///< Where that is.
};

/** Through the points in their order. `bend` is the least radius that the cable may have, 0 when nobody knows: with more of it the cable goes on straight for longer. */
CableCurve cable_curve(const CableEnd &from, const std::vector<kernel::Vec3> &points, const CableEnd &to, double bend);

struct Chain {
    double radius = 0, length = 0;
    std::size_t links = 0;
};
/** The smallest radius of a chain that is not below a bend; nothing when there is none. */
std::optional<double> chain_radius(double bend);
/** The chain for a travel whose fixed end is at the middle of it. */
Chain chain_for(double travel, double radius);

/** A length in a sentence: `12`, `8.5`. */
std::string shown(double length);

} // namespace core::electronics
