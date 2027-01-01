#include "core/cam/bit.h"

#include "core/json_fields.h"
#include "core/schema.h"
#include "core/features/hole_sizes.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using json_fields::joined;
using json_fields::number_of;
using json_fields::others;
using json_fields::text_of;
using json_fields::yes;

json::Value text(const std::string &value) { return {value}; }

std::optional<double> number_in(const json::Value &value, std::string_view name) {
    const auto *found = value.member(name);
    const auto *number = found ? found->as<double>() : nullptr;
    return number ? std::optional(*number) : std::nullopt;
}

void put(json::Object &into, const char *name, const std::optional<double> &number) {
    if (number)
        into.emplace(name, json::Value{*number});
}

void put(json::Object &into, const char *name, const std::string &words) {
    if (!words.empty())
        into.emplace(name, text(words));
}

bool over_zero(double number) { return std::isfinite(number) && number > 0; }

/** The types that are nothing without an angle. */
bool has_angle(const std::string &type) { return type == "v_bit" || type == "countersink" || type == "tapered_ball"; }

json::Value to_json(const Cutting &cutting) {
    json::Object result;
    put(result, "chipLoad", cutting.chip_load);
    put(result, "depthPerPass", cutting.depth_per_pass);
    put(result, "speed", cutting.speed);
    put(result, "note", cutting.note);
    return joined(cutting.unknown, std::move(result));
}

Cutting cutting_of(const json::Value &value) {
    return {.chip_load = number_in(value, "chipLoad"),
            .depth_per_pass = number_in(value, "depthPerPass"),
            .speed = number_in(value, "speed"),
            .note = text_of(value, "note"),
            .unknown = others(value, {"chipLoad", "depthPerPass", "speed", "note"})};
}

} // namespace

// trace: R-CAM-005.C2
std::optional<std::string> problem_of(const Bit &bit) {
    if (!over_zero(bit.diameter))
        return "The diameter must be more than 0.";
    if (!over_zero(bit.cutting_length))
        return "The cutting length must be more than 0.";
    if (bit.flutes <= 0)
        return "The number of flutes must be more than 0.";
    if (!over_zero(bit.reach))
        return "The reach must be more than 0.";
    if (!over_zero(bit.shank))
        return "The shank must be more than 0.";
    if (bit.cutting_length > bit.reach)
        return "The cutting length cannot be longer than the reach.";
    if (has_angle(bit.type) && !bit.angle)
        return "The angle is missing.";
    if (bit.angle && !(*bit.angle >= 10 && *bit.angle <= 170))
        return "The angle must be from 10° to 170°.";
    if (bit.corner_radius && !(*bit.corner_radius >= 0 && *bit.corner_radius <= bit.diameter / 2))
        return "The corner radius must be from 0 to half the diameter.";
    if (bit.tip_width && !(*bit.tip_width >= 0 && *bit.tip_width < bit.diameter))
        return "The width of the tip must be from 0 to less than the diameter.";
    if (bit.pitch && !(over_zero(*bit.pitch) && *bit.pitch < bit.diameter))
        return "The pitch must be more than 0 and less than the diameter.";
    for (const auto &[material, cutting] : bit.cutting) {
        const auto in = " for " + word_for(MATERIALS, material) + " must be more than 0.";
        if (cutting.chip_load && !over_zero(*cutting.chip_load))
            return "The chip load" + in;
        if (cutting.depth_per_pass && !over_zero(*cutting.depth_per_pass))
            return "The depth per pass" + in;
        if (cutting.speed && !over_zero(*cutting.speed))
            return "The spindle speed" + in;
    }
    return {};
}

json::Value to_json(const Bit &bit) {
    json::Object result{{"id", text(bit.id)},
                        {"name", text(bit.name)},
                        {"type", text(bit.type)},
                        {"unit", text(bit.unit)},
                        {"diameter", {bit.diameter}},
                        {"cuttingLength", {bit.cutting_length}},
                        {"reach", {bit.reach}},
                        {"shank", {bit.shank}},
                        {"flutes", {static_cast<double>(bit.flutes)}}};
    put(result, "flute", bit.flute);
    put(result, "angle", bit.angle);
    put(result, "cornerRadius", bit.corner_radius);
    put(result, "tipWidth", bit.tip_width);
    put(result, "pitch", bit.pitch);
    put(result, "drawer", bit.drawer);
    if (bit.centre_cutting)
        result.emplace("centreCutting", json::Value{true});
    if (!bit.in_drawer)
        result.emplace("inDrawer", json::Value{false});
    if (!bit.cutting.empty()) {
        json::Object cutting;
        for (const auto &[material, one] : bit.cutting)
            cutting.emplace(material, to_json(one));
        result.emplace("cutting", json::Value{std::move(cutting)});
    }
    return joined(bit.unknown, std::move(result));
}

Bit bit_of(const json::Value &value) {
    Bit bit{.id = text_of(value, "id"),
            .name = text_of(value, "name"),
            .type = text_of(value, "type"),
            .flute = text_of(value, "flute"),
            .unit = text_of(value, "unit"),
            .diameter = number_of(value, "diameter", 0),
            .angle = number_in(value, "angle"),
            .tip_width = number_in(value, "tipWidth"),
            .pitch = number_in(value, "pitch"),
            .corner_radius = number_in(value, "cornerRadius"),
            .cutting_length = number_of(value, "cuttingLength", 0),
            .reach = number_of(value, "reach", 0),
            .shank = number_of(value, "shank", 0),
            .flutes = static_cast<int>(std::clamp(number_of(value, "flutes", 0), 0.0, 1000.0)),
            .centre_cutting = yes(value, "centreCutting", false),
            .drawer = text_of(value, "drawer"),
            .in_drawer = yes(value, "inDrawer", true),
            .unknown = others(value, {"id", "name", "type", "flute", "unit", "diameter", "angle", "cornerRadius", "tipWidth", "pitch", "cuttingLength", "reach", "shank", "flutes", "centreCutting", "drawer", "inDrawer", "cutting",
                               "owner", "file", "owned", "typeName", "kind", "size", "width"})}; // the last ones are those of library_json()
    if (const auto *cutting = value.member("cutting"); cutting && cutting->as<json::Object>())
        for (const auto &[material, one] : *cutting->as<json::Object>())
            bit.cutting.emplace(material, cutting_of(one));
    // Whose it is goes along to the window and back; a file does not say it, and the library says it over.
    if (const auto owner = text_of(value, "owner"); !owner.empty())
        bit.owner = owner == "space" ? BitOwner::space : owner == "member" ? BitOwner::member : BitOwner::built_in;
    bit.file = text_of(value, "file");
    return bit;
}

std::vector<Bit> library_in(const json::Value &args) {
    std::vector<Bit> result;
    if (const auto *given = args.member("bits"))
        for (const auto &one : *given->as<json::Array>())
            result.push_back(bit_of(one));
    return result;
}

std::variant<Bit, std::string> read_bit(const json::Value &value) {
    if (auto problem = schema::check(value, *schema::definition("bit")))
        return *std::move(problem);
    auto bit = bit_of(value);
    if (auto problem = problem_of(bit))
        return *std::move(problem);
    return bit;
}

std::string size_text(const Bit &bit, double length) { return stock::length_text(bit.mm(length), bit.unit == "in" ? Units::inch_fractions : Units::mm); }

std::string drill_text(double diameter, Units units) {
    const auto name = features::drill_named(diameter);
    if (name.empty())
        return stock::length_text(diameter, units);
    char size[32];
    std::snprintf(size, sizeof size, units == Units::mm ? "%.2f" : "%.4f", units == Units::mm ? diameter : diameter / 25.4);
    std::string number(size);
    number.erase(number.find_last_not_of('0') + 1);
    if (number.ends_with('.'))
        number.pop_back();
    return name + " (" + number + (units == Units::mm ? " mm)" : " in)");
}

std::string kind_text(const Bit &bit) {
    const auto type = word_for(BIT_TYPES, bit.type), wide = bit.type == "drill" ? drill_text(bit.width(), bit.unit == "in" ? Units::inch_fractions : Units::mm) : size_text(bit, bit.diameter);
    if (bit.angle)
        return stock::decimals(*bit.angle) + "° " + type + ", " + wide;
    return wide + " " + type + (bit.flute.empty() ? "" : " " + bit.flute);
}

} // namespace core::cam
