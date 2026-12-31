/**
 * @file
 * The names of the pins of a controller in a program (R-ELEC-033 C5 to C7): made from the part on the pin and its signal, such as
 * `MOTOR_IN1`, or given by a member, and written as the header that an Arduino program includes.
 */
#pragma once

#include "core/electronics/netlist.h"
#include "core/electronics/pins.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::electronics {

/** The name of a pin of a controller that something is connected to. */
struct PinName {
    std::string pin;    ///< As `<designator>.<number>`.
    std::string code;   ///< What a program calls the pin, such as `8` or `A0`.
    std::string name;   ///< Such as `LED_PIN`.
    bool typed = false; ///< Whether a member gave it.
    bool clash = false; ///< Whether another pin of the controller has it too.
};

/**
 * Any text as a name that a C++ program can use: `2nd led` is `PIN_2ND_LED`. It has capitals, digits and `_`, begins with a letter, and is
 * none that the boards of Arduino have a meaning for, such as `INPUT` or `A0`. Empty for a text without a letter or digit.
 */
std::string code_name(std::string_view text);

/** The names of the pins of a controller that are in use, in the order of its pins. */
std::vector<PinName> pin_names(const PinBook &book, const Part &controller);

/** Why there can be no header: two pins with one name, or no pin in use. */
std::optional<std::string> header_problem(const PinBook &book, const Part &controller, const std::vector<PinName> &names);

/** The header of a controller, `project` being the name of the project: a line `#define NAME number` for each pin in use, by name. */
std::variant<std::string, Refusal> pin_header(const PinBook &book, const Part &controller, const std::string &project);

/** The name of its file: `night_light_pins.h`. */
std::string header_file(const std::string &project);

} // namespace core::electronics
