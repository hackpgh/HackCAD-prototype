#include "core/cam/job.h"

#include "core/json_fields.h"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <optional>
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

/** How many letters have to be changed, added or left out between two short words. */
std::size_t letters_between(std::string_view a, std::string_view b) {
    std::vector<std::size_t> row(b.size() + 1);
    std::iota(row.begin(), row.end(), std::size_t{0});
    for (std::size_t i = 1; i <= a.size(); ++i) {
        std::size_t before = std::exchange(row[0], i);
        for (std::size_t j = 1; j <= b.size(); ++j)
            before = std::exchange(row[j], std::min({row[j] + 1, row[j - 1] + 1, before + (a[i - 1] == b[j - 1] ? 0 : 1)}));
    }
    return row.back();
}

// trace: R-CAM-037.C24
/** Whether a field that nobody knows is a height map whose name was written wrong: then the cut must not become a flat one in silence. */
bool is_height_map(const std::string &name) {
    std::string plain;
    for (const char one : name)
        if (one != '_' && one != '-' && one != ' ')
            plain += one >= 'A' && one <= 'Z' ? static_cast<char>(one + 32) : one;
    return letters_between(plain, "heightmap") <= 2;
}

Setup setup_of(const json::Value &value) {
    const auto *holding = value.member("workholding");
    const auto *heights = value.member("heightMap");
    auto unknown = others(value, {"id", "name", "flip", "pins", "operations", "workholding", "heightMap"});
    const bool misspelt = std::erase_if(unknown, [](const auto &field) { return is_height_map(field.first); }) > 0;
    return {.id = text_of(value, "id"),
            .name = text_of(value, "name"),
            .flip = text_of(value, "flip"),
            .pins = list_of(value, "pins", &pin_of),
            .operations = list_of(value, "operations", &operation_of),
            .holding = holding ? workholding_of(*holding) : Workholding{},
            .height_map = heights ? height_map_of(*heights) : misspelt ? unreadable_map() : HeightMap{},
            .unknown = std::move(unknown)};
}

/** The IDs of the bits that the operations use, each once, in the order they come first. */
std::vector<std::string> used_bits(const Job &job) {
    std::vector<std::string> result;
    for (const auto &setup : job.setups)
        for (const auto &operation : setup.operations)
            if (!operation.tool.empty() && std::ranges::find(result, operation.tool) == result.end())
                result.push_back(operation.tool);
    return result;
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

std::string words_of(const json::Value &value) {
    const auto *words = value.as<std::string>();
    return words ? *words : std::string();
}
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
    if (!operation.need.empty())
        object.emplace("need", json::Value{operation.need});
    return joined(operation.unknown, std::move(object));
}

Operation operation_of(const json::Value &value) {
    const auto *geometry = value.member("geometry"), *settings = value.member("settings"), *need = value.member("need");
    return {.id = text_of(value, "id"),
            .name = text_of(value, "name"),
            .type = text_of(value, "type"),
            .geometry = geometry ? *geometry->as<json::Array>() : json::Array{},
            .tool = text_of(value, "tool"),
            .settings = settings ? *settings->as<json::Object>() : json::Object{},
            .need = need ? *need->as<json::Object>() : json::Object{},
            .on = yes(value, "on", true),
            .unknown = others(value, {"id", "name", "type", "geometry", "tool", "settings", "need", "on"})};
}

json::Value to_json(const Tool &tool) {
    json::Object object{{"number", {static_cast<double>(tool.number)}}, {"id", text(tool.id)}};
    if (tool.bit)
        object.emplace("bit", to_json(*tool.bit));
    return {std::move(object)};
}

Tool tool_of(const json::Value &value) {
    const auto *bit = value.member("bit");
    return {.number = static_cast<int>(number_of(value, "number", 1)), .id = text_of(value, "id"), .bit = bit ? std::optional(bit_of(*bit)) : std::nullopt};
}

json::Value to_json(const Setup &setup) {
    json::Object object{{"id", text(setup.id)}, {"name", text(setup.name)}, {"flip", text(setup.flip)}, {"pins", list_json(setup.pins)}, {"operations", list_json(setup.operations)}};
    if (setup.holding.is_set())
        object.emplace("workholding", to_json(setup.holding));
    if (setup.height_map.is_set())
        object.emplace("heightMap", to_json(setup.height_map));
    return joined(setup.unknown, std::move(object));
}

json::Value to_json(const Job &job) {
    json::Object object{{"id", text(job.id)},
                        {"name", text(job.name)},
                        {"machine", {json::Object{{"id", text(job.machine.id)}, {"name", text(job.machine.name)}}}},
                        {"body", text(job.body)},
                        {"blank", to_json(job.blank)},
                        {"zero", to_json(job.zero)},
                        {"setups", list_json(job.setups)}};
    if (!job.material.empty())
        object.emplace("material", text(job.material));
    if (!job.tools.empty())
        object.emplace("tools", list_json(job.tools));
    if (!job.board_revision.empty())
        object.emplace("boardRevision", text(job.board_revision));
    if (job.board_thickness > 0)
        object.emplace("boardThickness", json::Value{job.board_thickness});
    if (!job.board_changes.empty()) {
        json::Array changes;
        for (const auto &one : job.board_changes)
            changes.push_back(text(one));
        object.emplace("boardChanges", json::Value{std::move(changes)});
    }
    return joined(job.unknown, std::move(object));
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
            .material = text_of(value, "material"),
            .tools = list_of(value, "tools", &tool_of),
            .board_revision = text_of(value, "boardRevision"),
            .board_thickness = number_of(value, "boardThickness", 0),
            .board_changes = list_of(value, "boardChanges", &words_of),
            .unknown = others(value, {"id", "name", "machine", "body", "blank", "zero", "setups", "material", "tools", "boardRevision", "boardThickness", "boardChanges"})};
}

const Tool *tool_in(const Job &job, std::string_view id) {
    const auto found = std::ranges::find(job.tools, id, &Tool::id);
    return found == job.tools.end() ? nullptr : &*found;
}

Tool &tool_for(Job &job, const std::string &id) {
    if (const auto known = std::ranges::find(job.tools, id, &Tool::id); known != job.tools.end())
        return *known;
    const auto last = std::ranges::max_element(job.tools, {}, &Tool::number);
    const int number = last == job.tools.end() ? 1 : last->number + 1;
    job.tools.push_back({.number = number, .id = id});
    return job.tools.back();
}

void sort_out_tools(Job &job) {
    const auto used = used_bits(job);
    std::erase_if(job.tools, [&](const Tool &tool) { return std::ranges::find(used, tool.id) == used.end(); });
    for (const auto &id : used)
        tool_for(job, id);
}

// trace: R-CAM-008.C7
void renumber_tools(Job &job) {
    const auto used = used_bits(job);
    for (auto &tool : job.tools)
        tool.number = static_cast<int>(std::ranges::find(used, tool.id) - used.begin()) + 1;
    std::ranges::sort(job.tools, {}, &Tool::number);
}

std::string gap_text(const Job &job) {
    std::vector<int> numbers;
    for (const auto &tool : job.tools)
        numbers.push_back(tool.number);
    std::ranges::sort(numbers);
    int before = 0;
    for (const int number : numbers) {
        if (number != before + 1)
            return before == 0 ? "Tool numbers start at T" + std::to_string(number) : "Tool numbers skip from T" + std::to_string(before) + " to T" + std::to_string(number);
        before = number;
    }
    return {};
}

std::string setup_name(std::size_t place) {
    std::string name;
    for (++place; place > 0; place = (place - 1) / 26)
        name.insert(name.begin(), static_cast<char>('A' + (place - 1) % 26));
    return name;
}

} // namespace core::cam
