// Commands for parameters and what came of them.
#pragma once

#include "core/document.h"
#include "core/params/parameters.h"

#include <array>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"

namespace params_fixtures {

inline std::string add(const std::string &name, const std::string &formula, const std::string &kind = "", const std::string &group = "") {
    json::Object args{{"name", {name}}, {"formula", {formula}}};
    if (!kind.empty())
        args["kind"] = json::Value{kind};
    if (!group.empty())
        args["group"] = json::Value{group};
    return commands::make("add_parameter", json::write(json::Value{std::move(args)}));
}

inline std::string edit(const std::string &id, const std::string &formula) {
    return commands::make("edit_parameter", json::write(json::Value{json::Object{{"parameter", {id}}, {"formula", {formula}}}}));
}

inline std::string rename(const std::string &id, const std::string &name) {
    return commands::make("rename_parameter", json::write(json::Value{json::Object{{"parameter", {id}}, {"name", {name}}}}));
}

// Deletes one; `replacement` is JSON.
inline std::string remove(const std::string &id, const std::string &replacement = "") {
    return commands::make("delete_parameter", R"({"parameter":")" + id + "\"" +
                                                  (replacement.empty() ? "" : R"(,"replacement":)" + replacement) + "}");
}

inline std::string extrude(const std::string &part, const std::string &width, const std::string &depth, const std::string &distance) {
    return commands::make("add_extrude", json::write(json::Value{json::Object{
                                             {"part", {part}}, {"width", {width}}, {"depth", {depth}}, {"distance", {distance}}}}));
}

inline void run(core::Document &document, const std::string &command) {
    const auto result = document.execute(command);
    if (const auto *refused = std::get_if<core::Refusal>(&result))
        FAIL() << command << ": " << refused->reason;
}

// Why a command was refused; empty when it was not.
inline std::string refusal(core::Document &document, const std::string &command) {
    const auto result = document.execute(command);
    const auto *refused = std::get_if<core::Refusal>(&result);
    return refused ? refused->reason : "";
}

// A copy of the parameter with a name; one without an ID when there is none.
inline core::Parameter named(const core::Document &document, const std::string &name) {
    const auto model = document.snapshot();
    const auto *found = core::params::named(*model, name);
    if (!found)
        ADD_FAILURE() << "no parameter " << name;
    return found ? *found : core::Parameter{};
}

inline std::string id_of(const core::Document &document, const std::string &name) { return named(document, name).id; }

inline double value(const core::Document &document, const std::string &name) {
    const auto parameter = named(document, name);
    if (const auto *problem = std::get_if<core::params::Problem>(&parameter.value)) {
        ADD_FAILURE() << name << ": " << problem->reason;
        return 0;
    }
    return std::get<core::params::Quantity>(parameter.value).value;
}

inline std::shared_ptr<const core::Feature> feature(const core::Document &document, const std::string &id) {
    for (const auto &part : document.snapshot()->parts)
        for (const auto &found : part->features)
            if (found->id == id)
                return found;
    return nullptr;
}

// A setting of a feature, in mm.
inline double setting(const core::Document &document, const std::string &id, const std::string &name) {
    const auto found = feature(document, id);
    return found ? *found->params.at(name).as<double>() : 0;
}

// The formula of a setting; empty when it has none.
inline std::string formula(const core::Document &document, const std::string &id, const std::string &name) {
    const auto found = feature(document, id);
    const auto entry = found ? found->formulas.find(name) : json::Object::const_iterator{};
    return found && entry != found->formulas.end() ? *entry->second.member("formula")->as<std::string>() : "";
}

} // namespace params_fixtures
