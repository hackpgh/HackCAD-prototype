#include "core/project_commands.h"

#include "core/electronics/boards.h"
#include "core/electronics/change_layout.h"
#include "core/electronics/linked_change.h"
#include "core/params/commands.h"
#include "core/print/process.h"
#include "core/sketch/args.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace core::project_commands {
namespace {

using sketch_args::Outcome;
using sketch_args::text;

/** A name without the spaces at its ends (R-APP-028 C7). */
std::string trimmed(const std::string &name) {
    constexpr std::string_view spaces = " \t\r\n";
    const auto first = name.find_first_not_of(spaces);
    if (first == std::string::npos)
        return {};
    return name.substr(first, name.find_last_not_of(spaces) - first + 1);
}

/** A name as it is compared with others: its ends trimmed and its ASCII letters small (R-APP-028 C5). */
std::string compared(const std::string &name) {
    auto result = trimmed(name);
    std::transform(result.begin(), result.end(), result.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
    return result;
}

/** Whether two names are the same (R-APP-028 C5). */
bool sameName(const std::string &a, const std::string &b) { return compared(a) == compared(b); }

/** Why a part or feature may not have a name: it is empty, or another of `others` has it; none when it may. */
template <typename Named>
std::optional<Refusal> refuseName(const std::string &name, const std::string &id, const std::vector<std::shared_ptr<const Named>> &others) {
    if (name.empty())
        return Refusal{"A name can't be empty"};
    const auto other = std::find_if(others.begin(), others.end(), [&](const auto &one) { return one->id != id && sameName(one->name, name); });
    if (other == others.end())
        return std::nullopt;
    if constexpr (std::is_same_v<Named, Part>)
        return Refusal{"Another part is called " + (*other)->name};
    else
        return Refusal{"Another " + std::string((*other)->type == "sketch" ? "sketch" : "step") + " is called " + (*other)->name};
}

/** Adds an empty part, made from what new parts are made from. */
Outcome create_part(const Model &before, const json::Value &args) {
    Applied result{before, text(args, "name")};
    Part part{"part-" + next_number(result.model, "part"), result.name, {}};
    part.stock = before.next_stock ? before.next_stock : before.stock; // R-WOOD-002 C2, C6
    result.model.parts.push_back(std::make_shared<const Part>(std::move(part)));
    return result;
}

/** Gives a part another name, which no other part has (R-APP-028 C5, C7). */
Outcome rename_part(const Model &before, const json::Value &args) {
    const auto name = trimmed(text(args, "name"));
    if (auto refused = refuseName(name, text(args, "part"), before.parts))
        return *refused;
    std::optional<Refusal> refused;
    auto outcome = with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        result.name = name;
        replace(result.model.parts[i], [&](Part &part) { part.name = result.name; });
        refused = params::rename_part(before, result.model, text(args, "part"));
    });
    return refused ? Outcome{*refused} : outcome;
}

/** Brings what a library part cut into other bodies in line with its end: a footprint goes, a mount is turned off (R-ASM-007 C4). */
void let_go(Model &model, const std::string &gone) {
    std::vector<std::string> footprints;
    for (auto &part : model.parts)
        for (std::size_t i = 0; i < part->features.size(); ++i) {
            const auto feature = part->features[i];
            const auto of = feature->params.find("of");
            if (feature->type != "footprint" || of == feature->params.end() || !of->second.as<std::string>() || *of->second.as<std::string>() != gone)
                continue;
            if (feature->params.contains("mount"))
                replace(part, [&](Part &changed) { replace(changed.features[i], [](Feature &one) { one.suppressed = true; }); });
            else
                footprints.push_back(feature->id);
        }
    for (const auto &footprint : footprints)
        model = std::move(std::get<Applied>(erase_feature(model, footprint)).model);
}

/** Deletes a part with its features and its parameters. */
Outcome delete_part(const Model &before, const json::Value &args) {
    std::optional<Refusal> refused;
    auto outcome = with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        result.model.parts.erase(result.model.parts.begin() + static_cast<std::ptrdiff_t>(i));
        refused = params::delete_part(before, result.model, text(args, "part"));
        electronics::follow_deleted(before, result.model);
    });
    if (refused)
        return *refused;
    if (auto *done = std::get_if<Applied>(&outcome))
        for (const auto &part : before.parts)
            if (part->id == text(args, "part"))
                for (const auto &feature : part->features)
                    if (feature->type == "library_part")
                        let_go(done->model, feature->id);
    return outcome;
}

/** Gives a feature another name, which no other feature of the project has (R-APP-028 C5, C7). */
Outcome rename_feature(const Model &before, const json::Value &args) {
    const auto name = trimmed(text(args, "name"));
    std::vector<std::shared_ptr<const Feature>> all; // of the whole project: sketches and steps share one name space
    for (const auto &part : before.parts)
        all.insert(all.end(), part->features.begin(), part->features.end());
    if (auto refused = refuseName(name, text(args, "feature"), all))
        return *refused;
    return with_feature(before, text(args, "feature"), [&](Applied &result, auto &features, std::size_t i) {
        result.name = name;
        replace(features[i], [&](Feature &feature) { feature.name = result.name; });
    });
}

/** Deletes one feature; a library part with the footprints it cuts into its hosts (R-LIB-006 C3), its mount turned off. */
Outcome delete_feature(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    if (electronics::is_linked_part(before, id))
        return electronics::linked_read_only();
    auto outcome = erase_feature(before, id);
    if (auto *done = std::get_if<Applied>(&outcome)) {
        let_go(done->model, id);
        electronics::follow_deleted(before, done->model);
    }
    return outcome;
}

/** Adds a datum plane to a part. */
Outcome add_plane(const Model &before, const json::Value &args) {
    return with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "plane");
        Feature feature{"plane-" + number, "plane", "Plane " + number, {}};
        result.name = feature.name;
        take_params(feature.params, args, "part");
        append(result, i, std::move(feature));
    });
}

/** Shows lengths in other units. No length changes. */
Outcome set_units(const Model &before, const json::Value &args) {
    Applied result{before, "Units"};
    result.model.units = units_named(text(args, "units")).value();
    return result;
}

/** Gives the project another type or other tool sets. Parts and features stay as they are. */
Outcome set_type(const Model &before, const json::Value &args) {
    Applied result{before, "Project type"};
    auto &model = result.model;
    model.type = text(args, "type");
    model.based_on = text(args, "basedOn");
    model.tool_sets.clear();
    for (const auto &value : *args.member("toolSets")->as<json::Array>()) {
        const auto &id = *value.as<std::string>();
        if (std::find(model.tool_sets.begin(), model.tool_sets.end(), id) == model.tool_sets.end())
            model.tool_sets.push_back(id);
    }
    if (model.type == before.type && model.tool_sets != before.tool_sets)
        result.name = "Tool sets";
    if (model.based_on != before.based_on)
        print::keep_processes(before, model); // R-FAB-001 C4
    return result;
}

} // namespace

Outcome erase_feature(const Model &before, const std::string &id) {
    for (std::size_t p = 0; p < before.parts.size(); ++p) {
        const auto i = place(before.parts[p]->features, id);
        if (i == before.parts[p]->features.size())
            continue;
        Applied result{before, before.parts[p]->features[i]->name};
        replace(result.model.parts[p], [&](Part &part) {
            part.features.erase(part.features.begin() + static_cast<std::ptrdiff_t>(i));
            if (part.marker && i < *part.marker)
                --*part.marker; // the bar stays after the same step (R-HIST-008 C3)
            if (part.marker && *part.marker >= part.features.size())
                part.marker.reset();
        });
        return result;
    }
    return unknown("feature", id);
}

std::vector<Command> commands() {
    return {{"create_part", &create_part},       {"rename_part", &rename_part}, {"delete_part", &delete_part},
            {"add_plane", &add_plane},           {"rename_feature", &rename_feature},
            {"delete_feature", &delete_feature}, {"set_type", &set_type},       {"set_units", &set_units}};
}

std::string free_name(const Model &model, const std::string &wanted) {
    std::set<std::string, std::less<>> taken;
    for (const auto &part : model.parts) // a step may have the name of a part, as the one of the part it makes
        for (const auto &feature : part->features)
            taken.insert(feature->name);
    if (!taken.contains(wanted))
        return wanted;
    for (std::size_t n = 2;; ++n)
        if (const auto name = wanted + " " + std::to_string(n); !taken.contains(name))
            return name;
}

Refusal unknown(const std::string &field, const std::string &id) {
    return {"`args." + field + "` names no " + field + " in this document: " + id};
}

std::string next_number(Model &model, const std::string &sort) { return std::to_string(++model.last_numbers[sort]); }

void take_params(json::Object &params, const json::Value &args, std::string_view target) {
    for (const auto &[name, value] : *args.as<json::Object>())
        if (name != target)
            params[name] = value;
}

PartNames::PartNames(const Model &model) {
    for (const auto &part : model.parts)
        taken_.insert(compared(part->name));
}

std::string PartNames::take(const std::string &wanted) {
    auto name = wanted;
    std::replace_if(name.begin(), name.end(), [](char c) { return static_cast<unsigned char>(c) < ' ' || c == 0x7f; }, ' ');
    name = trimmed(name);
    if (name.empty())
        name = "Part";
    auto result = name;
    for (auto &last = last_[compared(name)]; !taken_.insert(compared(result)).second;) {
        last = last < 2 ? 2 : last + 1;
        result = name + " " + std::to_string(last);
    }
    return result;
}

} // namespace core::project_commands
