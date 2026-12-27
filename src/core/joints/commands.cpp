/**
 * @file
 * The commands add_joint and edit_joint.
 */
#include "core/joints/joints.h"

#include "core/attach/attachment.h"
#include "core/bodies.h"
#include "core/command_support.h"
#include "core/eval/evaluator.h"
#include "core/eval/model_steps.h"
#include "core/eval/plan.h"
#include "core/features/shape_commands.h"
#include "core/kernel/kernel.h"
#include "core/print/process.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace joints {
namespace {

using namespace core::command_support;
using core::Applied;
using core::Feature;
using core::Model;
using core::Refusal;
using features::joint::Contact;
using features::joint::Kind;

std::optional<Refusal> any(const Model & /*model*/, const std::string & /*type*/, const json::Object & /*params*/) { return std::nullopt; }

/** Whether a typed size is nothing but 0, whatever its unit: a formula must give more, but these joints may have no gap and no shoulders. */
bool is_zero(const std::string &typed) {
    const auto end = typed.find_first_not_of("0. ");
    return !typed.empty() && typed.find('0') != std::string::npos &&
           (end == std::string::npos || typed.substr(end) == "in" || typed.substr(end) == "mm" || typed.substr(end) == "\"");
}

/** The arguments without those that are not settings of one joint. */
json::Object settings(const json::Value &args) {
    auto all = *args.as<json::Object>();
    all.erase("all");
    for (const char *name : {"gap", "shoulder"})
        if (const auto found = all.find(name); found != all.end())
            if (const auto *typed = found->second.as<std::string>(); typed && is_zero(*typed))
                found->second = {0.0};
    return all;
}

bool wants_all(const json::Value &args) {
    const auto *all = args.member("all");
    const auto *yes = all ? all->as<bool>() : nullptr;
    return yes && *yes;
}

/** Such as `Dado 2`: the first number that no feature has. */
std::string free_name(const Model &model, const std::string &called, const std::string &but = {}) {
    for (std::size_t number = 1;; ++number) {
        auto name = called + " " + std::to_string(number);
        const auto has = [&](const auto &part) {
            return std::ranges::any_of(part->features, [&](const auto &one) { return one->name == name && one->id != but; });
        };
        if (std::ranges::none_of(model.parts, has))
            return name;
    }
}

void change(Model &model, const std::string &id, const auto &how) {
    for (auto &part : model.parts) {
        const auto found = std::ranges::find_if(part->features, [&](const auto &one) { return one->id == id; });
        if (found == part->features.end())
            continue;
        auto feature = **found;
        how(feature);
        auto copy = *part;
        copy.features[static_cast<std::size_t>(found - part->features.begin())] = std::make_shared<const Feature>(std::move(feature));
        part = std::make_shared<const core::Part>(std::move(copy));
        return;
    }
}

/** The part of the two whose bodies are made later: the joint must come after both. */
std::string later_part(const Model &model, const eval::Plan &plan, const Pair &pair) {
    std::string part;
    for (const auto &one : model.parts)
        for (const auto &id : {pair.first, pair.second})
            if (const auto *body = eval::body_in(plan, id); body && body->part == one->id)
                part = one->id;
    return part;
}

std::string stock_of(const Model &model, const std::string &part) {
    const auto found = std::ranges::find_if(model.parts, [&](const auto &one) { return one->id == part; });
    return found == model.parts.end() || !(*found)->stock ? std::string() : (*found)->stock->id;
}

/** What two places must have in common so that one joint suits both (R-WOOD-006 C7): sizes in mm. */
std::vector<double> looks_of(const Contact &at) {
    const double u = at.high_u - at.low_u, v = at.high_v - at.low_v;
    // Along the first part it may lie anywhere; across it, as far from the sides, whichever way round.
    const double low = u > v ? -at.low_v : -at.low_u, high = u > v ? at.high_v : at.high_u;
    const double sides = u > v ? at.thickness : at.width;
    return {at.width, at.thickness, at.room, u > v ? 1.0 : 0.0, std::abs(low + high) - sides, std::abs(low - high), corner(at) == 0 ? 0.0 : 1.0};
}

/** The formulas and numbers of one joint for another one: all its settings but the parts. */
void take_settings(Feature &feature, const Feature &from) {
    const auto first = feature.params.at("first"), second = feature.params.at("second");
    feature.params = from.params;
    feature.formulas = from.formulas;
    feature.params.insert_or_assign("first", first);
    feature.params.insert_or_assign("second", second);
}

Outcome add_joint(const Model &before, const json::Value &args) {
    auto draft = added(before, args);
    if (const auto *refusal = std::get_if<Refusal>(&draft))
        return *refusal;
    auto &made = std::get<Draft>(draft);
    if (auto refusal = unbuilt(made.applied.model, made.joints))
        return *refusal;
    return std::move(made.applied);
}

Outcome edit_joint(const Model &before, const json::Value &args) {
    auto draft = edited(before, args);
    if (const auto *refusal = std::get_if<Refusal>(&draft))
        return *refusal;
    auto &made = std::get<Draft>(draft);
    if (auto refusal = unbuilt(made.applied.model, made.joints))
        return *refusal;
    return std::move(made.applied);
}

} // namespace

std::vector<Pair> like(const Model &model, const Pair &pair) {
    std::vector<Pair> all{pair};
    const auto shape_of = [&](const std::string &id) -> std::optional<kernel::Shape> {
        const auto found = core::shape(model, id);
        return found && *found ? std::optional(**found) : std::nullopt;
    };
    const auto first = shape_of(pair.first), second = shape_of(pair.second);
    const auto plan = eval::plan_of(model);
    const auto *one = eval::body_in(plan, pair.first), *other = eval::body_in(plan, pair.second);
    if (!first || !second || !one || !other)
        return all;
    const auto base = features::joint::contact(*first, *second, model.units);
    if (!base)
        return all;
    const auto wanted = looks_of(*base);
    struct Candidate {
        std::string id, stock;
        kernel::Shape shape;
        kernel::Measures box;
    };
    std::vector<Candidate> bodies;
    const auto stocks = std::pair{stock_of(model, one->part), stock_of(model, other->part)};
    for (const auto &body : core::print::bodies_for(model, core::print::Output::files)) {
        const auto stock = stock_of(model, body.part);
        if (stock != stocks.first && stock != stocks.second)
            continue;
        const auto shape = shape_of(body.id);
        const auto box = shape ? kernel::bounding_box(*shape) : kernel::Result<kernel::Measures>(kernel::Failure{kernel::Error::bad_input, ""});
        if (box)
            bodies.push_back({body.id, stock, *shape, *box});
    }
    const auto joined = [&](const std::string &a, const std::string &b) {
        for (const auto &body : plan.bodies)
            for (const auto &step : body.steps) {
                const auto is = [&](const char *name, const std::string &id) { return eval::model_steps::reference(step, name) == id; };
                if (step.type == TYPE && !step.suppressed && ((is("first", a) && is("second", b)) || (is("first", b) && is("second", a))))
                    return true;
            }
        return false;
    };
    const auto close = [](const kernel::Measures &a, const kernel::Measures &b) {
        constexpr double ROOM = features::joint::MEETS + 0.01;
        return a.low.x < b.high.x + ROOM && b.low.x < a.high.x + ROOM && a.low.y < b.high.y + ROOM && b.low.y < a.high.y + ROOM &&
               a.low.z < b.high.z + ROOM && b.low.z < a.high.z + ROOM;
    };
    for (const auto &a : bodies)
        for (const auto &b : bodies) {
            if (a.id == b.id || a.stock != stocks.first || b.stock != stocks.second || (a.id == pair.first && b.id == pair.second) ||
                !close(a.box, b.box) || joined(a.id, b.id))
                continue;
            const auto where = features::joint::contact(a.shape, b.shape, model.units);
            if (!where)
                continue;
            const auto looks = looks_of(*where);
            if (std::equal(wanted.begin(), wanted.end(), looks.begin(), [](double x, double y) { return std::abs(x - y) < 0.05; }))
                all.push_back({a.id, b.id});
        }
    return all;
}

std::variant<Draft, Refusal> added(const Model &before, const json::Value &args) {
    const auto kind = features::joint::kind_named(text(args, "kind"));
    if (!kind)
        return Refusal{"`args.kind` is not a joint."};
    const Pair pair{text(args, "first"), text(args, "second")};
    if (pair.first == pair.second)
        return Refusal{"A joint needs two parts."};
    const auto plan = eval::plan_of(before);
    for (const auto &id : {pair.first, pair.second})
        if (!eval::body_in(plan, id))
            return Refusal{"There is no body " + id + "."};
    auto given = settings(args);
    // The plain sizes are kept as they are now; those that follow the thickness of a part stay out and are worked out again.
    const auto first = core::shape(before, pair.first), second = core::shape(before, pair.second);
    if (first && second && *first && *second)
        if (const auto where = features::joint::contact(**first, **second, before.units)) {
            const auto start = features::joint::starting(*where, {.kind = *kind});
            if (start.depth)
                given.try_emplace("depth", json::Value{*start.depth});
            if (start.length)
                given.try_emplace("length", json::Value{*start.length});
        }
    auto draft = of_kind(before, *kind, wants_all(args) ? like(before, pair) : std::vector<Pair>{pair}, std::move(given));
    if (auto *made = std::get_if<Draft>(&draft); made && made->joints.size() > 1)
        made->applied.name = std::to_string(made->joints.size()) + " joints";
    return draft;
}

std::variant<Draft, Refusal> of_kind(const Model &before, Kind kind, const std::vector<Pair> &pairs, json::Object settings) {
    const auto plan = eval::plan_of(before);
    Draft draft{{before, {}}, {}};
    for (const auto &one : pairs) {
        settings.insert_or_assign("part", json::Value{later_part(before, plan, one)});
        settings.insert_or_assign("kind", json::Value{std::string(features::joint::name_of(kind))});
        settings.insert_or_assign("first", json::Value{one.first});
        settings.insert_or_assign("second", json::Value{one.second});
        const auto name = free_name(draft.applied.model, features::joint::called(kind));
        auto outcome = core::shape_commands::add_step(draft.applied.model, json::Value{settings}, TYPE, "Joint", &any);
        if (const auto *refusal = std::get_if<Refusal>(&outcome))
            return *refusal;
        settings.erase("create"); // the new parameters are there since the first one
        draft.applied.model = std::move(std::get<Applied>(outcome).model);
        const auto id = std::string(TYPE) + "-" + std::to_string(draft.applied.model.last_numbers.at(TYPE));
        change(draft.applied.model, id, [&](Feature &feature) {
            feature.name = name;
            feature.params.erase("create");
        });
        draft.joints.push_back(id);
        if (draft.joints.size() == 1)
            draft.applied.name = name;
    }
    if (draft.joints.size() > 1 && !settings.contains("group"))
        for (const auto &id : draft.joints)
            change(draft.applied.model, id, [&](Feature &feature) { feature.params.insert_or_assign("group", json::Value{draft.joints.front()}); });
    return draft;
}

/**
 * What a joint is called without its number, when its name is one that it got by itself, such as `Dowel` of `Dowel 2`. The kind of the
 * step cannot tell: replace_step has already taken its settings away.
 */
std::optional<std::string> numbered(const std::string &name) {
    for (const auto kind : {Kind::dado, Kind::rabbet, Kind::box, Kind::tenon, Kind::dowel, Kind::pocket}) {
        const auto called = features::joint::called(kind);
        if (name.size() > called.size() + 1 && name.starts_with(called + " ") &&
            name.find_first_not_of("0123456789", called.size() + 1) == std::string::npos)
            return called;
    }
    return std::nullopt;
}

std::variant<Draft, Refusal> edited(const Model &before, const json::Value &args) {
    const auto id = text(args, "feature");
    auto outcome = core::shape_commands::edit_step(before, json::Value{settings(args)}, TYPE, &any);
    if (const auto *refusal = std::get_if<Refusal>(&outcome))
        return *refusal;
    Draft draft{std::move(std::get<Applied>(outcome)), {id}};
    auto &model = draft.applied.model;
    const auto old = core::attach::feature_of(before, id);
    if (!old)
        return draft; // refused when the command is applied
    std::vector<std::string> others;
    const auto now = core::attach::feature_of(model, id);
    if (const auto group = now->params.find("group"); wants_all(args) && group != now->params.end())
        for (const auto &part : before.parts)
            for (const auto &one : part->features)
                if (const auto its = one->params.find("group");
                    one->type == TYPE && one->id != id && its != one->params.end() && its->second.as<std::string>() &&
                    *its->second.as<std::string>() == *group->second.as<std::string>())
                    others.push_back(one->id);
    for (const auto &other : others)
        change(model, other, [&](Feature &feature) { take_settings(feature, *now); });
    draft.joints.insert(draft.joints.end(), others.begin(), others.end());
    const auto kind = now->params.find("kind");
    const auto *word = kind == now->params.end() ? nullptr : kind->second.as<std::string>();
    const auto is = features::joint::called(features::joint::kind_named(word ? *word : "").value_or(Kind::dado));
    for (const auto &one : draft.joints)
        change(model, one, [&](Feature &feature) {
            feature.params.erase("create");
            if (const auto was = numbered(feature.name); was && *was != is) // a name that somebody gave stays
                feature.name = free_name(model, is, one);
        });
    return draft;
}

std::optional<Refusal> unbuilt(const Model &model, const std::vector<std::string> &joints) {
    const auto results = eval::evaluate(eval::plan_of(model), {eval::shared_cache()});
    if (!results)
        return std::nullopt;
    for (const auto &id : joints)
        for (const auto &body : results->bodies)
            for (const auto &step : body.steps)
                if (step.id == id && step.state == eval::State::failed && step.failure)
                    return Refusal{(joints.size() > 1 ? step.name + ": " : std::string()) + step.failure->reason};
    return std::nullopt;
}

std::vector<core::Command> commands() {
    return {{"add_joint", &add_joint, &core::always_needs_bodies}, {"edit_joint", &edit_joint, &core::always_needs_bodies}};
}

} // namespace joints
