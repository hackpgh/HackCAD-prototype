/**
 * @file
 * How far a size may be off (R-MACH-002): a tolerance of a dimension, the sizes it allows and the text for it. A tolerance
 * says something about a part that is made; it never changes the model (C3).
 */
#pragma once

#include "core/json.h"
#include "core/units.h"

#include <optional>
#include <string>
#include <string_view>

namespace core {
struct Feature;
}

namespace core::tolerance {

/** The sign between two values that stand one above the other in a drawing (C6): `+0.02⁄−0.01`. Not the `/` of a fraction. */
inline constexpr const char *OVER = "\xE2\x81\x84";

enum class Type {
    plus_minus,
    deviations,
    limits,
    fit, ///< A code of ISO 286, whose deviations follow the size.
};

/** The name in files and commands: `plusMinus`, `deviations`, `limits` or `fit`. */
std::string_view name_of(Type type);
std::optional<Type> type_named(std::string_view name);

/** A tolerance of a size, worked out. */
struct Tolerance {
    Type type = Type::plus_minus;
    double upper = 0, lower = 0; ///< To the largest and the smallest allowed size, in mm, or degrees for an angle.
    std::string code = {};       ///< Of a fit; of another type the fit whose values the member typed over (UXR-MACH-001 C2).
    bool known = true;           ///< Whether the table has the size; a fit without its values shows only its code.

    bool operator==(const Tolerance &) const = default;
};

/**
 * Reads a tolerance as files keep it, for a size in mm or degrees. Values are `{"value": 0.05}`, with `formula` and `typed`
 * when a formula gives them.
 */
Tolerance read(const json::Value &kept, double size);

/** The tolerance of a field of a feature, such as `diameter`, or a rule of a sketch, for the size it has. */
std::optional<Tolerance> of(const Feature &feature, const std::string &field, double size);

/** The same without formulas, as a drawing keeps it. */
json::Value to_json(const Tolerance &tolerance);

/** Why a size cannot have such a tolerance; nothing when it can (C4). */
std::optional<std::string> problem_of(const Tolerance &tolerance, double size);

/** What the values of a tolerance look like, with as many decimals in all as the finest needs (C6). */
struct Texts {
    std::string upper, lower;      ///< With their signs, such as `+0.020` and `−0.005`; a 0 has none.
    std::string largest, smallest; ///< Such as `22.05` and `21.95`.
};
Texts texts_of(const Tolerance &tolerance, double size, const Display &display, bool angle);

/** The text of a dimension with its tolerance: `22 ±0.05`, `22 +0.020⁄−0.005`, `22.05⁄21.95` or `22 H7` (C6, R-MACH-003 C8). */
std::string with_tolerance(const std::string &size, const std::optional<Tolerance> &tolerance, double value, const Display &display,
                           bool angle = false);

/** A width or a deviation without a sign and without a unit, with as few decimals as show it: `0.1`; in inches never as a fraction. */
std::string exact_text(double value, const Display &display);

/** A text for a place with one line: `22 +0.020 / −0.005`. */
std::string on_one_line(std::string text);

} // namespace core::tolerance
