/**
 * @file
 * From a document to the steps that make its bodies.
 */
#include "core/eval/plan.h"

#include "core/electronics/linked_gone.h"
#include "core/params/conditions.h"
#include "core/params/parameters.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval {
namespace {

using core::params::Kind;
using NamesOf = std::function<const core::params::Names &()>;

/** Works out one length of a feature, or says in the step why that cannot be done, unless it says so already. */
void add_length(Step &step, const core::Feature &feature, const core::Part &part, const NamesOf &names_of,
                const std::string &name, bool either_way) {
    const auto formula = feature.formulas.find(name);
    if (formula == feature.formulas.end()) {
        // A setting that a feature does not have is left out: not every extrude has a second distance.
        const auto given = feature.params.find(name);
        if (given != feature.params.end())
            if (const auto *number = given->second.as<double>())
                step.values.emplace(name, *number);
        return;
    }
    const auto refuse = [&](std::string why) {
        if (!step.problem)
            step.problem = kernel::Failure{kernel::Error::bad_input, "The " + name + std::move(why)};
    };
    const auto value = core::params::field_value(names_of(), part.id, formula->second, Kind::length);
    if (const auto *problem = std::get_if<core::params::Problem>(&value))
        return refuse(": " + problem->reason);
    // The same limits as for a number that is typed. What is not greater is also no number.
    const auto length = std::get<core::params::Quantity>(value).value;
    if (!((either_way ? std::abs(length) : length) > 0.001 && std::abs(length) <= 1e6)) {
        std::array<char, 32> number{};
        std::snprintf(number.data(), number.size(), "%.6g", length);
        return refuse(std::string(" comes to ") + number.data() + " mm from its formula");
    }
    step.values.emplace(name, length);
}

/** Works out a plain number of a feature, such as a count, whatever it comes to; its step says what it cannot use. */
void add_number(Step &step, const core::Feature &feature, const core::Part &part, const NamesOf &names_of, const std::string &name) {
    const auto formula = feature.formulas.find(name);
    if (formula == feature.formulas.end()) {
        const auto given = feature.params.find(name);
        if (given != feature.params.end())
            if (const auto *number = given->second.as<double>())
                step.values.emplace(name, *number);
        return;
    }
    const auto value = core::params::field_value(names_of(), part.id, formula->second, Kind::number);
    if (const auto *problem = std::get_if<core::params::Problem>(&value)) {
        if (!step.problem)
            step.problem = kernel::Failure{kernel::Error::bad_input, "The " + name + ": " + problem->reason};
        return;
    }
    step.values.emplace(name, std::get<core::params::Quantity>(value).value);
}

} // namespace

void take_length(Step &step, const core::Model &model, const core::Feature &feature, const core::Part &part, const std::string &name) {
    std::optional<core::params::Names> names;
    add_length(step, feature, part, [&]() -> const core::params::Names & { return names.emplace(model); }, name, false);
}

bool is_added(const Step &step) { return step.type == "footprint_copies"; }

void own_body(Plan &plan, Step step, std::string_view part) {
    std::string id = step.id;
    plan.bodies.push_back({std::move(id), std::string(part), {std::move(step)}});
}

void onto_body(Plan &plan, Step step, std::string_view part) {
    const auto wanted = step.references.find("body");
    for (auto &body : plan.bodies)
        if (wanted != step.references.end() && body.id == wanted->second && body.part == part) {
            body.steps.push_back(std::move(step));
            return;
        }
    if (!step.problem)
        step.problem = kernel::Failure{kernel::Error::lost_reference,
                                       wanted == step.references.end() || wanted->second.empty()
                                           ? std::string("It names no body to work on.")
                                           : "The body " + wanted->second + " that it works on is not before it in this part."};
    own_body(plan, std::move(step), part);
}

void put_before(Plan &plan, const std::string &into, const std::vector<std::string> &others) {
    const auto at = [&](const std::string &id) {
        return std::find_if(plan.bodies.begin(), plan.bodies.end(), [&](const Body &body) { return body.id == id; });
    };
    for (const auto &id : others) {
        auto other = at(id), first = at(into);
        if (other == plan.bodies.end() || first == plan.bodies.end() || other < first)
            continue;
        const bool uses_it = std::any_of(other->steps.begin(), other->steps.end(), [&](const Step &one) {
            return std::find(one.uses.begin(), one.uses.end(), into) != one.uses.end();
        });
        if (uses_it)
            continue;
        auto moved = std::move(*other);
        plan.bodies.erase(other);
        plan.bodies.insert(at(into), std::move(moved));
    }
}

void onto_body_after_uses(Plan &plan, Step step, std::string_view part) {
    const auto found = step.references.find("body");
    const auto into = found == step.references.end() ? std::string() : found->second;
    const auto others = step.uses;
    onto_body(plan, std::move(step), part);
    put_before(plan, into, others);
}

const Body *body_in(const Plan &plan, std::string_view id) {
    for (const auto &body : plan.bodies)
        if (body.id == id)
            return &body;
    return nullptr;
}

Plan plan_of(const core::Model &model, std::string_view only) {
    Plan plan;
    std::optional<core::params::Names> names; // made for the first formula
    const NamesOf names_of = [&]() -> const core::params::Names & {
        if (!names)
            names.emplace(model);
        return *names;
    };
    const auto &types = registry();
    const core::electronics::GoneItems gone(model);
    for (const auto &part : model.parts)
        for (std::size_t i = 0; i < part->features.size(); ++i) {
            if (part->marker && i >= *part->marker)
                break; // after the rollback bar (R-HIST-008 C3)
            const auto &feature = part->features[i];
            const auto type = types.find(feature->type);
            if (type == types.end())
                continue;
            const auto &how = type->second;
            Step step{feature->id, feature->name, feature->type, {}, {}};
            step.suppressed = feature->suppressed;
            if (!feature->suppressed && core::params::is_off(model, *feature)) { // R-PRM-012 C2
                step.suppressed = true;
                step.off = core::params::condition_text(model, *feature).value_or("");
            }
            for (const auto &name : how.sizes)
                add_length(step, *feature, *part, names_of, name,
                           std::find(how.either_way.begin(), how.either_way.end(), name) != how.either_way.end());
            for (const auto &name : how.numbers)
                add_number(step, *feature, *part, names_of, name);
            if (how.read)
                how.read(step, *feature, model, plan, part->id);
            if (!gone.empty())
                step.missing = gone.named_in(json::write(json::Value{feature->params}));
            how.place(plan, std::move(step), part->id);
        }
    if (only.empty())
        return plan;
    // The one body, and those that it takes shapes from, whole or as they were after a step of theirs, and theirs: in the order of
    // the plan. A body can take from one later in the plan (a lip between two bodies), so this goes on until nothing is added.
    std::map<std::string, std::string, std::less<>> owner; // of each step, its body
    for (const auto &body : plan.bodies)
        for (const auto &step : body.steps)
            if (!is_added(step))
                owner.try_emplace(step.id, body.id);
    std::set<std::string, std::less<>> wanted{std::string(only)};
    for (std::size_t had = 0; had != wanted.size();) {
        had = wanted.size();
        for (const auto &body : plan.bodies)
            if (wanted.count(body.id) > 0)
                for (const auto &step : body.steps) {
                    wanted.insert(step.uses.begin(), step.uses.end());
                    for (const auto &after : step.after) // a step, or a step @ the body it is in
                        if (const auto at = after.find('@'); at != std::string::npos)
                            wanted.insert(after.substr(at + 1));
                        else if (const auto found = owner.find(after); found != owner.end())
                            wanted.insert(found->second);
                }
    }
    std::erase_if(plan.bodies, [&](const Body &body) { return wanted.count(body.id) == 0; });
    return plan;
}

std::string holder(const Plan &plan, std::string id) {
    for (std::size_t i = 0; i < plan.bodies.size(); ++i) {
        const auto body = std::find_if(plan.bodies.begin(), plan.bodies.end(), [&](const auto &one) { return one.id == id; });
        if (body == plan.bodies.end() || body->merged_into.empty())
            break;
        id = body->merged_into;
    }
    return id;
}

} // namespace eval
