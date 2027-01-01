/**
 * @file
 * What a shell is told of a library: plain JSON, so that the shell never reads a part file itself (A-LIB-1 K1).
 */
#include "core/library/view.h"

#include "core/library/build.h"
#include "core/library/plate.h"
#include "core/model.h"
#include "core/params/expression.h"
#include "core/params/parameters.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace library {
namespace {

json::Value text(std::string value) { return json::Value{std::move(value)}; }

json::Array texts(const std::vector<std::string> &values) {
    json::Array result;
    for (const auto &value : values)
        result.push_back(text(value));
    return result;
}

std::string origin_name(Origin origin) {
    switch (origin) {
    case Origin::builtin:
        return "builtIn";
    case Origin::space:
        return "space";
    case Origin::user:
        return "member";
    case Origin::project:
        break;
    }
    return "project";
}

/** What the Hole tool needs of a router base (R-LIB-016 C2): the hole in the middle is its opening, the others hold the router. */
std::optional<json::Value> router_json(const Part &part) {
    if (part.shelf != ROUTER_SHELF)
        return std::nullopt;
    double hole = 0, opening = 0;
    json::Array places;
    for (const auto &one : round_holes_of(part, shown_size(part))) {
        if (std::hypot(one.x, one.y) < 1e-6) {
            opening = one.diameter;
            continue;
        }
        if (places.empty())
            hole = one.diameter;
        places.push_back(json::Value{json::Array{{one.x}, {one.y}}});
    }
    if (places.empty())
        return std::nullopt;
    return json::Value{json::Object{{"screw", text(part.screw)}, {"hole", {hole}}, {"opening", {opening}}, {"holes", {std::move(places)}}}};
}

json::Value part_json(const Part &part) {
    std::vector<std::string> sizes;
    for (const auto &size : part.sizes)
        sizes.push_back(size.name);
    json::Object told{{"id", text(part.id)},
                         {"name", text(part.name)},
                         {"version", text(part.version)},
                         {"shelf", text(part.shelf)},
                         {"origin", text(origin_name(part.origin))},
                         {"file", text(part.file)},
                         {"source", text(source_of(part))},
                         {"sourceStated", json::Value{!part.source.empty()}},
                         {"standard", text(part.standard)},
                         {"tags", json::Value{texts(part.tags)}},
                         {"sizes", json::Value{texts(sizes)}},
                         {"shownSize", text(std::string(shown_size(part)))},
                         {"bought", json::Value{part.bought}},
                         {"process", text(part.process)},
                         {"mode", text(preset_mode(part))},
                         {"machine", json::Value{part.machine.has_value()}},
                         {"owner", text(part.owner)}};
    if (part.mount) {
        told.emplace("mount", json::Value{true});
        const auto foot = foot_of(part, shown_size(part));
        if (const auto *above = std::get_if<std::optional<double>>(&foot); above && *above)
            told.emplace("foot", json::Value{**above});
    }
    if (part.electronic && part.electronic->board)
        told.emplace("boardVersion", text(part.electronic->board->version));
    if (part.spring)
        told.emplace("spring", json::Value{choice_of(part, *part.spring)});
    if (auto router = router_json(part))
        told.emplace("router", std::move(*router));
    return {std::move(told)};
}

} // namespace

json::Value to_json(const Library &library) {
    json::Array parts, problems;
    for (const auto &part : library.parts)
        parts.push_back(part_json(part));
    for (const auto &faulty : library.faulty)
        problems.push_back({json::Object{{"file", text(faulty.file)}, {"reason", text(faulty.reason)}}});
    return {json::Object{{"parts", json::Value{std::move(parts)}}, {"problems", json::Value{std::move(problems)}}}};
}

json::Object choice_of(const Part &part, const Spring &spring) {
    return {{"id", {part.id}},
            {"size", {part.sizes.empty() ? std::string() : part.sizes.front().name}},
            {"name", {part.name}},
            {"kind", {spring.kind}},
            {"pattern", {spring.pattern}},
            {"least", {spring.least}},
            {"most", {spring.most}},
            {"unit", {spring.unit}},
            {"pieces", {static_cast<double>(spring.pieces)}},
            {"example", {spring.example}}};
}

std::string_view shown_size(const Part &part) { return part.sizes.empty() ? std::string_view() : part.sizes[part.sizes.size() / 2].name; }

std::variant<json::Value, core::Refusal> details_of(const Part &part, std::string_view size) {
    auto model = model_of(part, size);
    if (auto *refusal = std::get_if<core::Refusal>(&model))
        return std::move(*refusal);
    json::Array settings, locked;
    for (const auto &parameter : std::get<core::Model>(model).parameters) {
        const auto &value = std::get<core::params::Quantity>(parameter->value);
        json::Value setting{json::Object{{"name", text(parameter->name)},
                                         {"kind", text(std::string(core::params::name_of(value.kind)))},
                                         {"value", json::Value{value.value}},
                                         {"text", text(core::params::as_formula(value))}}};
        (is_locked(part, parameter->name) ? locked : settings).push_back(std::move(setting));
    }
    return json::Value{json::Object{{"part", text(part.id)},
                                    {"size", text(std::string(size))},
                                    {"settings", json::Value{std::move(settings)}},
                                    {"locked", json::Value{std::move(locked)}},
                                    {"partFile", text(part.text)}}};
}

} // namespace library
