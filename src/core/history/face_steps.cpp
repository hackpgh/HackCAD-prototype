/**
 * @file
 * The views `face_steps`, the steps behind a face that someone clicked (R-HIST-015), and `step_settings`, the settings of a step as
 * its panel shows them when it is opened again (R-HIST-013).
 */
#include "core/history/history.h"

#include "core/attach/body.h"
#include "core/naming/names.h"
#include "core/session.h"
#include "core/sketch/args.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::history {
namespace {

using Features = std::vector<std::shared_ptr<const Feature>>;

/** The text of an argument; empty when it is not one. */
std::string text_of(const json::Value &args, std::string_view name) {
    const auto *value = args.member(name);
    const auto *text = value ? value->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** The first part of a name, up to the first `/`: the ID of the step that made the face. */
std::string first_of(std::string_view name) { return std::string(name.substr(0, name.find('/'))); }

/** Whether settings name a face, by itself or as one of the two faces of an edge. */
bool names_face(const json::Value &value, std::string_view face) {
    if (const auto *object = value.as<json::Object>()) {
        if (const auto *path = value.member("path"); path && path->as<std::string>()) {
            std::string_view rest = *path->as<std::string>();
            for (auto plus = rest.find('+');; plus = rest.find('+')) {
                if (rest.substr(0, plus) == face)
                    return true;
                if (plus == std::string_view::npos)
                    break;
                rest.remove_prefix(plus + 1);
            }
        }
        return std::any_of(object->begin(), object->end(), [&](const auto &inner) { return names_face(inner.second, face); });
    }
    if (const auto *list = value.as<json::Array>())
        return std::any_of(list->begin(), list->end(), [&](const auto &inner) { return names_face(inner, face); });
    return false;
}

/** Puts the steps behind a face in order: newest first, each once, its sketch last. */
struct Walk {
    const Features &features;
    const std::map<std::string, std::vector<Need>> &needs;
    std::vector<std::string> ids = {};

    std::size_t place(std::string_view id) const {
        return std::size_t(std::find_if(features.begin(), features.end(), [&](const auto &one) { return one->id == id; }) -
                           features.begin());
    }
    const Feature *find(std::string_view id) const {
        const auto at = place(id);
        return at < features.size() ? features[at].get() : nullptr;
    }
    bool has(const std::string &id) const { return std::find(ids.begin(), ids.end(), id) != ids.end(); }
    void add(const std::string &id) {
        if (find(id) && !has(id))
            ids.push_back(id);
    }
    /** A face by one of its names: the copy that made it, then the steps that changed it, the one that made it and what that took. */
    void face(std::string_view name) {
        const auto *first = find(first_of(name));
        if (!first)
            return;
        if (first->type == "pattern" || first->type == "mirror") { // `pattern-1/2/extrude-1/…`: the copy, then the original (C2)
            add(first->id);
            auto rest = name.substr(std::min(name.size(), name.find('/') + 1));
            if (const auto slash = rest.find('/'); slash != std::string_view::npos && !find(first_of(rest)))
                rest.remove_prefix(slash + 1); // the number of the copy
            face(rest);
            return;
        }
        const auto made_at = place(first->id);
        for (auto at = features.size(); at-- > made_at + 1;)
            if (names_face(json::Value{features[at]->params}, name))
                add(features[at]->id);
        made(first->id);
    }
    /** A step, then the step it was built on, until a sketch. */
    void made(const std::string &id) {
        add(id);
        const auto own = needs.find(id);
        if (find(id)->type == "sketch" || own == needs.end())
            return;
        std::string next;
        for (const auto &need : own->second) {
            if (need.what == "sketch") {
                add(need.id);
                return;
            }
            if (need.what != "plane" && (next.empty() || place(need.id) > place(next)))
                next = need.id;
        }
        if (!next.empty() && !has(next))
            made(next);
    }
};

/** What an entry shows beside the name of a step: its key value, else the first setting that a formula gives (R-HIST-015 C3). */
json::Value value_of(const Feature &feature) {
    if (auto value = key_value(feature); value.as<json::Object>())
        return value;
    for (const auto &[name, formula] : feature.formulas) {
        const auto found = feature.params.find(name);
        const auto *typed = formula.member("formula");
        if (found != feature.params.end() && found->second.as<double>() && typed && typed->as<std::string>())
            return {json::Object{{"name", {name}}, {"mm", {*found->second.as<double>()}}, {"formula", *typed}}};
    }
    return {};
}

/** The faces of a body that a step made: the first part of one of their names is its ID. */
json::Array faces_by(const naming::FaceNames &faces, const std::string &id) {
    json::Array numbers;
    for (std::size_t i = 0; i < faces.size(); ++i)
        if (std::any_of(faces[i].begin(), faces[i].end(), [&](const auto &name) { return first_of(name) == id; }))
            numbers.push_back({static_cast<double>(i + 1)});
    return numbers;
}

json::Value read_face_steps(const Session &session, const json::Value &args) { return face_steps(*session.document().snapshot(), args); }

json::Value read_step_settings(const Session &session, const json::Value &args) {
    return step_settings(*session.document().snapshot(), args);
}

} // namespace

json::Value face_steps(const Model &model, const json::Value &args) {
    const auto body_id = text_of(args, "body");
    const auto *number = args.member("face");
    const auto *part = attach::part_of(model, body_id);
    const auto body = attach::bodies_of(model)(body_id);
    const naming::FaceNames none;
    const auto &faces = body ? body->index.faces() : none;
    const double face = number && number->as<double>() ? *number->as<double>() : 0;
    if (!part || face < 1 || face > double(faces.size()) || faces[std::size_t(face) - 1].empty())
        return sketch_args::problem("HackCAD cannot tell which steps made this face.");
    const auto needs = needs_of(model, *part);
    Walk walk{.features = part->features, .needs = needs};
    walk.face(faces[std::size_t(face) - 1].front());
    json::Array steps;
    for (const auto &id : walk.ids) {
        const auto *feature = walk.find(id);
        json::Object step{{"id", {id}}, {"type", {feature->type}}, {"name", {feature->name}}, {"faces", {faces_by(faces, id)}}};
        if (auto value = value_of(*feature); value.as<json::Object>())
            step.emplace("value", std::move(value));
        steps.push_back({std::move(step)});
    }
    return {json::Object{{"steps", {std::move(steps)}}}};
}

json::Value step_settings(const Model &model, const json::Value &args) {
    const auto id = text_of(args, "feature");
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->id == id)
                return {json::Object{{"id", {id}},
                                     {"type", {feature->type}},
                                     {"name", {feature->name}},
                                     {"part", {part->id}},
                                     {"settings", {feature->params}},
                                     {"formulas", {feature->formulas}}}};
    return sketch_args::problem("There is no step " + id + ".");
}

std::vector<NamedView> edit_views() {
    return {{.name = "face_steps", .read = &read_face_steps, .needs_bodies = true},
            {.name = "step_settings", .read = &read_step_settings, .needs_bodies = false}};
}

} // namespace core::history
