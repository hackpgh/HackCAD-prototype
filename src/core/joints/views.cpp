/**
 * @file
 * The views joints and joint_preview, and what a cut list says of parts that got longer.
 */
#include "core/joints/joints.h"

#include "core/attach/attachment.h"
#include "core/bodies.h"
#include "core/command_support.h"
#include "core/eval/evaluator.h"
#include "core/eval/model_joints.h"
#include "core/eval/model_steps.h"
#include "core/eval/plan.h"
#include "core/session.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace joints {
namespace {

using core::Model;
using eval::model_steps::numbers;
using eval::model_steps::reference;
using features::joint::Kind;
using features::joint::Layout;

constexpr std::array<Kind, 6> KINDS{Kind::dado, Kind::rabbet, Kind::tenon, Kind::dowel, Kind::pocket, Kind::box};

json::Value shown(double length, core::Units units) {
    return {json::Object{{"text", {stock::length_text(length, units)}},
                         {"exact", {stock::length_text(length, units == core::Units::mm ? units : core::Units::inch_decimals)}}}};
}

std::string name_of(const Model &model, const eval::Plan &plan, const std::string &id) {
    const auto *body = eval::body_in(plan, id);
    return body ? core::body_name(model, id, body->name, body->part) : id;
}

json::Array longer_json(const Model &model, const std::map<std::string, Longer> &parts) {
    const auto plan = eval::plan_of(model);
    json::Array list;
    for (const auto &body : plan.bodies)
        if (const auto found = parts.find(body.id); found != parts.end())
            list.push_back({json::Object{{"body", {body.id}},
                                         {"name", {name_of(model, plan, body.id)}},
                                         {"note", {found->second.note}},
                                         {"mm", {found->second.length}},
                                         {"length", shown(found->second.length, model.units)}}});
    return list;
}

json::Value read_joints(const core::Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    const auto all = worked(*model);
    json::Array list;
    for (const auto &one : all) {
        json::Object its{{"feature", {one.id}},
                         {"name", {one.name}},
                         {"kind", {std::string(features::joint::name_of(one.kind))}},
                         {"first", {one.first}},
                         {"second", {one.second}}};
        if (!one.problem.empty())
            its.emplace("problem", json::Value{one.problem});
        if (!one.check.empty())
            its.emplace("check", json::Value{one.check});
        if (one.layout && one.layout->longer > 0)
            its.emplace("longer", json::Value{json::Object{{"mm", {one.layout->longer}},
                                                           {"text", {stock::length_text(one.layout->longer, model->units)}},
                                                           {"into", {std::string(features::joint::longer_by(one.kind))}}}});
        if (one.layout && one.layout->fasteners > 0) {
            const bool dowel = one.kind == Kind::dowel;
            const auto &used = one.layout->used;
            its.emplace("hardware", json::Value{json::Object{{"what", {std::string(dowel ? "dowel" : "screw")}},
                                                             {"count", {static_cast<double>(one.layout->fasteners)}},
                                                             {"length", {dowel ? 2 * used.depth.value_or(0) : used.screw.value_or(0)}},
                                                             {"diameter", {dowel ? used.diameter.value_or(0) : one.layout->screws.front().wide}}}});
        }
        list.push_back({std::move(its)});
    }
    return {json::Object{{"joints", {std::move(list)}}, {"parts", {longer_json(*model, longer_parts(*model, all))}}}};
}

/** The shape of a body as a joint finds it: as it is, or as it was before the joint that is changed. */
std::optional<kernel::Shape> shape_for(const Model &model, const std::string &id) {
    const auto found = core::shape(model, id);
    return found && *found ? std::optional(**found) : std::nullopt;
}

/** The model without a joint, to look at its parts before it. What was built on it later is left out as well. */
Model before_joint(const Model &model, const std::string &joint) {
    Model result = model;
    bool past = false;
    for (auto &part : result.parts) {
        auto copy = *part;
        std::erase_if(copy.features, [&](const auto &feature) {
            past = past || feature->id == joint;
            return past && feature->type == TYPE;
        });
        part = std::make_shared<const core::Part>(std::move(copy));
    }
    return result;
}

json::Object sizes_of(const features::joint::Settings &used) {
    json::Object sizes;
    for (const auto &[name, size] : {std::pair{"depth", used.depth}, std::pair{"length", used.length}, std::pair{"thickness", used.thickness},
                                     std::pair{"shoulder", used.shoulder}, std::pair{"diameter", used.diameter}, std::pair{"edge", used.edge},
                                     std::pair{"spacing", used.spacing}, std::pair{"screw", used.screw}, std::pair{"fingers", used.fingers}})
        if (size)
            sizes.emplace(name, json::Value{*size});
    sizes.emplace("gap", json::Value{used.gap});
    return sizes;
}

json::Array pieces_of(const std::vector<Worked> &all, const std::vector<std::string> &joints) {
    json::Array list;
    for (const auto &one : all) {
        if (!one.layout || std::ranges::find(joints, one.id) == joints.end())
            continue;
        auto pieces = one.layout->pieces;
        pieces.insert(pieces.end(), one.layout->screws.begin(), one.layout->screws.end());
        for (std::size_t i = 0; i < pieces.size(); ++i) {
            const auto &piece = pieces[i];
            const auto place = [](const kernel::Vec3 &at) { return numbers({at.x, at.y, at.z}); };
            list.push_back({json::Object{{"body", {piece.first ? one.first : one.second}},
                                         {"adds", {piece.adds || i >= one.layout->pieces.size()}},
                                         {"round", {piece.round}},
                                         {"from", place(piece.from)},
                                         {"to", place(piece.to)},
                                         {"u", place(piece.u)},
                                         {"v", place(piece.v)},
                                         {"wide", {piece.wide}},
                                         {"high", {piece.high}}}});
        }
    }
    return list;
}

json::Value preview(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    auto wish = *args.as<json::Object>();
    const auto *asked = args.member("feature");
    const auto feature = asked ? *asked->as<std::string>() : std::string();
    const auto old = feature.empty() ? nullptr : core::attach::feature_of(model, feature);
    if (old)
        for (const char *name : {"kind", "first", "second", "group"})
            if (const auto found = old->params.find(name); found != old->params.end())
                wish.try_emplace(name, found->second);
    std::vector<std::string> parts;
    if (const auto found = wish.find("parts"); found != wish.end()) {
        for (const auto &one : *found->second.as<json::Array>())
            parts.push_back(*one.as<std::string>());
        wish.erase(found);
    }
    json::Object result{{"like", {0.0}}, {"sizes", {json::Object{}}}, {"joints", {0.0}}, {"parts", {json::Array{}}}, {"pieces", {json::Array{}}}};
    const auto done = [&](json::Array kinds, std::string problem) {
        if (kinds.empty())
            for (const auto kind : KINDS)
                kinds.push_back({json::Object{{"kind", {std::string(features::joint::name_of(kind))}}, {"name", {features::joint::called(kind)}}}});
        result.insert_or_assign("kinds", json::Value{std::move(kinds)});
        if (!problem.empty())
            result.insert_or_assign("problem", json::Value{std::move(problem)});
        return json::Value{std::move(result)};
    };

    const auto base = old ? before_joint(model, feature) : model;
    const auto meets = [&](const std::string &a, const std::string &b) -> kernel::Result<features::joint::Contact> {
        const auto first = shape_for(base, a), second = shape_for(base, b);
        if (!first || !second)
            return kernel::Failure{kernel::Error::bad_input, "A part of this joint has no shape."};
        return features::joint::contact(*first, *second, model.units);
    };
    const auto text = [&](const char *name) {
        const auto found = wish.find(name);
        const auto *value = found == wish.end() ? nullptr : found->second.as<std::string>();
        return value ? *value : std::string();
    };
    if (text("first").empty() || text("second").empty()) {
        std::string reason;
        for (std::size_t i = 0; i < parts.size() && !wish.contains("first"); ++i)
            for (std::size_t k = i + 1; k < parts.size() && !wish.contains("first"); ++k)
                for (const auto &[a, b] : {std::pair{parts[i], parts[k]}, std::pair{parts[k], parts[i]}}) {
                    if (stop())
                        return done({}, {});
                    if (const auto found = meets(a, b)) {
                        wish.insert_or_assign("first", json::Value{a});
                        wish.insert_or_assign("second", json::Value{b});
                        break;
                    } else if (reason.empty())
                        reason = found.failure().reason;
                }
        if (!wish.contains("first"))
            return done({}, reason);
    }
    const auto first = text("first"), second = text("second");
    result.insert_or_assign("first", json::Value{first});
    result.insert_or_assign("second", json::Value{second});
    const auto named = eval::plan_of(base);
    result.insert_or_assign("firstName", json::Value{name_of(base, named, first)});
    result.insert_or_assign("secondName", json::Value{name_of(base, named, second)});
    if (const auto turned = meets(second, first); !turned)
        result.insert_or_assign("swap", json::Value{turned.failure().reason});
    const auto where = meets(first, second);
    if (!where)
        return done({}, where.failure().reason);

    json::Array kinds;
    std::string best;
    const auto shapes = std::pair{*shape_for(base, first), *shape_for(base, second)};
    for (const auto kind : KINDS) {
        if (stop())
            return done({}, {});
        json::Object one{{"kind", {std::string(features::joint::name_of(kind))}}, {"name", {features::joint::called(kind)}}};
        const auto laid = features::joint::layout(shapes.first, shapes.second, features::joint::starting(*where, {.kind = kind, .units = model.units}));
        if (!laid)
            one.emplace("reason", json::Value{laid.failure().reason});
        else if (best.empty())
            best = features::joint::name_of(kind);
        kinds.push_back({std::move(one)});
    }
    if (text("kind").empty()) {
        if (best.empty())
            return done(std::move(kinds), "None of the joints fits these parts.");
        wish.insert_or_assign("kind", json::Value{best});
    }
    result.insert_or_assign("kind", json::Value{text("kind")});
    if (stop())
        return done(std::move(kinds), {});
    if (!old)
        result.insert_or_assign("like", json::Value{static_cast<double>(like(model, {first, second}).size())});

    auto draft = old ? edited(model, json::Value{wish}) : added(model, json::Value{wish});
    if (const auto *refusal = std::get_if<core::Refusal>(&draft))
        return done(std::move(kinds), refusal->reason);
    const auto &made = std::get<Draft>(draft);
    if (old) {
        // How many were made together with it.
        std::size_t together = 1;
        if (const auto group = text("group"); !group.empty()) {
            together = 0;
            for (const auto &part : model.parts)
                together += static_cast<std::size_t>(std::ranges::count_if(part->features, [&](const auto &one) {
                    const auto its = one->params.find("group");
                    const auto *value = its == one->params.end() ? nullptr : its->second.template as<std::string>();
                    return one->type == TYPE && value && *value == group;
                }));
        }
        result.insert_or_assign("like", json::Value{static_cast<double>(together)});
    }
    const auto all = worked(made.applied.model);
    std::string problem, check;
    std::set<std::string> touched;
    for (const auto &one : all) {
        if (std::ranges::find(made.joints, one.id) == made.joints.end())
            continue;
        if (problem.empty())
            problem = one.problem;
        touched.insert(one.second);
        if (one.id == made.joints.front() && one.layout)
            result.insert_or_assign("sizes", json::Value{sizes_of(one.layout->used)});
    }
    for (const auto &one : all) // two joints that meet are told of by the later one
        if (check.empty())
            check = one.check;
    if (!check.empty() && problem.empty())
        result.insert_or_assign("check", json::Value{check});
    auto longer = longer_parts(made.applied.model, all);
    std::erase_if(longer, [&](const auto &one) { return !touched.contains(one.first); });
    result.insert_or_assign("parts", json::Value{longer_json(made.applied.model, longer)});
    result.insert_or_assign("joints", json::Value{static_cast<double>(made.joints.size())});
    result.insert_or_assign("pieces", json::Value{pieces_of(all, made.joints)});
    return done(std::move(kinds), problem);
}

json::Value read_preview(const core::Session &session, const json::Value &args) {
    return preview(*session.document().snapshot(), args, [] { return false; });
}

} // namespace

std::vector<Worked> worked(const Model &model) {
    const auto plan = eval::plan_of(model);
    std::vector<Worked> all;
    std::vector<const eval::Step *> steps;
    for (const auto &body : plan.bodies)
        for (const auto &step : body.steps)
            if (step.type == TYPE && !step.suppressed && std::ranges::none_of(steps, [&](const auto *one) { return one->id == step.id; }))
                steps.push_back(&step);
    if (steps.empty())
        return all;
    std::vector<std::string> order; // of the history
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            order.push_back(feature->id);
    std::ranges::stable_sort(steps, {}, [&](const auto *one) { return std::ranges::find(order, one->id) - order.begin(); });

    const auto results = eval::evaluate(plan, {.cache = eval::shared_cache(), .steps = true});
    if (!results)
        return all;
    std::map<std::string, std::shared_ptr<const eval::Solid>> solids; // after each step, as Step::after names it
    for (const auto &body : results->bodies)
        for (const auto &step : body.steps)
            solids[step.id + "@" + body.id] = step.solid;
    for (const auto *step : steps) {
        const auto settings = eval::model_joints::settings_of(*step);
        Worked one{.id = step->id, .name = step->name, .kind = settings.kind, .first = reference(*step, "first"), .second = reference(*step, "second")};
        for (const auto &body : results->bodies)
            for (const auto &report : body.steps)
                if (report.id == step->id) {
                    if (one.problem.empty() && report.state == eval::State::failed && report.failure)
                        one.problem = report.failure->reason;
                    if (one.problem.empty() && report.state == eval::State::not_built)
                        one.problem = "It waits for " + (report.waits_for.empty() ? report.because : report.waits_for) + ".";
                    if (one.check.empty())
                        one.check = report.check;
                }
        const auto first = solids[reference(*step, "firstAfter")], second = solids[reference(*step, "secondAfter")];
        if (one.problem.empty() && first && second)
            if (auto laid = features::joint::layout(first->shape, second->shape, settings))
                one.layout = std::move(*laid);
        all.push_back(std::move(one));
    }
    return all;
}

std::map<std::string, Longer> longer_parts(const Model &model, const std::vector<Worked> &all) {
    struct End {
        std::string words;
        kernel::Vec3 way;
    };
    std::map<std::string, std::vector<End>> ends;
    for (const auto &one : all)
        if (one.layout && one.layout->longer > 0)
            ends[one.second].push_back({"+" + stock::length_text(one.layout->longer, model.units) + " " + std::string(features::joint::longer_by(one.kind)),
                                        one.layout->where.n});
    std::map<std::string, Longer> parts;
    for (const auto &[body, its] : ends) {
        std::vector<std::string> words;
        for (const auto &end : its)
            if (std::ranges::find(words, end.words) == words.end())
                words.push_back(end.words);
        Longer longer;
        for (const auto &word : words) {
            // Two parts side by side at one end lengthen it once.
            std::vector<kernel::Vec3> ways;
            for (const auto &end : its)
                if (end.words == word && std::ranges::none_of(ways, [&](const auto &way) { return eval::model_steps::dot(way, end.way) > 0.999; }))
                    ways.push_back(end.way);
            longer.note += (longer.note.empty() ? "" : ", ") + word;
            if (ways.size() > 1)
                longer.note += ", " + std::to_string(ways.size()) + " ends";
        }
        if (const auto shape = shape_for(model, body))
            longer.length = features::joint::long_along(*shape, its.front().way);
        parts.emplace(body, std::move(longer));
    }
    return parts;
}

std::vector<core::NamedView> views() { return {{"joints", &read_joints, true}, {"joint_preview", &read_preview, true}}; }
std::vector<core::ApartView> apart_views() { return {{"joint_preview", &preview}}; }

} // namespace joints
