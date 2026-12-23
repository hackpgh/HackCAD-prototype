/**
 * @file
 * The view `part_template` (R-LIB-009 C1, C4; DLG-LIB-01): what the publish dialog shows of a part of the project and the template
 * that it would publish, with each named size built. It builds, so the dialog reads it apart from the window (hc_query_apart()).
 */
#include "core/library/insert_commands.h"

#include "core/json_fields.h"
#include "core/library/build.h"
#include "core/library/publish.h"
#include "core/params/expression.h"
#include "core/session.h"

#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::library_commands {
namespace {

using json_fields::text_of;

/** The texts of a member that is a list. */
std::vector<std::string> texts_of(const json::Value &args, std::string_view name) {
    std::vector<std::string> texts;
    const auto *member = args.member(name);
    if (const auto *list = member ? member->as<json::Array>() : nullptr)
        for (const auto &item : *list)
            if (const auto *text = item.as<std::string>())
                texts.push_back(*text);
    return texts;
}

/** What the dialog asks for, as publish takes it; the part is the project's first when none is named. */
library::Publishing publishing_of(const Model &model, const json::Value &args) {
    library::Publishing publishing{.part = text_of(args, "part"),
                                   .name = text_of(args, "name"),
                                   .shelf = text_of(args, "shelf"),
                                   .tags = texts_of(args, "tags"),
                                   .source = text_of(args, "source"),
                                   .settings = {},
                                   .sizes = {}};
    if (publishing.part.empty() && !model.parts.empty())
        publishing.part = model.parts.front()->id;
    if (const auto *settings = args.member("settings"))
        for (const auto &setting : *settings->as<json::Array>())
            publishing.settings.push_back({.name = text_of(setting, "name"),
                                           .open = json_fields::yes(setting, "open", false),
                                           .label = text_of(setting, "label"),
                                           .smallest = text_of(setting, "smallest"),
                                           .largest = text_of(setting, "largest")});
    if (const auto *sizes = args.member("sizes"))
        for (const auto &size : *sizes->as<json::Array>()) {
            library::Size one{.name = text_of(size, "name"), .values = {}};
            if (const auto *values = size.member("values"))
                for (const auto &[name, formula] : *values->as<json::Object>())
                    if (const auto *text = formula.as<std::string>())
                        one.values.emplace(name, *text);
            publishing.sizes.push_back(std::move(one));
        }
    return publishing;
}

/** Why a size, or the part as it is when `size` is empty, does not build; empty when it builds. */
std::string fault_of(const library::Part &part, const std::string &size) {
    const auto built = library::build(part, size);
    return std::holds_alternative<Refusal>(built) ? std::get<Refusal>(built).reason : std::string();
}

json::Value read_template(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto publishing = publishing_of(model, args);
    json::Array parts, parameters, sizes;
    for (const auto &part : model.parts)
        parts.push_back({json::Object{{"id", {part->id}}, {"name", {part->name}}}});
    for (const auto *parameter : library::template_parameters(model, publishing.part))
        parameters.push_back({json::Object{{"name", {parameter->name}},
                                           {"kind", {std::string(params::name_of(parameter->kind))}},
                                           {"formula", {parameter->formula}},
                                           {"group", {parameter->group}}}});
    std::string problem, file, fault;
    const auto made = library::template_of(model, publishing);
    if (const auto *refusal = std::get_if<Refusal>(&made)) {
        problem = refusal->reason;
    } else {
        file = std::get<std::string>(made);
        const auto read = library::read_part(file, library::Origin::space); // template_of has read it once
        if (const auto *part = std::get_if<library::Part>(&read)) {
            if (part->sizes.empty())
                fault = fault_of(*part, "");
            for (const auto &size : part->sizes) {
                if (stop && stop())
                    break;
                sizes.push_back({json::Object{{"name", {size.name}}, {"fault", {fault_of(*part, size.name)}}}});
            }
        }
    }
    return {json::Object{{"parts", {std::move(parts)}},
                         {"part", {publishing.part}},
                         {"id", {library::id_of_name(publishing.name)}},
                         {"parameters", {std::move(parameters)}},
                         {"problem", {problem}},
                         {"file", {file}},
                         {"fault", {fault}},
                         {"sizes", {std::move(sizes)}}}};
}

json::Value read_template_here(const Session &session, const json::Value &args) { return read_template(*session.document().snapshot(), args, {}); }

} // namespace

NamedView template_view() { return {.name = "part_template", .read = &read_template_here, .needs_bodies = false}; }

ApartView template_apart_view() { return {.name = "part_template", .read = &read_template}; }

} // namespace core::library_commands
