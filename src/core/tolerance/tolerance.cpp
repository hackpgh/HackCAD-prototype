#include "core/tolerance/tolerance.h"

#include "core/json_fields.h"
#include "core/model.h"
#include "core/tolerance/iso286.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace core::tolerance {
namespace {

constexpr std::array NAMES{std::pair{Type::plus_minus, "plusMinus"}, std::pair{Type::deviations, "deviations"},
                           std::pair{Type::limits, "limits"}, std::pair{Type::fit, "fit"}};
constexpr double MM_PER_INCH = 25.4;
constexpr const char *PLUS_MINUS = "\xC2\xB1", *MINUS = "\xE2\x88\x92", *DEGREES = "\xC2\xB0";
/** Values that differ by less are the same, in the units they are shown in. */
constexpr double SAME = 1e-7;
/** Decimals of a value that needs no more, and at most; of one that no number of them shows exactly, and of a fit. */
constexpr int MOST = 5, MM = 3, INCHES = 4;

/** What a tolerance is shown in. */
struct Scale {
    double unit = 1;  ///< What one of it is in mm or degrees.
    int places = MM;  ///< Decimals of a value that is not exact, and of a fit.
    std::string sign; ///< Behind each value.
};

Scale scale_of(const Display &display, bool angle) {
    if (angle)
        return {1, MM, DEGREES};
    return display.units == Units::mm ? Scale{1, MM, ""} : Scale{MM_PER_INCH, INCHES, ""};
}

/** The fewest decimals that show a value as it is. */
int decimals_of(double value, const Scale &scale) {
    double step = 1;
    for (int places = 0; places <= MOST; ++places, step *= 10)
        if (std::abs(std::round(value * step) / step - value) < SAME)
            return places;
    return scale.places;
}

std::string digits(double value, int places) {
    char text[64];
    std::snprintf(text, sizeof text, "%.*f", places, std::abs(value));
    return text;
}

/** A deviation with its sign, unless all its digits are 0. */
std::string signed_text(double value, int places, const Scale &scale) {
    const auto text = digits(value, places);
    const bool nothing = text.find_first_not_of("0.") == std::string::npos;
    return (nothing ? "" : value < 0 ? MINUS : "+") + text + scale.sign;
}

double value_at(const json::Value &kept, const char *end) {
    const auto *amount = kept.member(end);
    return amount ? json_fields::number_of(*amount, "value", 0) : 0;
}

} // namespace

std::string_view name_of(Type type) {
    return std::find_if(NAMES.begin(), NAMES.end(), [&](const auto &one) { return one.first == type; })->second;
}

std::optional<Type> type_named(std::string_view name) {
    const auto found = std::find_if(NAMES.begin(), NAMES.end(), [&](const auto &one) { return one.second == name; });
    return found == NAMES.end() ? std::nullopt : std::optional(found->first);
}

Tolerance read(const json::Value &kept, double size) {
    Tolerance result{.type = type_named(json_fields::text_of(kept, "type")).value_or(Type::plus_minus), .code = json_fields::text_of(kept, "code")};
    if (result.type == Type::fit) {
        const auto found = deviations_of(result.code, size);
        const auto *deviations = std::get_if<Deviations>(&found);
        result.known = deviations != nullptr;
        if (deviations) {
            result.upper = deviations->upper;
            result.lower = deviations->lower;
        }
        return result;
    }
    result.upper = value_at(kept, "upper");
    result.lower = result.type == Type::plus_minus ? -result.upper : value_at(kept, "lower");
    return result;
}

std::optional<Tolerance> of(const Feature &feature, const std::string &field, double size) {
    const auto found = feature.tolerances.find(field);
    return found == feature.tolerances.end() ? std::nullopt : std::optional(read(found->second, size));
}

json::Value to_json(const Tolerance &tolerance) {
    json::Object result{{"type", {std::string(name_of(tolerance.type))}}};
    if (!tolerance.code.empty())
        result.emplace("code", json::Value{tolerance.code});
    if (tolerance.type != Type::fit)
        result.emplace("upper", json::Value{json::Object{{"value", {tolerance.upper}}}});
    if (tolerance.type == Type::deviations || tolerance.type == Type::limits)
        result.emplace("lower", json::Value{json::Object{{"value", {tolerance.lower}}}});
    return {std::move(result)};
}

// trace: R-MACH-002.C4
std::optional<std::string> problem_of(const Tolerance &tolerance, double size) {
    if (tolerance.type == Type::fit && !tolerance.known) {
        const auto found = deviations_of(tolerance.code, size);
        const auto *why = std::get_if<std::string>(&found);
        return why ? std::optional(*why) : std::nullopt;
    }
    if (tolerance.type == Type::plus_minus && tolerance.upper < 0)
        return "A \xC2\xB1 value cannot be below 0";
    if (tolerance.upper < tolerance.lower)
        return "The larger size goes on top";
    if (size + tolerance.lower <= 0)
        return "The smallest allowed size would be 0 or less";
    return std::nullopt;
}

// trace: R-MACH-002.C2 R-MACH-002.C6 R-MACH-003.C4
Texts texts_of(const Tolerance &tolerance, double size, const Display &display, bool angle) {
    const auto scale = scale_of(display, angle);
    const double upper = tolerance.upper / scale.unit, lower = tolerance.lower / scale.unit, nominal = size / scale.unit;
    const bool fit = tolerance.type == Type::fit;
    const auto finer = [&](double a, double b) { return fit ? scale.places : std::max(decimals_of(a, scale), decimals_of(b, scale)); };
    const int off = finer(upper, lower), sizes = finer(nominal + upper, nominal + lower);
    return {.upper = signed_text(upper, off, scale),
            .lower = signed_text(lower, off, scale),
            .largest = digits(nominal + upper, sizes) + scale.sign,
            .smallest = digits(nominal + lower, sizes) + scale.sign};
}

// trace: R-MACH-002.C6 R-MACH-003.C8
std::string with_tolerance(const std::string &size, const std::optional<Tolerance> &tolerance, double value, const Display &display,
                           bool angle) {
    if (!tolerance)
        return size;
    if (tolerance->type == Type::fit)
        return size + " " + tolerance->code;
    const auto texts = texts_of(*tolerance, value, display, angle);
    if (tolerance->type == Type::limits)
        return texts.largest + OVER + texts.smallest;
    if (tolerance->type == Type::plus_minus) {
        const auto scale = scale_of(display, angle);
        const double off = tolerance->upper / scale.unit;
        return size + " " + PLUS_MINUS + digits(off, decimals_of(off, scale)) + scale.sign;
    }
    return size + " " + texts.upper + OVER + texts.lower;
}

std::string exact_text(double value, const Display &display) {
    const auto scale = scale_of(display, false);
    return digits(value / scale.unit, decimals_of(value / scale.unit, scale));
}

std::string on_one_line(std::string text) {
    if (const auto at = text.find(OVER); at != std::string::npos)
        text.replace(at, std::string_view(OVER).size(), " / ");
    return text;
}

} // namespace core::tolerance
