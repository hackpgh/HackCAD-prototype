/**
 * @file
 * Formulas of parameters and of the values of features (A-PRM-1): what they say, and what they come to. Only arithmetic:
 * numbers with or without a unit, names, + - * /, a leading minus and parentheses (A-PRM-1 K4).
 */
#pragma once

#include "core/units.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::params {

/** What a value is (R-PRM-001 C4). */
enum class Kind { length, angle, number, yes_no };

/** The name in files and messages: `length`, `angle`, `number` or `yes_no`. */
std::string_view name_of(Kind kind);

/** The kind with such a name. */
std::optional<Kind> kind_named(std::string_view name);

/** How a message names a kind: "a length", "an angle", "a plain number" or "yes or no". */
std::string_view spoken(Kind kind);

/** A value of a kind. */
struct Quantity {
    Kind kind = Kind::number;
    double value = 0; ///< Millimetres, degrees, the number, or 1 for yes and 0 for no.
    /** For a number: millimetres in one unit of the formula that typed it, 1 or 25.4; a length or an angle takes it so. */
    double unit = 1;
};

/** Why a formula has no value. */
struct Problem {
    std::string reason;       ///< A sentence for people, such as "This divides by zero".
    std::size_t position = 0; ///< Of the first character at fault, from 1, in characters; 0 when it is the whole formula.
};

/** A value, or why there is none. */
using Result = std::variant<Quantity, Problem>;

/** What a name stands for; nothing when there is no such parameter. */
using Lookup = std::function<std::optional<Result>(std::string_view name)>;

/** Millimetres in one unit in which a project's plain numbers are typed: 1 or 25.4. */
double unit_of(Units units);

/**
 * Works out a formula, such as `= travel + 100` or `1 3/8"`. A plain number counts in the unit of `typed`.
 * A name whose value has a problem passes it on, at the place of the name. More than 100 brackets inside each other, or
 * signs in a row, are a problem too: a formula of any length is safe on a small stack.
 */
Result evaluate(std::string_view formula, Units typed, const Lookup &lookup);

/** A value as a field of a kind takes it: a plain number becomes a length or an angle there; another kind is refused. */
Result as_kind(const Quantity &value, Kind field);

/** The names that a formula uses, each once, in the order in which they come first; what follows a mistake is left out. */
std::vector<std::string> names_in(std::string_view formula);

/** Whether a formula is a single number, with or without a unit. */
bool is_single_number(std::string_view formula);

/** Whether a formula is a single name, such as `= gap`. */
bool is_single_name(std::string_view formula);

/** The numbers without a unit in a formula: for each, the place in the text after its last digit. */
std::vector<std::size_t> plain_numbers(std::string_view formula);

/** The formula with the text that `with` gives in the place of each name; the rest, and a name it gives nothing for, stays. */
std::string replace_names(std::string_view formula, const std::function<std::optional<std::string>(const std::string &name)> &with);

/** Why a text cannot be the name of a parameter (R-PRM-001 C1, C2); nothing when it can. Names of others are not looked at. */
std::optional<std::string> name_problem(std::string_view name);

} // namespace core::params
