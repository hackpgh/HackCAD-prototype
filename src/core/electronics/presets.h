/**
 * @file
 * The presets of the pin map (R-ELEC-032 C3 to C5, SCR-ELEC-07.E2): files of data/presets that name the parts that belong together,
 * and for every controller that they fit the pins to use, and the one command that connects them.
 */
#pragma once

#include "core/commands.h"
#include "core/electronics/netlist.h"
#include "core/electronics/pins.h"
#include "core/model.h"
#include "core/refusal.h"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** What a preset needs one or more of, such as a stepper driver. */
struct PresetKind {
    std::vector<std::string> library; ///< The IDs of the library parts that can be it, the usual one first.
    std::string one, many;            ///< Its name in a sentence: `stepper driver`, `stepper drivers`.
};

/** One part of a preset. */
struct PresetPart {
    std::string key, kind;
    std::string value; ///< What the part is for, such as `Up`, written on it when it has no value.
};

/** A pin that goes to the controller, as `<key>.<number>`. */
struct PresetSignal {
    std::string pin;
    std::string name; ///< In a program; empty for the one that is worked out.

    /** What `controllers` calls it. */
    const std::string &id() const { return name.empty() ? pin : name; }
};

/** Pins that are connected with each other and not with the controller. */
struct PresetNet {
    std::string name, role; ///< Empty for a plain connection.
    std::vector<std::string> pins;
};

struct Preset {
    std::string id, name, about;
    std::map<std::string, PresetKind, std::less<>> kinds;
    std::vector<PresetPart> parts;
    std::vector<PresetSignal> signals;
    std::vector<std::string> power, ground; ///< Pins that go to the supply of the signals and to the ground of the controller.
    std::vector<PresetNet> nets;
    std::map<std::string, std::map<std::string, std::string, std::less<>>, std::less<>> controllers; ///< By library part: the pin of each signal.
};

/** The presets that come with HackCAD, by their files' names. */
const std::vector<Preset> &presets();
/** The one with an ID; null when there is none. */
const Preset *preset_named(const std::string &id);

/** A kind of part that the project has too few of. */
struct Missing {
    std::string kind; ///< Of Preset::kinds.
    std::size_t needed = 0, there = 0;
};
/** What a project lacks for a preset on a controller. */
std::vector<Missing> missing_parts(const PinBook &book, const Preset &preset, const Part &controller);

/** They in words: `This preset needs 2 stepper drivers. The project has 1.`; empty when nothing is missing. */
std::string missing_words(const Preset &preset, const std::vector<Missing> &missing);

/** The controllers that a preset has pins for, in words. */
std::string controllers_of(const Preset &preset);

/** Connects the parts of a project as a preset says. The model of `result` has its parts already (adopt_parts()) and is spent when it is refused. */
std::optional<Refusal> apply_preset(Applied &result, const Preset &preset, const std::string &controller);

} // namespace core::electronics
