/**
 * @file
 * Where a split puts its pins and bosses on the face it cuts (R-FEAT-021 C2, C3, C5, C7, C8): on material with at least
 * 1.2 mm round each hole, as far apart as the face allows; in a hollow body on a column that runs from the cut to the wall.
 * Places are given in the box of the cut face, each from 0 to 1, so a pin that was moved keeps its place when the plane
 * moves (C8).
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/kernel/splits.h"

#include <optional>
#include <vector>

namespace eval::split_layout {

/** The material round each hole, in mm (C3). */
constexpr double AROUND = 1.2;

/** A point on the plane of the cut: along its x axis and along the normal crossed with it. */
struct Flat {
    double u = 0, v = 0;
};

/** The box round a cut face, on its plane. */
struct Box {
    Flat low, high;
};

/** Where a pin or a boss goes, and what it stands on. */
struct Spot {
    double u = 0, v = 0;
    double radius = 0;   ///< Of the hole with the material round it.
    bool hollow = false; ///< In the hollow of the body: it stands on a column.
    double back = 0;     ///< Of a column: where it ends behind the plane, along the normal (below 0).
    double front = 0;    ///< Of a column: where it ends in front of the plane.
    double outside = 0;  ///< Where the body ends in front of the plane, along the normal: the outer surface there.
};

/** What a split asks for. */
struct Wanted {
    int pins = 0;
    double pin_radius = 0;                         ///< Of the hole with the material round it.
    std::vector<std::optional<Flat>> pin_places;   ///< In the box from 0 to 1, by pin; none where the place is found.
    int bosses = 0;
    double boss_radius = 0;
    std::vector<std::optional<Flat>> boss_places;
    double depth = 0;                              ///< How far each hole goes in front of the plane.
};

/** Where they all go. */
struct Layout {
    std::vector<Spot> pins, bosses;
};

/** A point in space on the plane, by its place on it. */
Flat flat(const kernel::Plane &plane, const kernel::Vec3 &point);

/** The point at a place on the plane, `t` along its normal. */
kernel::Vec3 at(const kernel::Plane &plane, Flat place, double t);

/** The box round the loops. */
Box box_of(const std::vector<kernel::Loop> &loops);

/**
 * The places of the pins and bosses. Each that finds no room is named, from 1: `Not enough material for pin 2 and boss 1.`
 * (bad_input, with Failure::part the first pin or boss, the bosses after the pins).
 */
kernel::Result<Layout> layout(const std::vector<kernel::Loop> &loops, const kernel::Plane &plane, const kernel::Shape &body,
                              const Wanted &wanted);

} // namespace eval::split_layout
