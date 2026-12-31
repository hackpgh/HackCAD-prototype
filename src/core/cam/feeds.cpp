#include "core/cam/feeds.h"

#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>

namespace core::cam {
namespace {

constexpr double INCH = 25.4;

/** A limit of a profile that is a number over 0; a machine that says something else limits nothing here and is not ready. */
std::optional<double> usable(const std::optional<double> &value) { return value && std::isfinite(*value) && *value > 0 ? value : std::nullopt; }

std::optional<double> number_in(const json::Object &object, std::string_view name) {
    const auto found = object.find(std::string(name));
    const auto *number = found == object.end() ? nullptr : found->second.as<double>();
    return number ? std::optional(*number) : std::nullopt;
}

/** Brings a number under a limit; whether it had to be. */
bool hold(double &value, const std::optional<double> &highest) {
    if (!highest || value <= *highest)
        return false;
    value = *highest;
    return true;
}

} // namespace

Limits limits_of(const Machine &machine) {
    return {.feed_xy = usable(machine.feed_xy), .feed_z = usable(machine.feed_z), .lowest = usable(machine.lowest), .highest = usable(machine.highest)};
}

Limits limits_in(const json::Value &args) {
    const auto *given = args.member("limits");
    const auto *object = given ? given->as<json::Object>() : nullptr;
    if (!object)
        return {};
    return {.feed_xy = usable(number_in(*object, "feedXY")), .feed_z = usable(number_in(*object, "feedZ")), .lowest = usable(number_in(*object, "lowest")), .highest = usable(number_in(*object, "highest"))};
}

Typed typed_in(const json::Object &settings) {
    return {.feed = number_in(settings, "feed"), .plunge = number_in(settings, "plungeFeed"), .speed = number_in(settings, "spindleSpeed"), .depth = number_in(settings, "depthPerPass")};
}

// trace: R-CAM-007.C1, R-CAM-007.C3, R-CAM-007.C4, R-CAM-007.C6, R-CAM-007.C7, R-CAM-007.C15
Numbers numbers(const Bit &bit, std::string_view material, std::string_view preset, const Typed &typed, const Limits &limits) {
    const auto chosen = std::ranges::find(PRESETS, preset, &Preset::id);
    const auto &how = chosen == PRESETS.end() ? PRESETS[1] : *chosen;
    const auto found = bit.cutting.find(material);
    const auto cutting = found == bit.cutting.end() ? Cutting{} : found->second;

    Numbers result;
    result.usual_speed = !typed.speed && !cutting.speed;
    result.speed = typed.speed.value_or(cutting.speed.value_or(USUAL_SPEED));
    result.speed_limited = hold(result.speed, limits.highest);
    if (limits.lowest && result.speed < *limits.lowest) {
        result.speed = *limits.lowest;
        result.speed_limited = true;
    }
    if (typed.depth)
        result.depth = typed.depth;
    else if (cutting.depth_per_pass)
        result.depth = std::min(bit.mm(*cutting.depth_per_pass) * how.depth, bit.mm(bit.cutting_length));
    if (!cutting.chip_load)
        return result; // a feed that was typed for another material is no answer either
    result.chip_load = bit.mm(*cutting.chip_load);
    result.plain_feed = result.speed * bit.flutes * *result.chip_load;
    result.feed = typed.feed.value_or(*result.plain_feed * how.feed);
    result.feed_limited = hold(*result.feed, limits.feed_xy);
    if (const double above = *result.feed / *result.plain_feed - 1; above > 1e-6)
        result.over = std::max(1, static_cast<int>(std::min(std::round(above * 100), 1e6)));
    result.plunge = typed.plunge.value_or(*result.feed * PLUNGE);
    result.plunge_limited = hold(*result.plunge, limits.feed_z);
    return result;
}

// trace: R-CAM-013.C3
Numbers of_drill(Numbers now, const Bit &drill, const Typed &typed, const Limits &limits) {
    const double peck = PECK * drill.width();
    now.depth = std::min(now.depth.value_or(peck), peck);
    if (!typed.plunge && now.feed) {
        now.plunge = now.feed;
        now.plunge_limited = hold(*now.plunge, limits.feed_z);
    }
    return now;
}

// trace: R-CAM-013.C5
Numbers of_tap(Numbers now, double pitch, const Limits &limits) {
    double feed = now.speed * pitch;
    if (hold(feed, limits.feed_z)) {
        now.speed = feed / pitch;
        now.speed_limited = true;
    }
    now.feed = now.plunge = feed;
    now.chip_load = now.plain_feed = now.depth = std::nullopt;
    now.over = 0;
    now.feed_limited = now.plunge_limited = false;
    return now;
}

// trace: R-CAM-007.C9
std::optional<std::string> limit_problem(const json::Object &settings, const Limits &limits, Units units) {
    struct Field {
        const char *name;
        const char *said;
        std::optional<double> lowest, highest;
        std::string (*show)(double, Units);
    };
    const auto speed_text = [](double speed, Units) { return stock::decimals(speed) + " rpm"; };
    const std::array<Field, 4> fields{{{"feed", "The feed", {}, limits.feed_xy, &feed_text},
                                       {"plungeFeed", "The plunge feed", {}, limits.feed_z, &feed_text},
                                       {"spindleSpeed", "The spindle speed", limits.lowest, limits.highest, speed_text},
                                       {"depthPerPass", "The depth per pass", {}, {}, &stock::length_text}}};
    for (const auto &field : fields) {
        const auto value = number_in(settings, field.name);
        if (!value)
            continue;
        if (!std::isfinite(*value) || *value <= 0)
            return std::string(field.said) + " must be a number over 0.";
        if (field.highest && *value > *field.highest)
            return std::string(field.said) + " can be at most " + field.show(*field.highest, units) + " on this machine.";
        if (field.lowest && *value < *field.lowest)
            return std::string(field.said) + " must be at least " + field.show(*field.lowest, units) + " on this machine.";
    }
    return {};
}

// trace: R-CAM-010.C2, R-CAM-010.C3
std::optional<std::string> cut_problem(const json::Object &settings, const Bit *bit, Units units) {
    if (const auto stepover = number_in(settings, "stepover"); stepover && !(*stepover >= 5 && *stepover <= 90))
        return "The stepover must be from 5 % to 90 % of the width of the bit.";
    if (const auto depth = number_in(settings, "depthPerPass"); depth && bit && *depth > bit->mm(bit->cutting_length) + 1e-6)
        return deep_text(*bit, units);
    return {};
}

std::string deep_text(const Bit &bit, Units units) {
    return "The depth per pass can be at most " + stock::length_text(bit.mm(bit.cutting_length), units) + ", the cutting length of this bit.";
}

std::string feed_text(double feed, Units units) {
    char text[48];
    std::snprintf(text, sizeof text, units == Units::mm ? "%.0f mm/min" : "%.1f in/min", units == Units::mm ? feed : feed / INCH);
    return text;
}

} // namespace core::cam
