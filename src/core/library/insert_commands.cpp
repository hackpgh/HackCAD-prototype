#include "core/library/insert_commands.h"

#include "core/command_support.h"
#include "core/eval/model_footprints.h"
#include "core/eval/model_library.h"
#include "core/eval/plan.h"
#include "core/exchange/import_commands.h"
#include "core/library/build.h"
#include "core/library/machines.h"
#include "core/library/part.h"
#include "core/library/view.h"
#include "core/params/parameters.h"
#include "core/params/sizes.h"
#include "core/print/process.h"
#include "core/session.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace core::library_commands {
namespace {

using namespace command_support;

constexpr std::string_view SETTING = "set.";

/** A text of a feature's settings; empty when it has none. */
std::string param(const Feature &feature, const char *name) {
    const auto found = feature.params.find(name);
    const auto *text = found == feature.params.end() ? nullptr : found->second.as<std::string>();
    return text ? *text : std::string();
}

/** A text argument; `otherwise` when it is not given. */
std::string optional_text(const json::Value &args, const char *name, std::string otherwise) {
    const auto *given = args.member(name);
    const auto *text = given ? given->as<std::string>() : nullptr;
    return text ? *text : std::move(otherwise);
}

/** The library part that a step `library_part` uses, from the copy that the project keeps. */
std::optional<library::Part> kept_part(const Model &model, const Feature &feature) {
    const auto kept = model.library.find(param(feature, "part"));
    if (kept == model.library.end() || !kept->second)
        return std::nullopt;
    auto read = library::read_part(*kept->second, library::Origin::project);
    if (auto *part = std::get_if<library::Part>(&read))
        return std::move(*part);
    return std::nullopt;
}

/** A name for a new feature that no other has: with ` 2`, ` 3` and so on when it is taken (R-APP-028 C5). */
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

/** Why a size is not one of the part; nothing when it is, or when it is empty for a part without sizes. */
std::optional<Refusal> not_a_size(const library::Part &part, const std::string &size) {
    if ((size.empty() && part.sizes.empty()) || library::find_size(part, size))
        return std::nullopt;
    return Refusal{part.name + " has no size \"" + size + "\"."};
}

/** Why a part cannot be inserted in a mode: a machine is only ever a reference (R-LIB-012 C1). */
std::optional<Refusal> not_a_mode(const library::Part &part, const std::string &mode) {
    if (!part.machine || mode == "reference")
        return std::nullopt;
    return Refusal{part.name + " is a machine: it can only be a Reference, which is not in the parts list and not exported."};
}

/**
 * Takes the formulas of `settings` as the part's settings, `set.<name>`; refuses a locked one (R-LIB-004 C1, C5) and a value
 * outside the limits of a template (R-LIB-009 C3).
 */
std::optional<Refusal> take_settings(Model &model, const std::string &in, const library::Part &part, const std::string &size,
                                     Feature &feature, const json::Value *settings) {
    if (!settings)
        return std::nullopt;
    const auto alone = library::model_of(part, size);
    if (const auto *refusal = std::get_if<Refusal>(&alone))
        return *refusal;
    const auto &parameters = std::get<Model>(alone).parameters;
    for (const auto &[name, value] : *settings->as<json::Object>()) {
        const auto found = std::find_if(parameters.begin(), parameters.end(), [&](const auto &one) { return one->name == name; });
        if (found == parameters.end())
            return Refusal{part.name + " has no setting \"" + name + "\"."};
        if (library::is_locked(part, name))
            return Refusal{"The setting " + name + " of " + part.name + " is locked."};
        const auto field = std::string(SETTING) + name;
        const auto *formula = value.as<std::string>();
        if (!formula) {
            feature.formulas.erase(field);
            continue;
        }
        auto taken = params::take(model, in, *formula, (*found)->kind);
        if (const auto *refused = std::get_if<Refusal>(&taken))
            return Refusal{"`args.settings." + name + "`: " + refused->reason};
        if (auto outside = library::outside_limits(part, name, (*found)->kind, std::get<params::Taken>(taken).value))
            return outside;
        feature.formulas[field] = std::move(std::get<params::Taken>(taken).kept);
    }
    return std::nullopt;
}

/** Takes `at`, `move` and `joint` (R-LIB-005 C6, C7); a joint of null makes the part free again. */
std::optional<Refusal> take_place(const Model &model, Feature &feature, const json::Value &args) {
    if (const auto *at = args.member("at")) {
        if (auto wrong = exchange::not_a_place(*at))
            return wrong;
        feature.params.insert_or_assign("at", *at);
    }
    if (const auto *move = args.member("move")) {
        if (move->as<json::Array>()->size() != 3)
            return Refusal{"`args.move` has three numbers, in mm."};
        feature.params.insert_or_assign("move", *move);
    }
    const auto *joint = args.member("joint");
    if (!joint)
        return std::nullopt;
    if (!joint->as<json::Object>()) {
        feature.params.erase("joint");
        feature.params.erase("move");
        return std::nullopt;
    }
    const auto &body = text(*joint, "body");
    const auto *in = attach::part_of(model, body);
    if (!in)
        return project_commands::unknown("joint.body", body);
    if (const auto *own = attach::part_of(model, feature.id); own && own != in)
        return Refusal{"A part sits only on a body of its own part: " + body + " is in " + in->name + "."};
    feature.params.insert_or_assign("joint", *joint);
    return std::nullopt;
}

/** The footprints of a library part: the ID of each and the body it cuts into. */
std::vector<std::pair<std::string, std::string>> footprints_of(const Model &model, const std::string &id) {
    std::vector<std::pair<std::string, std::string>> found;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type == "footprint" && param(*feature, "of") == id)
                found.emplace_back(feature->id, param(*feature, "body"));
    return found;
}

/** Deletes a feature as `delete_feature` does. */
Outcome deleted(const Model &model, const std::string &id) {
    static const ApplyCommand apply = [] {
        for (const auto &one : project_commands::commands())
            if (std::string_view(one.name) == "delete_feature")
                return one.apply;
        return ApplyCommand{};
    }();
    return apply(model, json::Value{json::Object{{"feature", {id}}}});
}

/**
 * Brings the footprints of a library part in line with it (R-LIB-004 C3, R-LIB-006 C1, C6): one in each body of `hosts`, or
 * else in those it cuts already, or else in the body it sits on, when it is a joined Footprint; none when it is not.
 */
std::optional<Refusal> settle_footprints(Applied &result, const std::string &id, std::optional<std::vector<std::string>> hosts) {
    const auto feature = attach::feature_of(result.model, id); // shared: it outlives the changes below
    const auto joint = feature->params.find("joint");
    const bool cuts = param(*feature, "as") == "footprint" && joint != feature->params.end();
    const auto had = footprints_of(result.model, id);
    if (!hosts) {
        hosts.emplace();
        for (const auto &[footprint, body] : had)
            hosts->push_back(body);
        if (hosts->empty() && cuts)
            hosts->push_back(text(joint->second, "body"));
    }
    if (!cuts)
        hosts->clear();
    for (const auto &[footprint, body] : had)
        if (std::find(hosts->begin(), hosts->end(), body) == hosts->end()) {
            auto outcome = deleted(result.model, footprint);
            result.model = std::move(std::get<Applied>(outcome).model);
        }
    for (const auto &body : *hosts) {
        if (std::any_of(had.begin(), had.end(), [&](const auto &one) { return one.second == body; }))
            continue;
        const auto *in = attach::part_of(result.model, body);
        if (!in)
            return project_commands::unknown("bodies", body);
        const auto number = next_number(result.model, "footprint");
        Feature footprint{"footprint-" + number, "footprint", free_name(result.model, "Footprint · " + feature->name),
                          json::Object{{"of", {id}}, {"body", {body}}}};
        append(result, project_commands::place(result.model.parts, in->id), std::move(footprint));
    }
    return std::nullopt;
}

/** The bodies of `args.bodies`; nothing when it is not given. */
std::optional<std::vector<std::string>> hosts_of(const json::Value &args) {
    const auto *bodies = args.member("bodies");
    if (!bodies)
        return std::nullopt;
    std::vector<std::string> hosts;
    for (const auto &one : *bodies->as<json::Array>())
        hosts.push_back(*one.as<std::string>());
    return hosts;
}

/** Takes from a part whether it is bought and what process it has: a body of it starts with that one (R-LIB-014 C4). */
void take_making(Feature &feature, const library::Part &part) {
    feature.params.insert_or_assign("bought", json::Value{part.bought});
    feature.params.erase("process");
    if (!part.bought && !part.process.empty())
        feature.params.insert_or_assign("process", json::Value{part.process});
}

/** Inserts a library part: keeps its file and adds its step, and its footprints, as one step of undo (R-LIB-004 C1, C4). */
Outcome insert_part(const Model &before, const json::Value &args) {
    auto read = library::read_part(text(args, "file"), library::Origin::project);
    if (const auto *refusal = std::get_if<Refusal>(&read))
        return Refusal{"`args.file` is not a library part: " + refusal->reason};
    const auto part = std::get<library::Part>(std::move(read));
    const auto size = optional_text(args, "size", std::string(library::shown_size(part)));
    if (auto wrong = not_a_size(part, size))
        return *wrong;
    const auto as = optional_text(args, "as", library::preset_mode(part));
    if (auto wrong = not_a_mode(part, as))
        return *wrong;
    Applied result{before, part.name};
    auto &model = result.model;
    library::keep(model, part);
    std::string into;
    if (const auto *joint = args.member("joint")) {
        const auto *in = attach::part_of(model, text(*joint, "body"));
        if (!in)
            return project_commands::unknown("joint.body", text(*joint, "body"));
        into = in->id;
    } else if (args.member("into")) {
        into = text(args, "into");
        if (project_commands::place(model.parts, into) == model.parts.size())
            return project_commands::unknown("into", into);
    } else { // on an empty ground plane: a part of its own (R-LIB-005 TC-2)
        into = "part-" + next_number(model, "part");
        model.parts.push_back(std::make_shared<const Part>(Part{into, project_commands::PartNames(before).take(part.name), {}}));
    }
    const auto number = next_number(model, "library_part");
    Feature feature{"library_part-" + number, "library_part", free_name(model, part.name),
                    json::Object{{"part", {part.id}},
                                 {"size", {size}},
                                 {"as", {as}},
                                 {"at", {json::Array{{1.0}, {0.0}, {0.0}, {0.0}, {1.0}, {0.0}, {0.0}, {0.0}, {1.0}, {0.0}, {0.0}, {0.0}}}}}};
    take_making(feature, part);
    if (auto wrong = take_place(model, feature, args))
        return *wrong;
    if (auto wrong = take_settings(model, into, part, size, feature, args.member("settings")))
        return *wrong;
    const auto id = feature.id;
    result.name = feature.name;
    append(result, project_commands::place(model.parts, into), std::move(feature));
    if (auto wrong = settle_footprints(result, id, hosts_of(args)))
        return *wrong;
    if (!footprints_of(result.model, id).empty()) // one step "Footprint · <part>" (R-LIB-006 C1)
        result.name = "Footprint · " + result.name;
    return result;
}

/** Changes the mode, size, settings, place, joint or hosts of an inserted part, and its footprints with them (R-LIB-004 C3, C5). */
Outcome edit_part(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    if (auto wrong = not_of_type(before, id, "library_part", "a library part"))
        return *wrong;
    const auto found = attach::feature_of(before, id);
    if (!found)
        return project_commands::unknown("feature", id);
    const auto part = kept_part(before, *found);
    if (!part)
        return Refusal{"The project does not keep the file of " + param(*found, "part") + "."};
    const auto size = optional_text(args, "size", param(*found, "size"));
    if (auto wrong = not_a_size(*part, size))
        return *wrong;
    if (const auto *as = args.member("as"))
        if (auto wrong = not_a_mode(*part, *as->as<std::string>()))
            return *wrong;
    std::optional<Refusal> refused;
    auto outcome = with_feature(before, id, [&](Applied &result, auto &features, std::size_t i) {
        project_commands::replace(features[i], [&](Feature &feature) {
            feature.params.insert_or_assign("size", json::Value{size});
            if (const auto *as = args.member("as"))
                feature.params.insert_or_assign("as", *as);
            refused = take_place(result.model, feature, args);
            if (!refused)
                refused = take_settings(result.model, part_id_of(before, id), *part, size, feature, args.member("settings"));
        });
    });
    if (refused)
        return *refused;
    auto &result = std::get<Applied>(outcome);
    if (auto wrong = settle_footprints(result, id, hosts_of(args)))
        return *wrong;
    return outcome;
}

/**
 * Takes a newer version of a part in place of the copy that the project keeps (R-LIB-007 C6), as one step of undo; every size
 * that the project uses must still be one of the part.
 */
Outcome update_part(const Model &before, const json::Value &args) {
    auto read = library::read_part(text(args, "file"), library::Origin::project);
    if (const auto *refusal = std::get_if<Refusal>(&read))
        return Refusal{"`args.file` is not a library part: " + refusal->reason};
    const auto part = std::get<library::Part>(std::move(read));
    if (!before.library.contains(part.id))
        return Refusal{"The project does not use " + part.name + "."};
    const auto is_of_part = [&](const auto &feature) { return feature->type == "library_part" && param(*feature, "part") == part.id; };
    for (const auto &in : before.parts)
        for (const auto &feature : in->features)
            if (is_of_part(feature))
                if (auto wrong = not_a_size(part, param(*feature, "size")))
                    return Refusal{"Version " + part.version + " cannot take the place of the one used: " + wrong->reason};
    Applied result{before, "Update " + part.name + " to version " + part.version};
    library::keep(result.model, part);
    for (auto &in : result.model.parts)
        if (std::any_of(in->features.begin(), in->features.end(), is_of_part))
            project_commands::replace(in, [&](Part &changed) {
                for (auto &feature : changed.features)
                    if (is_of_part(feature))
                        project_commands::replace(feature, [&](Feature &one) { take_making(one, part); });
            });
    return result;
}

/** The process of a part that is not bought, unless the member chose another one for its body. */
std::string own_process(const Model &model, const Feature &feature) {
    const auto process = param(feature, "process");
    return process.empty() ? std::string(print::default_process(model)) : process;
}

/** The length that a part is cut to, in mm; nothing for a part that is not cut to length. */
std::optional<double> cut_length(const library::Part &part, const std::string &size, const library::Settings &settings) {
    const auto values = library::values_of(part, size, settings);
    const auto *worked_out = std::get_if<std::map<std::string, double, std::less<>>>(&values);
    if (part.process != "cut" || !worked_out || !worked_out->contains("length"))
        return std::nullopt;
    return worked_out->find("length")->second;
}

json::Value read_inserted_parts(const Session &session, const json::Value & /*args*/) { return inserted_parts(*session.document().snapshot()); }

json::Value read_parts_list(const Session &session, const json::Value & /*args*/) { return parts_list(*session.document().snapshot()); }

} // namespace

std::vector<Command> commands() { return {{"insert_part", &insert_part}, {"edit_part", &edit_part}, {"update_part", &update_part}}; }

std::vector<NamedView> views() {
    return {{"inserted_parts", &read_inserted_parts}, {"parts_list", &read_parts_list}, {"part_matches", &read_part_matches, true}, template_view(),
            machine_view()};
}

json::Value inserted_parts(const Model &model) {
    struct Kept {
        std::string version;
        bool machine = false;
    };
    std::map<std::string, Kept, std::less<>> copies; // that the project keeps, by part
    json::Array list;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->type != "library_part")
                continue;
            json::Object one{{"feature", {feature->id}}, {"name", {feature->name}}, {"in", {part->id}}};
            for (const char *name : {"part", "size", "as", "bought", "process", "at", "move", "joint"})
                if (const auto found = feature->params.find(name); found != feature->params.end())
                    one.emplace(name, found->second);
            const auto id = param(*feature, "part");
            if (!copies.contains(id)) {
                const auto kept = kept_part(model, *feature);
                copies.emplace(id, kept ? Kept{kept->version, kept->machine.has_value()} : Kept{});
            }
            const auto &copy = copies.find(id)->second;
            if (!copy.version.empty())
                one.emplace("version", json::Value{copy.version});
            if (copy.machine)
                one.emplace("machine", json::Value{true});
            json::Object settings;
            for (const auto &[field, formula] : feature->formulas)
                if (field.starts_with(SETTING))
                    settings.emplace(field.substr(SETTING.size()), json::Value{params::formula_text(formula)});
            json::Array footprints;
            for (const auto &[footprint, body] : footprints_of(model, feature->id))
                footprints.push_back({json::Object{{"feature", {footprint}}, {"body", {body}}}});
            one.emplace("settings", json::Value{std::move(settings)});
            one.emplace("footprints", json::Value{std::move(footprints)});
            list.push_back({std::move(one)});
        }
    return {json::Object{{"parts", {std::move(list)}}}};
}

json::Value parts_list(const Model &model) {
    std::map<std::tuple<std::string, std::string, std::map<std::string, double>, std::string>, json::Object> rows; // in this order
    const auto plan = eval::plan_of(model);
    for (const auto &body : plan.bodies) {
        const auto *origin = eval::model_footprints::origin_of(plan, body);
        const auto feature = origin ? attach::feature_of(model, origin->id) : nullptr;
        const auto copies = feature ? eval::model_footprints::copies_in(plan, body) : 0;
        if (copies == 0 || param(*feature, "as") == "reference")
            continue;
        std::map<std::string, double> settings;
        for (const auto &[name, value] : origin->steps.front().values)
            if (name.starts_with(SETTING))
                settings.emplace(name, value);
        const bool bought = feature->params.contains("bought") && *feature->params.at("bought").as<bool>();
        const auto process = bought                               ? "bought"
                             : param(*feature, "as") == "footprint" ? own_process(model, *feature)
                                                                     : print::process_of(model, body);
        auto &row = rows[{param(*feature, "part"), param(*feature, "size"), settings, process}];
        if (row.empty()) {
            const auto kept = kept_part(model, *feature);
            const auto part = param(*feature, "part"), size = param(*feature, "size");
            const auto name = kept ? (kept->bom.empty() ? kept->name : kept->bom) : part;
            row = {{"part", {part}}, {"size", {size}}, {"name", {name}}, {"bought", {bought}}, {"process", {process}}, {"count", {0.0}}};
            if (const auto length = kept ? cut_length(*kept, size, eval::model_library::settings_of(origin->steps.front())) : std::nullopt)
                row.emplace("length", *length);
        }
        row["count"] = json::Value{*row["count"].as<double>() + static_cast<double>(copies)};
    }
    json::Array list;
    for (auto &[key, row] : rows)
        list.push_back({std::move(row)});
    return {json::Object{{"rows", {std::move(list)}}}};
}

} // namespace core::library_commands
