#include "core/cam/job.h"

#include "core/json_fields.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using json_fields::joined;
using json_fields::number_of;
using json_fields::others;
using json_fields::text_of;
using json_fields::yes;

json::Value text(const std::string &value) { return {value}; }

/** A list of a job as JSON. */
template <typename One> json::Value list_json(const std::vector<One> &list) {
    json::Array array;
    for (const auto &one : list)
        array.push_back(to_json(one));
    return {std::move(array)};
}

/** Every entry of a list, read by a function; none when the list is missing. */
template <typename One> std::vector<One> list_of(const json::Value &value, std::string_view name, One (*read)(const json::Value &)) {
    std::vector<One> result;
    if (const auto *found = value.member(name); found && found->as<json::Array>())
        for (const auto &one : *found->as<json::Array>())
            result.push_back(read(one));
    return result;
}

Setup setup_of(const json::Value &value) {
    return {.id = text_of(value, "id"),
            .name = text_of(value, "name"),
            .flip = text_of(value, "flip"),
            .pins = list_of(value, "pins", &pin_of),
            .operations = list_of(value, "operations", &operation_of),
            .unknown = others(value, {"id", "name", "flip", "pins", "operations"})};
}

} // namespace

bool Job::operator==(const Job &other) const { return json::write(to_json(*this)) == json::write(to_json(other)); }

json::Value to_json(const Blank &blank) {
    json::Object object{{"kind", text(blank.kind)}};
    if (blank.kind == "margin")
        object.emplace("margin", json::Value{blank.margin});
    if (blank.item) {
        object.emplace("item", source_to_json(*blank.item));
        object.emplace("alongX", json::Value{blank.along_x});
        object.emplace("alongY", json::Value{blank.along_y});
    }
    if (!blank.body.empty())
        object.emplace("body", text(blank.body));
    return joined(blank.unknown, std::move(object));
}

Blank blank_of(const json::Value &value) {
    const auto *item = value.member("item");
    return {.kind = text_of(value, "kind"),
            .margin = number_of(value, "margin", 0),
            .item = item ? read_source(*item) : nullptr,
            .along_x = number_of(value, "alongX", 0),
            .along_y = number_of(value, "alongY", 0),
            .body = text_of(value, "body"),
            .unknown = others(value, {"kind", "margin", "item", "alongX", "alongY", "body"})};
}

json::Value to_json(const Zero &zero) {
    json::Object object;
    if (zero.at)
        object.emplace("at", json::Value{json::Object{{"x", {zero.at->x}}, {"y", {zero.at->y}}, {"z", {zero.at->z}}}});
    else {
        object.emplace("height", text(zero.top ? "top" : "bottom"));
        object.emplace("place", text(zero.place));
    }
    return joined(zero.unknown, std::move(object));
}

Zero zero_of(const json::Value &value) {
    Zero zero{.top = text_of(value, "height") != "bottom", .place = text_of(value, "place"), .unknown = others(value, {"height", "place", "at"})};
    if (zero.place.empty())
        zero.place = "front_left";
    if (const auto *at = value.member("at"))
        zero.at = kernel::Vec3{number_of(*at, "x", 0), number_of(*at, "y", 0), number_of(*at, "z", 0)};
    return zero;
}

json::Value to_json(const Pin &pin) { return {json::Object{{"x", {pin.x}}, {"y", {pin.y}}, {"diameter", {pin.diameter}}}}; }

Pin pin_of(const json::Value &value) { return {.x = number_of(value, "x", 0), .y = number_of(value, "y", 0), .diameter = number_of(value, "diameter", 0)}; }

json::Value to_json(const Operation &operation) {
    json::Object object{{"id", text(operation.id)},
                        {"name", text(operation.name)},
                        {"type", text(operation.type)},
                        {"geometry", {operation.geometry}},
                        {"settings", {operation.settings}},
                        {"on", {operation.on}}};
    if (!operation.tool.empty())
        object.emplace("tool", text(operation.tool));
    return joined(operation.unknown, std::move(object));
}

Operation operation_of(const json::Value &value) {
    const auto *geometry = value.member("geometry"), *settings = value.member("settings");
    return {.id = text_of(value, "id"),
            .name = text_of(value, "name"),
            .type = text_of(value, "type"),
            .geometry = geometry ? *geometry->as<json::Array>() : json::Array{},
            .tool = text_of(value, "tool"),
            .settings = settings ? *settings->as<json::Object>() : json::Object{},
            .on = yes(value, "on", true),
            .unknown = others(value, {"id", "name", "type", "geometry", "tool", "settings", "on"})};
}

json::Value to_json(const Setup &setup) {
    return joined(setup.unknown, {{"id", text(setup.id)}, {"name", text(setup.name)}, {"flip", text(setup.flip)}, {"pins", list_json(setup.pins)}, {"operations", list_json(setup.operations)}});
}

json::Value to_json(const Job &job) {
    return joined(job.unknown, {{"id", text(job.id)},
                                {"name", text(job.name)},
                                {"machine", {json::Object{{"id", text(job.machine.id)}, {"name", text(job.machine.name)}}}},
                                {"body", text(job.body)},
                                {"blank", to_json(job.blank)},
                                {"zero", to_json(job.zero)},
                                {"setups", list_json(job.setups)}});
}

Job job_of(const json::Value &value) {
    const auto &machine = *value.member("machine");
    return {.id = text_of(value, "id"),
            .name = text_of(value, "name"),
            .machine = {.id = text_of(machine, "id"), .name = text_of(machine, "name")},
            .body = text_of(value, "body"),
            .blank = blank_of(*value.member("blank")),
            .zero = zero_of(*value.member("zero")),
            .setups = list_of(value, "setups", &setup_of),
            .unknown = others(value, {"id", "name", "machine", "body", "blank", "zero", "setups"})};
}

std::string setup_name(std::size_t place) {
    std::string name;
    for (++place; place > 0; place = (place - 1) / 26)
        name.insert(name.begin(), static_cast<char>('A' + (place - 1) % 26));
    return name;
}

} // namespace core::cam
