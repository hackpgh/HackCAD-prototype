#include "core/model.h"

#include "core/assembly/instances.h"
#include "core/assembly/mate.h"
#include "core/assembly/placing.h"
#include "core/assembly/motion_link.h"
#include "core/assembly/motion_study.h"
#include "core/cam/job.h"
#include "core/electronics/linked.h"
#include "core/electronics/schematic_kept.h"
#include "core/exchange/import_commands.h"
#include "core/params/names.h"
#include "core/params/parameters.h"
#include "core/schema.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core {
namespace {

/** An entity and the part or feature it stands for. */
struct Item {
    Entity entity;
    const Part *part = nullptr;
    const Feature *feature = nullptr;
};

/** All parts and features, each part before its features. */
std::vector<Item> items(const Model &model) {
    std::vector<Item> result;
    for (const auto &part : model.parts) {
        result.push_back({{"part", part->id}, part.get(), nullptr});
        for (const auto &feature : part->features)
            result.push_back({{"feature", feature->id}, nullptr, feature.get()});
    }
    return result;
}

/** The text in a member that the schema has already checked. */
const std::string &text(const json::Value &value, std::string_view name) {
    return *value.member(name)->as<std::string>();
}

/** Whether an ID is the sort of thing with a number that was given out. */
bool was_given(const std::string &id, const std::string &sort, const Model &model) {
    const auto last = model.last_numbers.find(sort);
    const auto number = id.starts_with(sort + "-") ? id.substr(sort.size() + 1) : "";
    if (last == model.last_numbers.end() || number.empty() || number.size() > 10 || number.front() == '0' ||
        number.find_first_not_of("0123456789") != std::string::npos)
        return false;
    return std::stoull(number) <= last->second;
}

/** An object of the fields that are known, and those that were kept. */
json::Value with(const json::Object &unknown, json::Object known) {
    known.insert(unknown.begin(), unknown.end());
    return {std::move(known)};
}

/** The fields of an object that are not among the known ones. */
json::Object without(const json::Value &value, std::initializer_list<std::string_view> known) {
    auto result = *value.as<json::Object>();
    for (const auto &name : known)
        if (const auto found = result.find(name); found != result.end())
            result.erase(found);
    return result;
}

/** Reads a parameter that the schema has checked; refuses one that does not fit those read so far. */
std::optional<Refusal> read_parameter(const json::Value &value, Model &model, std::set<std::string> &seen) {
    Parameter parameter{text(value, "id"), text(value, "name"), text(value, "formula"),
                        *params::kind_named(text(value, "kind")), text(value, "typed") == "mm" ? Units::mm : Units::inch_fractions,
                        text(value, "scope"), value.member("group") ? text(value, "group") : std::string()};
    parameter.unknown = without(value, {"id", "name", "formula", "kind", "typed", "scope", "group", "exposed", "last"});
    if (const auto *exposed = value.member("exposed"))
        parameter.exposed = *exposed->as<bool>();
    if (const auto *last = value.member("last"))
        parameter.last = params::Quantity{parameter.kind, *last->as<double>(), params::unit_of(parameter.typed)};
    if (!was_given(parameter.id, "parameter", model) || !seen.insert(parameter.id).second)
        return Refusal{"`id` of a parameter is used twice or does not fit `lastNumbers`: " + parameter.id};
    if (auto problem = params::name_problem(parameter.name))
        return Refusal{"The parameter " + parameter.id + " has a name that cannot be used: " + *problem};
    const bool in_project = parameter.scope == params::PROJECT;
    if (in_project ? parameter.exposed : !params::part_of(model, parameter.scope))
        return Refusal{"`scope` of the parameter " + parameter.id + " names no part: " + parameter.scope};
    if (params::named(model, parameter.name, true, parameter.scope))
        return Refusal{"Two parameters are called " + parameter.name};
    model.parameters.push_back(std::make_shared<const Parameter>(std::move(parameter)));
    return std::nullopt;
}

/** The shapes that a feature needs, by their hashes: what was imported and deleted is not saved again. */
std::set<std::string> shapes_used(const Model &model) {
    static const std::set<std::string, std::less<>> KEEPS_A_SHAPE{"import", "artwork", "inlay", "milled_board", "carved_relief"};
    std::set<std::string> used;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (const auto data = KEEPS_A_SHAPE.contains(feature->type) ? feature->params.find("data") : feature->params.end();
                data != feature->params.end())
                if (const auto *hash = data->second.as<std::string>())
                    used.insert(*hash);
    for (const auto &part : model.parts) // a board that was traced on a photo that the member keeps (R-ELEC-039)
        for (const auto &feature : part->features)
            if (const auto photo = feature->type == "reference_board" ? feature->params.find("photo") : feature->params.end(); photo != feature->params.end())
                used.insert(text(photo->second, "data"));
    for (const auto &layout : model.layouts)
        if (layout->board.link)
            for (const auto &part : layout->board.link->parts)
                if (!part.shape.empty())
                    used.insert(part.shape);
    return used;
}

/** Reads the machining jobs; refuses an ID of a job, a setup or an operation that is there twice or was never given out. */
std::optional<Refusal> read_jobs(const json::Value &document, Model &model, std::set<std::string> &seen) {
    const auto *jobs = document.member("jobs");
    if (!jobs)
        return {};
    std::optional<Refusal> refused;
    const auto take = [&](const std::string &id, const std::string &sort) {
        if (!refused && (!was_given(id, sort, model) || !seen.insert(id).second))
            refused = Refusal{"`id` of a machining " + sort + " is used twice or does not fit `lastNumbers`: " + id};
    };
    for (const auto &value : *jobs->as<json::Array>()) {
        auto job = cam::job_of(value);
        take(job.id, "job");
        if (job.setups.empty()) // R-CAM-001 C1
            return Refusal{"A machining job has no setup: " + job.id};
        for (const auto &setup : job.setups) {
            take(setup.id, "setup");
            for (const auto &operation : setup.operations)
                take(operation.id, "operation");
        }
        model.jobs.push_back(std::make_shared<const cam::Job>(std::move(job)));
    }
    return refused;
}

/** Reads the netlist and the layouts (A-ELEC-1 K1), which files from older HackCADs do not have. */
std::optional<Refusal> read_circuit(const json::Value &document, Model &model, std::set<std::string> &seen) {
    if (const auto *value = document.member("netlist")) {
        auto read = electronics::netlist_of(*value);
        if (const auto *refused = std::get_if<Refusal>(&read))
            return *refused;
        auto &netlist = std::get<electronics::Netlist>(read);
        if (!was_given(netlist.id, "netlist", model) || !seen.insert(netlist.id).second)
            return Refusal{"`id` of the netlist is used twice or does not fit `lastNumbers`: " + netlist.id};
        for (const auto &net : netlist.nets)
            if (!was_given(net.id, "net", model) || !seen.insert(net.id).second)
                return Refusal{"`id` of a net is used twice or does not fit `lastNumbers`: " + net.id};
        model.netlist = std::make_shared<const electronics::Netlist>(std::move(netlist));
    }
    if (const auto *value = document.member("schematic"))
        model.schematic = std::make_shared<const electronics::KeptSchematic>(electronics::kept_schematic_of(*value));
    const auto *layouts = document.member("layouts");
    if (layouts && layouts->as<json::Array>()->size() > electronics::MOST_LAYOUTS)
        return Refusal{"The file has more than " + std::to_string(electronics::MOST_LAYOUTS) + " layouts."};
    if (layouts)
        for (const auto &value : *layouts->as<json::Array>()) {
            auto read = electronics::layout_of(value);
            if (const auto *refused = std::get_if<Refusal>(&read))
                return *refused;
            auto &layout = std::get<electronics::Layout>(read);
            if (!was_given(layout.id, "layout", model) || !seen.insert(layout.id).second)
                return Refusal{"`id` of a layout is used twice or does not fit `lastNumbers`: " + layout.id};
            if (!model.netlist || layout.netlist != model.netlist->id)
                return Refusal{"The layout " + layout.id + " names a netlist the project does not have: " + layout.netlist};
            model.layouts.push_back(std::make_shared<const electronics::Layout>(std::move(layout)));
        }
    return std::nullopt;
}

/** Reads the placed parts and the sub-assemblies (M-ASM-1), which files from older HackCADs do not have. */
std::optional<Refusal> read_assembly(const json::Value &document, Model &model, std::set<std::string> &seen) {
    if (const auto *groups = document.member("assemblies"))
        for (const auto &value : *groups->as<json::Array>()) {
            auto group = assembly::sub_assembly_of(value);
            if (!was_given(group.id, "assembly", model) || !seen.insert(group.id).second)
                return Refusal{"`id` of a sub-assembly is used twice or does not fit `lastNumbers`: " + group.id};
            model.assemblies.push_back(std::make_shared<const assembly::SubAssembly>(std::move(group)));
        }
    if (const auto *instances = document.member("instances"))
        for (const auto &value : *instances->as<json::Array>()) {
            auto one = assembly::instance_of(value);
            if (!was_given(one.id, "inst", model) || !seen.insert(one.id).second)
                return Refusal{"`id` of an instance is used twice or does not fit `lastNumbers`: " + one.id};
            if (const auto wrong = exchange::not_a_place(*value.member("at")))
                return Refusal{one.id + ": " + wrong->reason};
            model.instances.push_back(std::make_shared<const assembly::Instance>(std::move(one)));
        }
    if (const auto *mates = document.member("mates"))
        for (const auto &value : *mates->as<json::Array>()) {
            auto one = assembly::mate_of(value);
            if (!was_given(one.id, "mate", model) || !seen.insert(one.id).second)
                return Refusal{"`id` of a joint of the assembly is used twice or does not fit `lastNumbers`: " + one.id};
            for (const auto *place : {value.member("still")->member("frame"), value.member("moving")->member("frame"), value.member("offset")})
                if (const auto wrong = place ? exchange::not_a_place(*place) : std::nullopt)
                    return Refusal{one.id + ": " + wrong->reason};
            model.mates.push_back(std::make_shared<const assembly::Mate>(std::move(one)));
        }
    if (const auto *placings = document.member("placings"))
        for (const auto &value : *placings->as<json::Array>()) {
            auto one = assembly::placing_of(value);
            if (!was_given(one.id, "placing", model) || !seen.insert(one.id).second)
                return Refusal{"`id` of a constraint of the assembly is used twice or does not fit `lastNumbers`: " + one.id};
            std::vector<const json::Value *> places{value.member("plane")};
            for (const auto &end : *value.member("ends")->as<json::Array>())
                places.insert(places.end(), {end.member("frame"), end.member("seat")});
            for (const auto *place : places)
                if (const auto wrong = place ? exchange::not_a_place(*place) : std::nullopt)
                    return Refusal{one.id + ": " + wrong->reason};
            if (one.ends.size() < assembly::fewest_ends(one.kind) || (one.kind != assembly::Holds::spacing && one.ends.size() > assembly::fewest_ends(one.kind)))
                return Refusal{one.id + ": the number of its `ends` does not fit its `kind`."};
            model.placings.push_back(std::make_shared<const assembly::Placing>(std::move(one)));
        }
    if (const auto *links = document.member("links"))
        for (const auto &value : *links->as<json::Array>()) {
            auto one = assembly::motion_link_of(value);
            if (!was_given(one.id, "link", model) || !seen.insert(one.id).second)
                return Refusal{"`id` of a link between joints is used twice or does not fit `lastNumbers`: " + one.id};
            model.links.push_back(std::make_shared<const assembly::MotionLink>(std::move(one)));
        }
    if (const auto *drives = document.member("drives"))
        for (const auto &value : *drives->as<json::Array>()) {
            auto one = assembly::motor_drive_of(value);
            if (!was_given(one.id, "drive", model) || !seen.insert(one.id).second)
                return Refusal{"`id` of a motor drive is used twice or does not fit `lastNumbers`: " + one.id};
            model.drives.push_back(std::make_shared<const assembly::MotorDrive>(std::move(one)));
        }
    if (const auto *studies = document.member("studies"))
        for (const auto &value : *studies->as<json::Array>()) {
            auto one = assembly::motion_study_of(value);
            if (!was_given(one.id, "study", model) || !seen.insert(one.id).second)
                return Refusal{"`id` of a motion study is used twice or does not fit `lastNumbers`: " + one.id};
            model.studies.push_back(std::make_shared<const assembly::MotionStudy>(std::move(one)));
        }
    return assembly::wrong_in(model);
}

/** The items of a list as JSON. */
template <typename T> json::Value written(const std::vector<std::shared_ptr<const T>> &list) {
    json::Array all;
    for (const auto &item : list)
        all.push_back(to_json(*item));
    return {std::move(all)};
}

/** Adds the items of a list (parameters, sheets) that were added, replaced or removed, as entities of a kind. */
template <typename T>
void compare_list(const std::vector<std::shared_ptr<const T>> &before, const std::vector<std::shared_ptr<const T>> &after,
                  const char *kind, Changes &result) {
    std::map<std::string, const T *, std::less<>> old;
    for (const auto &item : before)
        old.emplace(item->id, item.get());
    for (const auto &item : after) {
        const auto found = old.find(item->id);
        if (found == old.end())
            result.added.push_back({kind, item->id});
        else if (found->second != item.get())
            result.changed.push_back({kind, item->id});
        if (found != old.end())
            old.erase(found);
    }
    for (const auto &item : before)
        if (old.contains(item->id))
            result.removed.push_back({kind, item->id});
}

} // namespace

Changes compare(const Model &before, const Model &after) {
    std::map<std::string, Item, std::less<>> old;
    for (auto &item : items(before))
        old.emplace(item.entity.id, item);
    Changes result;
    for (const auto &item : items(after)) {
        const auto found = old.find(item.entity.id);
        if (found == old.end()) {
            result.added.push_back(item.entity);
            continue;
        }
        if (item.part ? (item.part->name != found->second.part->name || item.part->stock != found->second.part->stock ||
                         item.part->marker != found->second.part->marker ||
                         item.part->weight != found->second.part->weight) : item.feature != found->second.feature)
            result.changed.push_back(item.entity);
        old.erase(found);
    }
    for (const auto &item : items(before))
        if (old.contains(item.entity.id))
            result.removed.push_back(item.entity);
    compare_list(before.parameters, after.parameters, "parameter", result);
    if (before.units != after.units)
        result.changed.push_back({"setting", "units"});
    if (before.type != after.type || before.based_on != after.based_on)
        result.changed.push_back({"setting", "type"});
    if (before.tool_sets != after.tool_sets)
        result.changed.push_back({"setting", "toolSets"});
    if (before.printer != after.printer)
        result.changed.push_back({"setting", "printer"});
    if (before.machine != after.machine)
        result.changed.push_back({"setting", "machine"});
    if (before.print != after.print)
        result.changed.push_back({"setting", "print"});
    if (before.stock != after.stock)
        result.changed.push_back({"setting", "stock"});
    if (before.next_stock != after.next_stock)
        result.changed.push_back({"setting", "nextStock"});
    if (before.laid_stock != after.laid_stock)
        result.changed.push_back({"setting", "laidStock"});
    if (before.variants != after.variants)
        result.changed.push_back({"setting", "variants"});
    if (before.build_order != after.build_order)
        result.changed.push_back({"setting", "buildOrder"});
    if (before.cut_list != after.cut_list)
        result.changed.push_back({"setting", "cutList"});
    if (before.schematic != after.schematic)
        result.changed.push_back({"setting", "schematic"});
    if (before.plan_set != after.plan_set)
        result.changed.push_back({"setting", "planSet"});
    if (before.face_marks != after.face_marks)
        result.changed.push_back({"setting", "faceMarks"});
    compare_list(before.sheets, after.sheets, "sheet", result);
    compare_list(before.jobs, after.jobs, "job", result);
    if (before.netlist != after.netlist) {
        auto &list = !before.netlist ? result.added : !after.netlist ? result.removed : result.changed;
        list.push_back({"netlist", (after.netlist ? after.netlist : before.netlist)->id});
    }
    compare_list(before.layouts, after.layouts, "layout", result);
    compare_list(before.instances, after.instances, "instance", result);
    compare_list(before.assemblies, after.assemblies, "assembly", result);
    compare_list(before.mates, after.mates, "mate", result);
    compare_list(before.placings, after.placings, "placing", result);
    compare_list(before.links, after.links, "link", result);
    compare_list(before.drives, after.drives, "drive", result);
    compare_list(before.studies, after.studies, "study", result);
    return result;
}

json::Value source_to_json(const Source &source) {
    json::Object values;
    for (const auto &[name, value] : source.values)
        values.emplace(name, json::Value{value});
    return with(source.unknown, {{"id", {source.id}}, {"name", {source.name}}, {"values", {std::move(values)}}});
}

json::Value to_json(const Model &model) {
    json::Object last_numbers;
    for (const auto &[sort, number] : model.last_numbers)
        last_numbers.emplace(sort, json::Value{static_cast<double>(number)});
    json::Array parts;
    for (const auto &part : model.parts) {
        json::Array features;
        for (const auto &feature : part->features) {
            json::Object known{{"id", {feature->id}}, {"type", {feature->type}}, {"name", {feature->name}}, {"params", {feature->params}}};
            if (!feature->formulas.empty())
                known.emplace("formulas", json::Value{feature->formulas});
            if (!feature->tolerances.empty())
                known.emplace("tolerances", json::Value{feature->tolerances});
            if (feature->suppressed)
                known.emplace("suppressed", json::Value{true});
            if (feature->condition)
                known.emplace("condition", json::Value{json::Object{{"parameter", {feature->condition->parameter}},
                                                                    {"value", json::Value{feature->condition->value}}}});
            features.push_back(with(feature->unknown, std::move(known)));
        }
        json::Object known{{"id", {part->id}}, {"name", {part->name}}, {"features", {std::move(features)}}};
        if (part->stock)
            known.emplace("stock", source_to_json(*part->stock));
        if (part->marker)
            known.emplace("historyMarker", json::Value{static_cast<double>(*part->marker)});
        if (part->weight)
            known.emplace("weight", json::Value{*part->weight});
        parts.push_back(with(part->unknown, std::move(known)));
    }
    json::Object known{{"lastNumbers", {std::move(last_numbers)}}, {"parts", {std::move(parts)}}};
    if (!model.parameters.empty()) {
        json::Array parameters;
        for (const auto &parameter : model.parameters) {
            json::Object fields{{"id", {parameter->id}},
                                {"name", {parameter->name}},
                                {"formula", {parameter->formula}},
                                {"kind", {std::string(params::name_of(parameter->kind))}},
                                {"typed", {std::string(parameter->typed == Units::mm ? "mm" : "in")}},
                                {"scope", {parameter->scope}}};
            if (!parameter->group.empty())
                fields.emplace("group", json::Value{parameter->group});
            if (parameter->exposed)
                fields.emplace("exposed", json::Value{true});
            if (parameter->last && std::holds_alternative<params::Problem>(parameter->value))
                fields.emplace("last", json::Value{parameter->last->value});
            parameters.push_back(with(parameter->unknown, std::move(fields)));
        }
        known.emplace("parameters", json::Value{std::move(parameters)});
    }
    if (model.printer)
        known.emplace("printer", source_to_json(*model.printer));
    if (model.machine)
        known.emplace("machine", source_to_json(*model.machine));
    if (model.print)
        known.emplace("print", json::Value{*model.print});
    if (model.stock)
        known.emplace("stock", source_to_json(*model.stock));
    if (model.next_stock)
        known.emplace("nextStock", source_to_json(*model.next_stock));
    if (model.laid_stock)
        known.emplace("laidStock", source_to_json(*model.laid_stock));
    if (model.variants)
        known.emplace("variants", json::Value{*model.variants});
    if (!model.build_order.empty()) {
        json::Array order;
        for (const auto &id : model.build_order)
            order.push_back({id});
        known.emplace("buildOrder", json::Value{std::move(order)});
    }
    if (model.cut_list)
        known.emplace("cutList", json::Value{*model.cut_list});
    if (model.plan_set)
        known.emplace("planSet", json::Value{*model.plan_set});
    if (model.face_marks)
        known.emplace("faceMarks", json::Value{*model.face_marks});
    json::Object geometry;
    for (const auto &hash : shapes_used(model))
        if (const auto kept = model.geometry.find(hash); kept != model.geometry.end())
            geometry.emplace(hash, json::Value{*kept->second});
    if (!geometry.empty())
        known.emplace("geometry", json::Value{std::move(geometry)});
    if (!model.instances.empty())
        known.emplace("instances", written(model.instances));
    if (!model.assemblies.empty())
        known.emplace("assemblies", written(model.assemblies));
    if (!model.mates.empty())
        known.emplace("mates", written(model.mates));
    if (!model.placings.empty())
        known.emplace("placings", written(model.placings));
    if (!model.links.empty())
        known.emplace("links", written(model.links));
    if (!model.drives.empty())
        known.emplace("drives", written(model.drives));
    if (!model.studies.empty())
        known.emplace("studies", written(model.studies));
    if (!model.sheets.empty()) {
        json::Array sheets;
        for (const auto &sheet : model.sheets)
            sheets.push_back(drawing::to_json(*sheet));
        known.emplace("sheets", json::Value{std::move(sheets)});
    }
    if (!model.jobs.empty()) {
        json::Array jobs;
        for (const auto &job : model.jobs)
            jobs.push_back(cam::to_json(*job));
        known.emplace("jobs", json::Value{std::move(jobs)});
    }
    if (model.netlist)
        known.emplace("netlist", electronics::to_json(*model.netlist));
    if (model.schematic)
        known.emplace("schematic", electronics::to_json(*model.schematic));
    if (!model.layouts.empty()) {
        json::Array layouts;
        for (const auto &layout : model.layouts)
            layouts.push_back(electronics::to_json(*layout));
        known.emplace("layouts", json::Value{std::move(layouts)});
    }
    return with(model.unknown, std::move(known));
}

json::Object outline_of(const Model &model) {
    json::Array tool_sets, parts;
    for (const auto &id : model.tool_sets)
        tool_sets.push_back({id});
    for (const auto &part : model.parts) {
        json::Array features;
        for (const auto &feature : part->features)
            features.push_back(
                {json::Object{{"id", {feature->id}}, {"type", {feature->type}}, {"name", {feature->name}}}});
        parts.push_back({json::Object{{"id", {part->id}}, {"name", {part->name}}, {"features", {std::move(features)}}}});
    }
    return {{"toolSets", {std::move(tool_sets)}}, {"parts", {std::move(parts)}}};
}

std::shared_ptr<const Source> read_source(const json::Value &value) {
    Source source{text(value, "id"), text(value, "name"), {}, without(value, {"id", "name", "values"})};
    for (const auto &[name, number] : *value.member("values")->as<json::Object>())
        source.values.emplace(name, *number.as<double>());
    return std::make_shared<const Source>(std::move(source));
}

std::variant<Model, Refusal> from_json(const json::Value &document) {
    if (auto problem = schema::check(document, *schema::definition("document")))
        return Refusal{*problem};

    Model model;
    model.unknown = without(document, {
        "lastNumbers",
        "parts",
        "parameters",
        "printer",
        "machine",
        "print",
        "variants",
        "geometry",
        "sheets",
        "netlist",
        "schematic",
        "layouts",
        "stock",
        "nextStock",
        "laidStock",
        "buildOrder",
        "cutList",
        "planSet",
        "faceMarks",
        "jobs",
        "instances",
        "assemblies",
        "mates",
        "placings",
        "links",
        "drives",
        "studies",
    });
    for (const auto &[sort, number] : *document.member("lastNumbers")->as<json::Object>())
        model.last_numbers.emplace(sort, static_cast<std::uint64_t>(*number.as<double>()));
    if (const auto *printer = document.member("printer"))
        model.printer = read_source(*printer);
    if (const auto *machine = document.member("machine"))
        model.machine = read_source(*machine);
    if (const auto *stock = document.member("stock"))
        model.stock = read_source(*stock);
    if (const auto *stock = document.member("nextStock"))
        model.next_stock = read_source(*stock);
    if (const auto *stock = document.member("laidStock"))
        model.laid_stock = read_source(*stock);
    if (const auto *print = document.member("print"))
        model.print = std::make_shared<const json::Object>(*print->as<json::Object>());
    if (const auto *variants = document.member("variants"))
        model.variants = std::make_shared<const json::Object>(*variants->as<json::Object>());
    if (const auto *order = document.member("buildOrder"))
        for (const auto &id : *order->as<json::Array>())
            model.build_order.push_back(*id.as<std::string>());
    if (const auto *cutting = document.member("cutList"))
        model.cut_list = std::make_shared<const json::Object>(*cutting->as<json::Object>());
    if (const auto *plans = document.member("planSet"))
        model.plan_set = std::make_shared<const json::Object>(*plans->as<json::Object>());
    if (const auto *marks = document.member("faceMarks"))
        model.face_marks = std::make_shared<const json::Array>(*marks->as<json::Array>());
    if (const auto *geometry = document.member("geometry")) // the step that uses one checks it
        for (const auto &[hash, kept] : *geometry->as<json::Object>())
            model.geometry.emplace(hash, std::make_shared<const std::string>(*kept.as<std::string>()));
    std::set<std::string> seen;
    std::size_t place = 0;
    for (const auto &part_value : *document.member("parts")->as<json::Array>()) {
        Part part{text(part_value, "id"), text(part_value, "name"), {}, without(part_value, {"id", "name", "features", "stock", "historyMarker", "weight"})};
        if (const auto *stock = part_value.member("stock"))
            part.stock = read_source(*stock);
        if (const auto *weight = part_value.member("weight"))
            part.weight = std::make_shared<const json::Object>(*weight->as<json::Object>());
        if (!was_given(part.id, "part", model) || !seen.insert(part.id).second)
            return Refusal{"`id` of a part is used twice or does not fit `lastNumbers`: " + part.id};
        for (const auto &value : *part_value.member("features")->as<json::Array>()) {
            Feature feature{text(value, "id"), text(value, "type"), text(value, "name"),
                            *value.member("params")->as<json::Object>(),
                            without(value, {"id", "type", "name", "params", "formulas", "tolerances", "suppressed", "condition"})};
            if (const auto *formulas = value.member("formulas"))
                feature.formulas = *formulas->as<json::Object>();
            if (const auto *tolerances = value.member("tolerances"))
                feature.tolerances = *tolerances->as<json::Object>();
            if (const auto *suppressed = value.member("suppressed"))
                feature.suppressed = *suppressed->as<bool>();
            if (const auto *condition = value.member("condition"))
                feature.condition = Condition{text(*condition, "parameter"), *condition->member("value")->as<bool>()};
            const auto *rule = schema::definition("feature:" + feature.type); // none for a type from a newer HackCAD
            if (rule)
                if (auto problem = schema::check(value, *rule, "parts[" + std::to_string(place) + "]." + feature.id))
                    return Refusal{*problem};
            if ((rule && !was_given(feature.id, feature.type, model)) || !seen.insert(feature.id).second)
                return Refusal{"`id` of a feature is used twice or does not fit `lastNumbers`: " + feature.id};
            part.features.push_back(std::make_shared<const Feature>(std::move(feature)));
        }
        if (const auto *marker = part_value.member("historyMarker")) {
            const auto count = static_cast<std::size_t>(*marker->as<double>());
            if (count >= part.features.size())
                return Refusal{"`historyMarker` of the part " + part.id + " is not below the number of its features."};
            part.marker = count;
        }
        model.parts.push_back(std::make_shared<const Part>(std::move(part)));
        ++place;
    }
    if (const auto *parameters = document.member("parameters")) {
        for (const auto &value : *parameters->as<json::Array>())
            if (auto refused = read_parameter(value, model, seen))
                return *refused;
    }
    if (const auto *sheets = document.member("sheets"))
        for (const auto &value : *sheets->as<json::Array>()) {
            auto sheet = drawing::sheet_of(value);
            if (!was_given(sheet.id, "sheet", model) || !seen.insert(sheet.id).second)
                return Refusal{"`id` of a sheet is used twice or does not fit `lastNumbers`: " + sheet.id};
            model.sheets.push_back(std::make_shared<const drawing::Sheet>(std::move(sheet)));
        }
    if (auto refused = read_jobs(document, model, seen))
        return *refused;
    if (auto refused = read_circuit(document, model, seen))
        return *refused;
    if (auto refused = read_assembly(document, model, seen))
        return *refused;
    params::settle_all(model);
    return model;
}

Display display_of(const Model &model) { return {model.units, model.based_on == "machining"}; }

std::string write(const Model &model) { return json::write_lines(to_json(model)); }

std::variant<Model, Refusal> read(std::string_view source) {
    const auto document = json::parse(source);
    return document ? from_json(*document) : Refusal{"The text is not JSON."};
}

} // namespace core
