/**
 * @file
 * Feeds and speeds (R-CAM-007): how fast the spindle turns and the machine moves, and how deep one pass goes, for a bit in a
 * material, within what the machine can do. The numbers come from the chip loads, speeds and depths of the bit, which name their
 * sources; without a chip load there is no feed, and the member is asked for it. Nothing here was tried on a machine.
 */
#pragma once

#include "core/cam/bit.h"
#include "core/cam/machine.h"
#include "core/json.h"
#include "core/units.h"

#include <optional>
#include <string>
#include <string_view>

namespace core::cam {

/** What a machine can do; a limit that nobody said is not known and limits nothing. */
struct Limits {
    std::optional<double> feed_xy = {}, feed_z = {}; ///< The highest, in mm/min.
    std::optional<double> lowest = {}, highest = {}; ///< The speeds of the spindle in rpm.
};

/** A value of a profile that is a number over 0; a machine that says something else limits nothing by it and is not ready. */
std::optional<double> usable(const std::optional<double> &value);

/** The limits of a machine profile. */
Limits limits_of(const Machine &machine);
/** The same from `limits` of a command, which is written as `cam_limits` in the schema. */
Limits limits_in(const json::Value &args);

/** A preset: its ID, the words of the panel, and what the feed is multiplied with (C1). */
struct Preset {
    std::string_view id;
    std::string_view name;
    double feed;
    double depth; ///< What the depth of a pass is multiplied with: never more than the source says.
};
inline constexpr std::array<Preset, 3> PRESETS{{{"gentle", "Gentle", 0.7, 0.7}, {"normal", "Normal", 1.0, 1.0}, {"fast", "Fast", 1.25, 1.0}}};
/** The speed of a bit whose data name none, in rpm: the lowest in the chart for the Shapeoko 3 of Carbide 3D (data/bits/carbide3d-201.json). */
inline constexpr double USUAL_SPEED = 17000;
/** How fast a bit goes down, as a part of its feed (C6). */
inline constexpr double PLUNGE = 0.3;

/** What somebody typed instead of a number that was worked out; from the `settings` of an operation. */
struct Typed {
    std::optional<double> feed = {}, plunge = {}, speed = {}, depth = {};
};
Typed typed_in(const json::Object &settings);

/** The numbers of a cut. Lengths in mm, feeds in mm/min. */
struct Numbers {
    double speed = 0;
    std::optional<double> feed = {}, plunge = {}; ///< Nothing without a chip load (C7).
    std::optional<double> chip_load = {};         ///< What each edge takes off, as the bit has it.
    std::optional<double> plain_feed = {};        ///< What the chip load of the bit gives at this speed, without a preset or a limit.
    int over = 0;                                 ///< How many percent the feed lies above `plain_feed`; 0 when it does not (C15).
    std::optional<double> depth = {};             ///< Of one pass; nothing when nobody published or typed one.
    bool speed_limited = false, feed_limited = false, plunge_limited = false; ///< By the machine (C5).
    bool usual_speed = false; ///< The speed is USUAL_SPEED: the bit has none for this material.
};

/**
 * The numbers of a bit in a material.
 * @param preset the ID of one of PRESETS; Normal when it is none (C2)
 */
Numbers numbers(const Bit &bit, std::string_view material, std::string_view preset, const Typed &typed, const Limits &limits);

/** How far a drill goes down at a time, in its own widths; then it comes up and brings the chips along (R-CAM-013 C3). */
inline constexpr double PECK = 3;

/** The numbers of a drill: it pecks, and goes down at the feed that its cutting edges ask for, as it never cuts sideways. */
Numbers of_drill(Numbers now, const Bit &drill, const Typed &typed, const Limits &limits);

/** The numbers of a tap: it goes in by its pitch, in mm, with every turn, so that the feed follows from the speed alone (R-CAM-013 C5). */
Numbers of_tap(Numbers now, double pitch, const Limits &limits);

/** Why a typed `stepover` or `depthPerPass` cannot be cut, with the range that can (R-CAM-010 C2, C3); nothing when it can. Without a bit its cutting length is not looked at. */
std::optional<std::string> cut_problem(const json::Object &settings, const Bit *bit, Units units);

/** Why typed `feed`, `plungeFeed`, `spindleSpeed` or `depthPerPass` cannot be used on a machine, naming the field (C9); nothing when they can. */
std::optional<std::string> limit_problem(const json::Object &settings, const Limits &limits, Units units);

/** What is said of a pass that is deeper than the bit cuts. */
std::string deep_text(const Bit &bit, Units units);

/** A feed as people read it: `1800 mm/min`, or `70.9 in/min` in a project in inches. */
std::string feed_text(double feed, Units units);

} // namespace core::cam
