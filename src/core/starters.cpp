/**
 * @file
 * Building the templates and the built-in samples (starters.h).
 */
#include "core/starters.h"

#include "core/commands.h"
#include "core/document.h"
#include "core/library/part.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core {
namespace {

constexpr unsigned char BYTES[] = {
#include "starters.inc" // made by CMake: the files of data/starters, each with a zero at the end
};

std::string text_of(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    const auto *text = member ? member->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

std::vector<Starter> read_all() {
    std::vector<Starter> all;
    for (std::size_t at = 0; at < sizeof BYTES;) {
        std::string text(reinterpret_cast<const char *>(BYTES) + at); // each file ends with a zero
        at += text.size() + 1;
        auto source = json::parse(text);
        if (!source)
            continue; // the test of the starters finds it
        all.push_back({.id = text_of(*source, "id"),
                       .name = text_of(*source, "name"),
                       .type = text_of(*source, "type"),
                       .description = text_of(*source, "description"),
                       .picture = text_of(*source, "picture"),
                       .owner = text_of(*source, "owner"),
                       .source = std::move(*source)});
    }
    std::sort(all.begin(), all.end(), [](const Starter &a, const Starter &b) { return a.id < b.id; });
    return all;
}

std::string command(std::size_t number, const std::string &type, json::Value args) {
    return json::write({json::Object{{"schema", {1.0}},
                                     {"id", {"starter-" + std::to_string(number)}},
                                     {"type", {type}},
                                     {"args", std::move(args)}}});
}

/** The arguments of a step; those of `insert_part` with the file of the built-in library part that they name. */
json::Value filled_args(const std::string &type, const json::Value &args) {
    const auto *part = type != "insert_part" ? nullptr : library::find_part(library::builtin_library(), text_of(args, "library"));
    if (!part)
        return args;
    auto filled = args;
    auto &members = std::get<json::Object>(filled.content);
    members.erase("library");
    members["file"] = {part->text};
    return filled;
}

} // namespace

const std::vector<Starter> &starters() {
    static const std::vector<Starter> all = read_all();
    return all;
}

const Starter *find_starter(std::string_view id) {
    const auto &all = starters();
    const auto found = std::find_if(all.begin(), all.end(), [&](const Starter &starter) { return starter.id == id; });
    return found == all.end() ? nullptr : &*found;
}

std::variant<Model, Refusal> build_starter(const Starter &starter, Model model) {
    const bool in_mm = model.units == Units::mm;
    Document document(std::move(model), builtin_commands());
    std::size_t number = 0;
    const auto run = [&](const std::string &type, json::Value args) -> std::optional<Refusal> {
        const auto done = document.execute(command(++number, type, std::move(args)));
        if (const auto *refusal = std::get_if<Refusal>(&done))
            return Refusal{"The " + starter.name + " can't be made: " + refusal->reason};
        return std::nullopt;
    };
    if (auto refused = run("create_part", {json::Object{{"name", {text_of(starter.source, "part")}}}}))
        return *refused;
    const auto *settings = starter.source.member("settings");
    for (const auto &setting : settings && settings->as<json::Array>() ? *settings->as<json::Array>() : json::Array{})
        if (auto refused = run("add_parameter", {json::Object{{"name", {text_of(setting, "name")}},
                                                              {"formula", {text_of(setting, in_mm ? "mm" : "in")}}}}))
            return *refused;
    const auto *steps = starter.source.member("commands");
    for (const auto &step : steps && steps->as<json::Array>() ? *steps->as<json::Array>() : json::Array{}) {
        const auto *args = step.member("args");
        const auto type = text_of(step, "type");
        if (auto refused = run(type, args ? filled_args(type, *args) : json::Value{json::Object{}}))
            return *refused;
    }
    return *document.snapshot();
}

} // namespace core
