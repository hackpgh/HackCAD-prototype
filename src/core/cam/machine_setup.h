/**
 * @file
 * Filling in a machine step by step (M-CAM-1, R-CAM-029): what a new one begins with, what a typed value means, what is still missing and
 * where it is asked for. Nothing here suggests a value: what nobody said stays empty and is named (C2, C3).
 */
#pragma once

#include "core/cam/machine.h"
#include "core/json.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {

/** What an axis can travel in the shops that this is for, and how fast, in mm and mm/min (R-CAM-029 C5). */
inline constexpr double LEAST_TRAVEL = 10, MOST_TRAVEL = 5000, LEAST_FEED = 1, MOST_FEED = 50000;

/** A machine that takes only what every controller takes. What it can do is empty, and so are its commands for a bit change. */
Machine generic_machine();

/** Another machine like this one. Its travel, its scales and its air-cut test are not taken over: they are of the one machine (C4). */
Machine copy_of(const Machine &machine);

/**
 * Puts what somebody typed or chose into a machine. A length without a unit is in the units of the machine, or in mm before these are
 * chosen. An empty text takes a value away. What the air-cut test proves counts as not proven after a change (R-CAM-030 C8).
 * @param field one of the names that `machine_setup` of the schema gives, such as `travel.x`
 * @param date of today, YYYY-MM-DD, for where the value comes from
 * @return why the value is not taken, naming the range; the machine is then as before
 */
std::optional<std::string> set_value(Machine &machine, std::string_view field, const std::string &text, const std::string &date);

/** Something that is still missing or wrong, and where it is asked for. */
struct OpenValue {
    int step = 1;      ///< From 1 to 6.
    std::string field; ///< Empty for something that the wizard cannot change.
    std::string text;  ///< In a sentence.
    bool stops = true; ///< Whether the step cannot be left without it: the commands for a bit change and the test can come later.
};

/** All of them in the order of the steps; the first one is where an incomplete machine opens (C7). */
std::vector<OpenValue> open_values(const Machine &machine);

/** What is different between two machines: what it is, what it was and what it is now (C12). */
std::vector<std::array<std::string, 3>> differences(const Machine &old, const Machine &now);

/** A machine as the wizard shows it: `machine_setup` of the schema. */
json::Value setup_json(const Machine &machine);

} // namespace core::cam
