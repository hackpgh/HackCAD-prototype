/**
 * @file
 * How many teeth the gears of a pair get (R-MOT-003): from the ratio that is asked for, at a tooth size, with the shafts free or at a
 * fixed distance; what can be offered when nothing fits; and what a printer can make of it. It knows no model.
 */
#pragma once

#include "core/features/gear.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace features::gear {

/** A tooth size by the name that a member picks. */
struct Preset {
    const char *name;
    double module;
};
inline constexpr std::array<Preset, 3> PRESETS{{{"fine", 0.8}, {"medium", 1.0}, {"coarse", 1.5}}};
/** The preset of a module; null for another size. */
const Preset *preset_of(double module);

/** Free shafts start here, where no foot is undercut (R-MOT-003 C3). */
inline constexpr int FIRST_TEETH = 20;
inline constexpr double LEAST_RATIO = 1, MOST_RATIO = 10;
/** Ratios are read with two digits: nearer than this they read the same. */
inline constexpr double SAME_RATIO = 0.005;
/** Shafts may be this far, in mm, from where the teeth want them. */
inline constexpr double SAME_DISTANCE = 0.005;

/** The two gears of a pair, which have one tooth size, one pressure angle and one backlash. */
struct Pair {
    int pinion = 20, gear = 60;
    double module = 1, angle = 20, backlash = 0;

    Teeth small_one() const { return {pinion, module, angle, backlash}; }
    Teeth large_one() const { return {gear, module, angle, backlash}; }
    double ratio() const { return static_cast<double>(gear) / pinion; }
    double distance() const { return module * (pinion + gear) / 2; }
    bool operator==(const Pair &) const = default;
};

/** What a member asks for. */
struct Wish {
    std::optional<double> ratio;           ///< Turns of the pinion for one of the large gear.
    std::optional<std::array<int, 2>> teeth; ///< Of the pinion and the large gear, instead of the ratio.
    double module = 1, angle = 20, backlash = 0;
    std::optional<double> distance; ///< Of shafts that are there already.
};

struct Choice {
    std::optional<Pair> pair;
    double asked = 0;         ///< The ratio that was asked for.
    std::string problem;      ///< Why there is no pair.
    std::vector<Pair> offers; ///< What would fit instead, the nearest first.
};
Choice choose(const Wish &wish);

/** How wide a line a nozzle lays: 0.45 mm for 0.4 mm (help.prusa3d.com/article/modeling-with-3d-printing-in-mind_164135, checked 2026-12-30). */
double line_width(double nozzle);
/** The fewest teeth whose tips are at least one such line wide, so that the printer does not leave them out; never below LEAST_TEETH. */
int least_teeth(double module, double angle, double backlash, double nozzle);
/** What a member should know of a pair before printing it, in sentences. */
std::vector<std::string> remarks(const Pair &pair, double nozzle);

/** `3 : 1` or `2.48 : 1`. */
std::string ratio_text(double ratio, int digits = 2);

/** How far the pinion is turned, in degrees, so that its teeth lie in the gaps of a large gear that is not, when it stands in this direction from it, in degrees. */
double pinion_turn(int pinion, int gear, double direction);

} // namespace features::gear
