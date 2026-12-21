/**
 * @file
 * How lengths are shown and typed (R-APP-009, R-APP-010). Lengths are always kept in millimetres; units only decide on
 * the text. Nothing here depends on the language of the computer.
 */
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace core {

/** What a project shows lengths in. */
enum class Units {
    mm,
    inch_fractions, ///< To the nearest 1/32.
    inch_decimals,  ///< To three places.
};

/** The name in files and messages: `mm`, `in_fractions` or `in_decimals`. */
std::string_view name_of(Units units);

/** The units with such a name. */
std::optional<Units> units_named(std::string_view name);

/** Units, and how exactly they are shown. */
struct Display {
    Units units = Units::mm;
    bool machining = false; ///< Millimetres then have three places instead of two.
};

/** A length as text. */
struct ShownLength {
    std::string text;     ///< Without a unit, such as `1 3/8`.
    bool rounded = false; ///< Whether reading the text gives another length, by more than a millionth of a micrometre.
};

/** Writes a length in millimetres in the units of a project. */
ShownLength show_length(double length, const Display &display);

/** A length as people write it in a message, with one decimal at least: `0.3`, `1.0`, `0.25`. */
std::string show_mm(double length);

/**
 * The same length in the other system, with its unit, for when the pointer rests on it: `25 mm`, or `1 3/8 in` in a
 * project in millimetres. With "≈" when it is rounded. Millimetres that were rounded are repeated with all their places.
 */
std::string show_in_other_units(double length, const Display &display);

/** Writes an area in square millimetres with its unit and commas, such as `1,600 mm²` or `2.48 in²`. */
std::string show_area(double area, const Display &display);

/** The smallest step that is shown: `0.01`, `0.001` or `1/32`. */
std::string_view precision(const Display &display);

/** Why a text is not a length. */
struct NotALength {
    std::string reason;      ///< A sentence that quotes what could not be read.
    bool expression = false; ///< Whether it is a formula, which something else has to compute.
};

/**
 * Reads one length with or without its unit, such as `2.5 cm`, `0,75"`, `1-3/8` or `1'`, and gives millimetres.
 * @param units for a number without a unit
 */
std::variant<double, NotALength> read_length(std::string_view text, Units units);

} // namespace core
