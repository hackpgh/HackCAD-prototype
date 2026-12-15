#include "core/commands.h"

#include "core/attach/attachment.h"
#include "core/bodies.h"
#include "core/params/commands.h"
#include "core/schema.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <utility>

namespace core {
namespace {

using Outcome = std::variant<Applied, Refusal>;

/** A text argument; the schema has made sure that it is there. */
const std::string &text(const json::Value &args, std::string_view name) {
    return *args.member(name)->as<std::string>();
}

/** The refusal of an ID that is not in the document. */
Refusal unknown(const std::string &field, const std::string &id) {
    return {"`args." + field + "` names no " + field + " in this document: " + id};
}

/** The place of the part or feature with an ID in a list; the length of the list when there is none. */
template <typename T> std::size_t place(const std::vector<std::shared_ptr<const T>> &list, const std::string &id) {
    const auto found = std::find_if(list.begin(), list.end(), [&](const auto &item) { return item->id == id; });
    return static_cast<std::size_t>(found - list.begin());
}

/** Changes a copy of a part or feature and puts it in the place of the original. */
template <typename T, typename Change> void replace(std::shared_ptr<const T> &original, Change change) {
    T copy = *original;
    change(copy);
    original = std::make_shared<const T>(std::move(copy));
}

/** Runs `change(model, i)` for the part that `args.part` names, `i` being its place. */
template <typename Change> Outcome with_part(const Model &before, const json::Value &args, Change change) {
    const auto &id = text(args, "part");
    const auto i = place(before.parts, id);
    if (i == before.parts.size())
        return unknown("part", id);
    Applied result{before, before.parts[i]->name};
    change(result, i);
    return result;
}

/** Runs `change(result, features, i)` for the feature that `args.feature` names, `i` being its place in its part. */
template <typename Change> Outcome with_feature(const Model &before, const json::Value &args, Change change) {
    const auto &id = text(args, "feature");
    for (std::size_t p = 0; p < before.parts.size(); ++p) {
        const auto i = place(before.parts[p]->features, id);
        if (i == before.parts[p]->features.size())
            continue;
        Applied result{before, before.parts[p]->features[i]->name};
        replace(result.model.parts[p], [&](Part &part) { change(result, part.features, i); });
        return result;
    }
    return unknown("feature", id);
}

/** Gives out the next number for a sort of ID. */
std::string next_number(Model &model, const std::string &sort) { return std::to_string(++model.last_numbers[sort]); }

/** Adds an empty part. */
Outcome create_part(const Model &before, const json::Value &args) {
    Applied result{before, text(args, "name")};
    result.model.parts.push_back(
        std::make_shared<const Part>(Part{"part-" + next_number(result.model, "part"), result.name, {}}));
    return result;
}

/** Gives a part another name. */
Outcome rename_part(const Model &before, const json::Value &args) {
    return with_part(before, args, [&](Applied &result, std::size_t i) {
        result.name = text(args, "name");
        replace(result.model.parts[i], [&](Part &part) { part.name = result.name; });
    });
}

/** Deletes a part with its features. */
Outcome delete_part(const Model &before, const json::Value &args) {
    return with_part(before, args, [](Applied &result, std::size_t i) {
        result.model.parts.erase(result.model.parts.begin() + static_cast<std::ptrdiff_t>(i));
    });
}

/** Puts every argument but the one that names a part or feature into the settings. */
void take_params(json::Object &params, const json::Value &args, std::string_view target) {
    for (const auto &[name, value] : *args.as<json::Object>())
        if (name != target)
            params[name] = value;
}

/** The length settings of an extrude, which may be formulas. */
constexpr std::initializer_list<std::string_view> EXTRUDE_LENGTHS = {"width", "depth", "distance"};

/** Adds a block to a part. */
Outcome add_extrude(const Model &before, const json::Value &args) {
    std::optional<Refusal> refused;
    auto outcome = with_part(before, args, [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "extrude");
        Feature feature{"extrude-" + number, "extrude", "Extrude " + number, {}};
        result.name = feature.name;
        take_params(feature.params, args, "part");
        refused = params::take_formulas(result.model, feature, args, EXTRUDE_LENGTHS);
        replace(result.model.parts[i], [&](Part &part) {
            part.features.push_back(std::make_shared<const Feature>(std::move(feature)));
        });
    });
    return refused ? Outcome{*refused} : outcome;
}

/** Changes the settings that are given. */
Outcome edit_extrude(const Model &before, const json::Value &args) {
    for (const auto &part : before.parts)
        for (const auto &feature : part->features)
            if (feature->id == text(args, "feature") && feature->type != "extrude")
                return Refusal{"`args.feature` is not an extrude: " + feature->id};
    std::optional<Refusal> refused;
    auto outcome = with_feature(before, args, [&](Applied &result, auto &features, std::size_t i) {
        Feature feature = *features[i];
        take_params(feature.params, args, "feature");
        refused = params::take_formulas(result.model, feature, args, EXTRUDE_LENGTHS);
        features[i] = std::make_shared<const Feature>(std::move(feature));
    });
    return refused ? Outcome{*refused} : outcome;
}

/** Gives a feature another name. */
Outcome rename_feature(const Model &before, const json::Value &args) {
    return with_feature(before, args, [&](Applied &result, auto &features, std::size_t i) {
        result.name = text(args, "name");
        replace(features[i], [&](Feature &feature) { feature.name = result.name; });
    });
}

/** Deletes one feature. */
Outcome delete_feature(const Model &before, const json::Value &args) {
    return with_feature(before, args, [](Applied &, auto &features, std::size_t i) {
        features.erase(features.begin() + static_cast<std::ptrdiff_t>(i));
    });
}

/** What is wrong with what a sketch is to be attached to, in the arguments of a command. */
std::optional<Refusal> attachment_problem(const Model &model, const json::Value &args) {
    const auto refused = [](const char *name, const std::string &why) {
        return Refusal{std::string("`args.") + name + "` cannot carry a sketch: " + why};
    };
    if (const auto *attachment = args.member("attachment")) {
        const auto place = attach::resolve(model, *attachment);
        if (const auto *why = std::get_if<std::string>(&place))
            return refused("attachment", *why);
    }
    if (const auto *onto = args.member("onto")) {
        const auto &name = *onto->member("feature")->as<std::string>();
        const auto body = shape(model, name);
        if (!body || !*body || !attach::find(**body, {name, *onto->member("path")->as<std::string>()}))
            return refused("onto", "There is no such face.");
    }
    return {};
}

/** Adds a datum plane to a part. */
Outcome add_plane(const Model &before, const json::Value &args) {
    return with_part(before, args, [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "plane");
        Feature feature{"plane-" + number, "plane", "Plane " + number, {}};
        result.name = feature.name;
        take_params(feature.params, args, "part");
        replace(result.model.parts[i], [&](Part &part) {
            part.features.push_back(std::make_shared<const Feature>(std::move(feature)));
        });
    });
}

/** Adds a sketch to a part, solved; refused when its constraints do not fit its entities. */
Outcome add_sketch(const Model &before, const json::Value &args) {
    json::Object params;
    take_params(params, args, "part");
    auto read = sketch::from_json(params);
    if (const auto *why = std::get_if<std::string>(&read))
        return Refusal{"`args." + why->substr(1)};
    const auto &drawn = std::get<sketch::Sketch>(read);
    if (auto found = sketch::problem(drawn))
        return Refusal{"The sketch cannot be solved: " + *found};
    if (auto refused = attachment_problem(before, args))
        return *refused;
    const auto solved = sketch::solve(drawn);
    return with_part(before, args, [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "sketch");
        Feature feature{"sketch-" + number, "sketch", "Sketch " + number,
                        sketch::to_json(solved.status == sketch::Status::solved ? solved.sketch : drawn)};
        for (const char *name : {"attachment", "onto"})
            if (const auto *value = args.member(name))
                feature.params.emplace(name, *value);
        result.name = feature.name;
        replace(result.model.parts[i], [&](Part &part) {
            part.features.push_back(std::make_shared<const Feature>(std::move(feature)));
        });
    });
}

/** Puts a sketch on another plane or face. Its entities and constraints stay as they are (R-SKT-006 C5). */
Outcome attach_sketch(const Model &before, const json::Value &args) {
    const auto sketch = attach::feature_of(before, text(args, "feature"));
    if (sketch && sketch->type != "sketch")
        return Refusal{"`args.feature` is not a sketch: " + sketch->id};
    if (auto refused = attachment_problem(before, args))
        return *refused;
    return with_feature(before, args, [&](Applied &, auto &features, std::size_t i) {
        replace(features[i], [&](Feature &feature) {
            feature.params.erase("lastPlane");
            feature.params.insert_or_assign("attachment", *args.member("attachment"));
        });
    });
}

/** Where in an entity a drag takes hold: `start`, `end` or `center`, or the entity when it is a point. */
sketch::Spot spot_named(const json::Value *at) {
    const auto *name = at ? at->as<std::string>() : nullptr;
    if (!name)
        return sketch::Spot::whole;
    return *name == "start" ? sketch::Spot::start : *name == "end" ? sketch::Spot::end : sketch::Spot::center;
}

/** One step of a drag of a point in a sketch; a drag sends its steps with one group, which is undone in one step. */
Outcome drag_sketch(const Model &before, const json::Value &args) {
    const sketch::Sketch *was = nullptr;
    std::variant<sketch::Sketch, std::string> read = std::string();
    for (const auto &part : before.parts)
        for (const auto &feature : part->features)
            if (feature->id == text(args, "feature")) {
                if (feature->type != "sketch")
                    return Refusal{"`args.feature` is not a sketch: " + feature->id};
                read = sketch::from_json(feature->params);
                if (const auto *why = std::get_if<std::string>(&read))
                    return Refusal{"The sketch " + feature->id + " cannot be read: " + *why};
                was = &std::get<sketch::Sketch>(read);
            }
    if (!was)
        return unknown("feature", text(args, "feature"));
    const auto &to = *args.member("to")->as<json::Array>();
    if (to.size() != 2)
        return Refusal{"`args.to` must be two numbers, x and y"};
    sketch::Drag drag(*was, {text(args, "entity"), spot_named(args.member("at"))});
    const auto step = drag.to(*to[0].as<double>(), *to[1].as<double>());
    if (step.status != sketch::Status::solved)
        return Refusal{"The point cannot go there: " + step.reason};
    return with_feature(before, args, [&](Applied &, auto &features, std::size_t i) {
        replace(features[i], [&](Feature &feature) {
            for (auto &[name, value] : sketch::to_json(step.sketch))
                feature.params[name] = value;
        });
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
    return result;
}

} // namespace

const Registry &builtin_commands() {
    static const Registry commands = [] {
        Registry result;
        for (const auto &[type, apply] : {std::pair{"create_part", &create_part},
                                          {"rename_part", &rename_part},
                                          {"delete_part", &delete_part},
                                          {"add_extrude", &add_extrude},
                                          {"add_plane", &add_plane},
                                          {"add_sketch", &add_sketch},
                                          {"attach_sketch", &attach_sketch},
                                          {"drag_sketch", &drag_sketch},
                                          {"edit_extrude", &edit_extrude},
                                          {"rename_feature", &rename_feature},
                                          {"delete_feature", &delete_feature},
                                          {"set_type", &set_type},
                                          {"set_units", &set_units}})
            result.emplace(type, CommandType{schema::definition(std::string("command:") + type), apply});
        for (const auto &[type, apply] : params::commands())
            result.emplace(type, CommandType{schema::definition(std::string("command:") + type), apply});
        return result;
    }();
    return commands;
}

} // namespace core
