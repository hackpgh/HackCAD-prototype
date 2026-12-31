/**
 * @file
 * The teeth of a spur gear (R-MOT-004): their true outline, as the standard basic rack cuts it, and what follows from it.
 *
 * The rack has the proportions of JIS B 1701-2, which are those of ISO 53: it reaches 1.00 module above its pitch line and 1.25 below,
 * its corner is as round as leaves the working part of a tooth straight, 0.38 module at 20°
 * (https://khkgears.net/new/gear_knowledge/gear_technical_reference/involute_gear_profile.html, checked 2026-12-30). A gear with few teeth is undercut
 * by that corner, and has here the foot that the corner leaves: the outline follows the path of the corner, not a circle.
 * It knows no model and no kernel shape. Lengths are in mm, angles of a gear in degrees, those of a point in radians.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <string>
#include <vector>

namespace features::gear {

/** Fewer teeth do not print well (SRC-27); more make a gear that is slow to show. */
inline constexpr int LEAST_TEETH = 12, MOST_TEETH = 200;
inline constexpr double LEAST_ANGLE = 14.5, MOST_ANGLE = 25;
inline constexpr double LEAST_MODULE = 0.3, MOST_MODULE = 10;

/** The teeth of one gear of a pair. */
struct Teeth {
    int count = 20;
    double module = 1;
    double angle = 20;   ///< The pressure angle.
    double backlash = 0; ///< Of the pair, along the pitch circle: this gear gives half of it.
};

double pitch_radius(const Teeth &teeth);
double tip_radius(const Teeth &teeth);
double root_radius(const Teeth &teeth);
double base_radius(const Teeth &teeth);
/** Where the true curve of a tooth begins, above the foot. */
double form_radius(const Teeth &teeth);
/** How wide a tooth is at its tip. */
double tip_width(const Teeth &teeth);
/** Whether the foot of a tooth takes away a piece of its true curve. */
bool is_undercut(const Teeth &teeth);

/** Half the angle that a tooth takes up at a radius from form_radius() to tip_radius(), by the formula of the involute. */
double half_angle(const Teeth &teeth, double radius);

/** Why there is no such gear, with the range that is allowed; empty when there is. */
std::string problem_of(const Teeth &teeth);

/** The outline about the origin, counter-clockwise, the middle of the first tooth on the x axis. Its curves are within 0.004 mm of the true ones, within 0.01 mm at the foot. */
kernel::Outline outline(const Teeth &teeth);

/** One tooth as points, from the middle of the gap before it to the middle of the gap after it, no farther than `room` from the outline. */
std::vector<kernel::Point2> tooth_points(const Teeth &teeth, double room);

/** How many pairs of teeth carry on average when two gears stand so far apart; below 1 the drive stops between two teeth. */
double contact_ratio(const Teeth &one, const Teeth &other, double distance);

/** A hole for a shaft about the origin: round, or with a flat that is `flat` from the opposite side, towards +x; 0 for none. */
kernel::Outline bore(double diameter, double flat);

} // namespace features::gear
