#include "core/library/insert_commands.h"

#include "core/command_support.h"
#include "core/eval/model_footprints.h"
#include "core/eval/model_library.h"
#include "core/eval/model_steps.h"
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
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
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

/** Whether a `footprint` is what holds a part as well as what it cuts (R-ASM-007). */
bool is_mount(const Feature &feature) { return feature.type == "footprint" && feature.params.contains("mount"); }

/** A text argument; `otherwise` when it is not given. */
std::string optional_text(const json::Value &args, const char *name, std::string otherwise) {
    const auto *given = args.member(name);
    const auto *text = given ? given->as<std::string>() : nullptr;
    return text ? *text : std::move(otherwise);
}

/** A library part by its ID, from the copy that the project keeps. */
std::optional<library::Part> kept_part(const Model &model, const std::string &id) {
    const auto kept = model.library.find(id);
    if (kept == model.library.end() || !kept->second)
        return std::nullopt;
    auto read = library::read_part(*kept->second, library::Origin::project);
    if (auto *part = std::get_if<library::Part>(&read))
        return std::move(*part);
    return std::nullopt;
}

/** The library part that a step `library_part` uses. */
std::optional<library::Part> kept_part(const Model &model, const Feature &feature) { return kept_part(model, param(feature, "part")); }

/** Why a size is not one of the part; nothing when it is, or when it is empty for a part without sizes. */
std::optional<Refusal> not_a_size(const library::Part &part, const std::string &size) {
    if ((size.empty() && part.sizes.empty()) || library::find_size(part, size))
        return std::nullopt;
    return Refusal{part.name + " has no size \"" + size + "\"."};
}

/** Why a part cannot be inserted in a mode: a machine is only ever a reference (R-LIB-012 C1). */
std::optional<Refusal> not_a_mode(const library::Part &part, const std::string &mode) {
    if (mode == "mount" && !part.mount)
        return Refusal{part.name + " has no mount: it can be a Part, a Reference or a Footprint."};
    if (!part.machine || mode == "reference")
        return std::nullopt;
    return Refusal{part.name + " is a machine: it can only be a Reference, which is not in the parts list and not exported."};
}

} // namespace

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

/** What a library part cuts into a body, or cuts and adds as its mount. */
struct OfPart {
    std::string id, body;
    bool mount = false;
    bool own_place = false; ///< Of a part that was placed in Assembly (R-ASM-006 C5).
};

/** The footprints and mounts of a library part. */
std::vector<OfPart> footprints_of(const Model &model, const std::string &id) {
    std::vector<OfPart> found;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type == "footprint" && param(*feature, "of") == id)
                found.push_back({feature->id, param(*feature, "body"), is_mount(*feature), feature->params.contains("joint")});
    return found;
}

/** The name of what a part cuts into a body, or of what holds it there (R-LIB-006 C1, R-ASM-007 C1). */
std::string footprint_name(const Model &model, const Feature &feature) {
    if (param(feature, "as") == "mount")
        if (const auto part = kept_part(model, feature); part && part->mount)
            return project_commands::free_name(model, part->mount->name);
    return project_commands::free_name(model, "Footprint · " + feature.name);
}

/**
 * Brings the footprints of a library part in line with it (R-LIB-004 C3, R-LIB-006 C1, C6): one in each body of `hosts`, or
 * else in those it cuts already, or else in the body it sits on, when it is a joined Footprint; none when it is not. A mount is
 * only in the body that the part sits on (R-ASM-007 C1). One with a place of its own stays as long as the part cuts at all.
 */
std::optional<Refusal> settle_footprints(Applied &result, const std::string &id, std::optional<std::vector<std::string>> hosts) {
    const auto feature = attach::feature_of(result.model, id); // shared: it outlives the changes below
    const auto joint = feature->params.find("joint");
    const auto as = param(*feature, "as");
    const bool mount = as == "mount", cuts = mount || as == "footprint", joined = joint != feature->params.end();
    const auto had = footprints_of(result.model, id);
    const auto stays = [&](const OfPart &one) { return cuts && one.mount == mount; };
    if (mount)
        hosts.reset();
    if (!hosts) {
        hosts.emplace();
        if (!mount)
            for (const auto &one : had)
                if (!one.own_place)
                    hosts->push_back(one.body);
        if (hosts->empty() && joined)
            hosts->push_back(text(joint->second, "body"));
    }
    if (!cuts || !joined)
        hosts->clear();
    const auto is_host = [&](const std::string &body) { return std::find(hosts->begin(), hosts->end(), body) != hosts->end(); };
    std::vector<std::string> kept;
    for (const auto &one : had) {
        if (stays(one) && (one.own_place || is_host(one.body))) {
            if (!one.own_place)
                kept.push_back(one.body);
            continue;
        }
        if (cuts && one.own_place) { // the other of the two: at the same place in the history
            auto name = footprint_name(result.model, *feature);
            auto &in = result.model.parts[project_commands::place(result.model.parts, attach::part_of(result.model, one.id)->id)];
            project_commands::replace(in, [&](Part &part) {
                project_commands::replace(part.features[project_commands::place(part.features, one.id)], [&](Feature &changed) {
                    changed.name = std::move(name);
                    changed.params.erase("mount");
                    if (mount)
                        changed.params.insert_or_assign("mount", json::Value{true});
                });
            });
            continue;
        }
        result.model = std::move(std::get<Applied>(project_commands::erase_feature(result.model, one.id)).model);
    }
    for (const auto &body : *hosts) {
        if (std::find(kept.begin(), kept.end(), body) != kept.end())
            continue;
        const auto *in = attach::part_of(result.model, body);
        if (!in)
            return project_commands::unknown("bodies", body);
        json::Object params{{"of", {id}}, {"body", {body}}};
        if (mount)
            params.emplace("mount", json::Value{true});
        auto name = footprint_name(result.model, *feature);
        const auto number = next_number(result.model, "footprint");
        append(result, project_commands::place(result.model.parts, in->id),
               Feature{"footprint-" + number, "footprint", std::move(name), std::move(params)});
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

namespace {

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
    Feature feature{"library_part-" + number, "library_part", project_commands::free_name(model, part.name),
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
    if (as == "footprint" && !footprints_of(result.model, id).empty()) // one step "Footprint · <part>" (R-LIB-006 C1)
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

/** The size of a part that an unlinked mirror keeps (R-LIB-015 C5); nothing for any other feature. */
std::optional<std::string> size_kept(const Feature &feature, const std::string &part) {
    const auto kept = feature.params.find("frozenPart");
    const auto *of = kept == feature.params.end() ? nullptr : kept->second.member("part");
    const auto *id = of ? of->as<std::string>() : nullptr;
    const auto *size = kept == feature.params.end() ? nullptr : kept->second.member("size");
    return id && *id == part && size && size->as<std::string>() ? std::optional(*size->as<std::string>()) : std::nullopt;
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
            if (const auto size = is_of_part(feature) ? std::optional(param(*feature, "size")) : size_kept(*feature, part.id))
                if (auto wrong = not_a_size(part, *size))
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

using Values = std::map<std::string, double, std::less<>>;

/** Whether two values are the same to a member who buys or cuts a part, in mm or degrees. */
bool same_value(double one, double other) {
    constexpr double SAME = 0.01;
    return std::abs(one - other) < SAME;
}

/** A line of the parts list. */
struct Line {
    std::string part, size, process;
    library::Settings given;       ///< The settings of the first part on the line, as worked out.
    std::optional<Values> shaping; ///< What the settings that shape the part are worth; nothing when that cannot be worked out.
    std::string name;
    json::Object changed;          ///< Those of `given` that shape the part and are not as its size has them.
    std::optional<double> length;  ///< That it is cut to, in mm.
    double count = 0;
};

/** Whether two parts are bought or cut alike, so that they are counted on one line (R-LIB-015 C6). */
bool alike(const Line &one, const Line &other) {
    if (std::tie(one.part, one.size, one.process) != std::tie(other.part, other.size, other.process))
        return false;
    if (!one.shaping || !other.shaping)
        return one.given == other.given;
    return std::equal(one.shaping->begin(), one.shaping->end(), other.shaping->begin(), other.shaping->end(),
                      [](const auto &a, const auto &b) { return a.first == b.first && same_value(a.second, b.second); });
}

/** The line of a part with these settings, none counted yet. */
Line line_of(const Model &model, const std::string &part, const std::string &size, const std::string &process, const library::Settings &given) {
    Line line;
    line.part = part;
    line.size = size;
    line.process = process;
    line.given = given;
    const auto kept = kept_part(model, part);
    line.name = kept ? (kept->bom.empty() ? kept->name : kept->bom) : part;
    if (!kept)
        return line;
    const auto worked_out = library::shape_values_of(*kept, size, given);
    const auto *values = std::get_if<Values>(&worked_out);
    if (!values)
        return line;
    line.shaping = *values;
    if (const auto length = values->find("length"); kept->process == "cut" && length != values->end())
        line.length = length->second;
    if (given.empty())
        return line;
    const auto of_size = library::shape_values_of(*kept, size);
    const auto usual = std::holds_alternative<Values>(of_size) ? std::get<Values>(of_size) : Values();
    for (const auto &[name, value] : *values) {
        const auto before = usual.find(name);
        if (given.contains(name) && (before == usual.end() || !same_value(before->second, value)))
            line.changed.emplace(name, value);
    }
    return line;
}

json::Value read_inserted_parts(const Session &session, const json::Value & /*args*/) { return inserted_parts(*session.document().snapshot()); }

json::Value read_parts_list(const Session &session, const json::Value & /*args*/) { return parts_list(*session.document().snapshot()); }

} // namespace

void cut_into(Applied &result, const std::string &id, const std::string &body, const json::Value &at, const json::Value &joint) {
    const auto feature = attach::feature_of(result.model, id);
    const auto *in = attach::part_of(result.model, body);
    const auto as = feature ? param(*feature, "as") : std::string();
    if (!in || (as != "footprint" && as != "mount"))
        return;
    json::Object params{{"of", {id}}, {"body", {body}}, {"at", at}, {"joint", joint}};
    if (as == "mount")
        params.emplace("mount", json::Value{true});
    for (const auto &one : in->features)
        if (one->type == "footprint" && json::write(json::Value{one->params}) == json::write(json::Value{params}))
            return;
    auto name = footprint_name(result.model, *feature);
    const auto number = next_number(result.model, "footprint");
    append(result, project_commands::place(result.model.parts, in->id), Feature{"footprint-" + number, "footprint", std::move(name), std::move(params)});
}

std::vector<Command> commands() {
    auto all = shape_commands();
    all.insert(all.end(), {{"insert_part", &insert_part}, {"edit_part", &edit_part}, {"update_part", &update_part}});
    return all;
}

std::vector<NamedView> views() {
    return {{"inserted_parts", &read_inserted_parts}, {"parts_list", &read_parts_list}, {"part_matches", &read_part_matches, true}, template_view(),
            machine_view(), shapes_view()};
}

json::Value inserted_parts(const Model &model) {
    struct Kept {
        std::string version;
        bool machine = false, mount = false;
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
                copies.emplace(id, kept ? Kept{kept->version, kept->machine.has_value(), kept->mount.has_value()} : Kept{});
            }
            const auto &copy = copies.find(id)->second;
            if (!copy.version.empty())
                one.emplace("version", json::Value{copy.version});
            if (copy.machine)
                one.emplace("machine", json::Value{true});
            if (copy.mount)
                one.emplace("mount", json::Value{true});
            json::Object settings;
            for (const auto &[field, formula] : feature->formulas)
                if (field.starts_with(SETTING))
                    settings.emplace(field.substr(SETTING.size()), json::Value{params::formula_text(formula)});
            json::Array footprints;
            for (const auto &own : footprints_of(model, feature->id))
                footprints.push_back({json::Object{{"feature", {own.id}}, {"body", {own.body}}}});
            one.emplace("settings", json::Value{std::move(settings)});
            one.emplace("footprints", json::Value{std::move(footprints)});
            list.push_back({std::move(one)});
        }
    return {json::Object{{"parts", {std::move(list)}}}};
}

json::Value parts_list(const Model &model) {
    std::vector<Line> lines;
    std::map<std::tuple<std::string, std::string, std::string, library::Settings>, std::size_t> seen; // the line of each, worked out once
    const auto plan = eval::plan_of(model);
    for (const auto &body : plan.bodies) {
        const auto *origin = eval::model_footprints::origin_of(plan, body);
        const auto copies = origin ? eval::model_footprints::copies_in(plan, body) : 0;
        if (copies == 0)
            continue;
        const auto of = [&](const char *name) { return eval::model_steps::reference(origin->steps.front(), name); };
        const auto part = of("part"), size = of("size"), made = of("process").empty() ? std::string(print::default_process(model)) : of("process");
        const auto process = of("as") != "footprint" ? print::process_of(model, plan, body) : of("bought") == "yes" ? "bought" : made;
        if (!print::counts(process, print::Output::parts_list))
            continue;
        const auto given = eval::model_library::settings_of(origin->steps.front());
        const auto [known, is_new] = seen.try_emplace({part, size, process, given}, 0);
        if (is_new) {
            auto line = line_of(model, part, size, process, given);
            const auto same = std::find_if(lines.begin(), lines.end(), [&](const Line &one) { return alike(one, line); });
            known->second = static_cast<std::size_t>(same - lines.begin());
            if (same == lines.end())
                lines.push_back(std::move(line));
        }
        lines[known->second].count += static_cast<double>(copies);
    }
    std::stable_sort(lines.begin(), lines.end(), [](const Line &one, const Line &other) {
        return std::tie(one.part, one.size, one.shaping, one.process) < std::tie(other.part, other.size, other.shaping, other.process);
    });
    json::Array list;
    for (auto &line : lines) {
        json::Object row{{"part", {line.part}}, {"size", {line.size}}, {"name", {line.name}}, {"bought", {line.process == "bought"}},
                         {"process", {line.process}}, {"count", {line.count}}};
        if (line.length)
            row.emplace("length", *line.length);
        if (!line.changed.empty())
            row.emplace("settings", json::Value{std::move(line.changed)});
        list.push_back({std::move(row)});
    }
    return {json::Object{{"rows", {std::move(list)}}}};
}

} // namespace core::library_commands
