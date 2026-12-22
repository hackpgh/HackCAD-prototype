/**
 * @file
 * The view `coach` (R-APP-017, SCR-HELP-03): what a failed step is, why it failed in plain words with the sizes that were
 * measured, what else helps, how many steps after it wait, and, when the failure depends on a size, the largest tidy size that
 * builds, found by trying it in the evaluator within a second.
 */
#include "core/history/history.h"

#include "core/eval/evaluator.h"
#include "core/kernel/kernel.h"
#include "core/naming/names.h"
#include "core/session.h"
#include "core/units.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::history {
namespace {

using Clock = std::chrono::steady_clock;

/** How long the coach looks for a size that builds (R-APP-017 C3); a little less than its second, for the rest of the work. */
constexpr auto BUDGET = std::chrono::milliseconds(900);

/** What a failure of the kernel that the coach does not know means, in plain words (C7). */
constexpr const char *GENERAL = "The modelling kernel could not make this shape with these settings. That often happens when a "
                                "size comes very close to another size of the part, or when edges meet at an odd angle.";

/** Where a feature is: its part and its place in it. */
struct Place {
    std::shared_ptr<const Part> part;
    std::size_t index = 0;
};

std::optional<Place> place_of(const Model &model, const std::string &id) {
    for (const auto &part : model.parts)
        for (std::size_t k = 0; k < part->features.size(); ++k)
            if (part->features[k]->id == id)
                return Place{.part = part, .index = k};
    return std::nullopt;
}

/** The report of every step of a model that was evaluated. */
struct Reports {
    std::vector<eval::StepReport> steps;

    /** The report of a step; of one in several bodies the one that failed. */
    const eval::StepReport *find(const std::string &id) const {
        const eval::StepReport *found = nullptr;
        for (const auto &one : steps)
            if (one.id == id && (!found || one.failure))
                found = &one;
        return found;
    }
};

/** Evaluates a model; none when it was stopped. */
std::optional<Reports> evaluate(const Model &model, const std::function<bool()> &stop, const std::string &unkept = {}) {
    std::atomic<bool> halt = stop && stop();
    if (halt)
        return std::nullopt;
    const eval::How how{.cache = eval::shared_cache(),
                        .types = eval::registry(),
                        .meshes = false,
                        .last_good = nullptr,
                        .stop = &halt,
                        .finished = [&halt, &stop](const eval::Body &, const eval::StepReport &) { halt = stop && stop(); },
                        .resolve = &naming::resolve,
                        .renew = false,
                        .steps = false,
                        .unkept = unkept};
    const auto results = eval::evaluate(eval::plan_of(model), how);
    if (!results || halt)
        return std::nullopt;
    Reports reports;
    for (const auto &body : results->bodies)
        for (const auto &step : body.steps)
            reports.steps.push_back(step);
    return reports;
}

/** The setting whose size the coach tries smaller: the largest size of a fillet or chamfer, the wall of a shell; empty for none. */
std::string size_key(const Feature &feature) {
    if (feature.type == "shell")
        return feature.params.contains("wall") ? "wall" : "";
    if (feature.type != "fillet" && feature.type != "chamfer")
        return {};
    std::string key;
    double largest = 0;
    for (const auto &[name, value] : feature.params)
        if (name.size() == 5 && name.starts_with("size") && value.as<double>() && *value.as<double>() > largest) {
            largest = *value.as<double>();
            key = name;
        }
    return key;
}

/** The model with the part of a feature ending at that feature, which has the size `value` for `key`. */
Model trial(const Model &model, const Place &place, const std::string &key, double value) {
    Model tried = model;
    auto part = std::make_shared<Part>(*place.part);
    part->features.resize(place.index + 1);
    part->marker.reset();
    auto feature = std::make_shared<Feature>(*part->features[place.index]);
    feature->params[key] = json::Value{value};
    feature->formulas.erase(key);
    part->features[place.index] = feature;
    for (auto &one : tried.parts)
        if (one->id == part->id)
            one = part;
    return tried;
}

/** Whether the step builds in a model; none when the time ran out. */
std::optional<bool> builds(const Model &model, const std::string &id, const std::function<bool()> &stop) {
    const auto reports = evaluate(model, stop, id);
    if (!reports)
        return std::nullopt;
    const auto *report = reports->find(id);
    return report && (report->state == eval::State::built || report->state == eval::State::check);
}

/** The largest multiple of the tidy step below `failing` that builds (C2); none when none does, or the time ran out (C3). */
std::optional<double> largest_that_builds(const Model &model, const Place &place, const std::string &key, double failing,
                                          const std::function<bool()> &stop) {
    const double tidy = model.units == Units::mm ? 0.5 : 25.4 / 32;
    const auto &id = place.part->features[place.index]->id;
    long low = 0; // builds, or is no size at all
    long high = static_cast<long>(std::floor((failing - 1e-9) / tidy)) + 1; // does not build
    while (high - low > 1) {
        const long middle = (low + high) / 2;
        const auto built = builds(trial(model, place, key, static_cast<double>(middle) * tidy), id, stop);
        if (!built)
            return std::nullopt;
        (*built ? low : high) = middle;
    }
    if (low == 0)
        return std::nullopt;
    return static_cast<double>(low) * tidy;
}

/** A reason without the size that it offers at its end, which the fix then gives exactly. */
std::string without_offer(const std::string &reason) {
    const auto offer = reason.rfind(" Try ");
    return offer == std::string::npos ? reason : reason.substr(0, offer);
}

std::string shown(double length, Units units) {
    return show_length(length, Display{.units = units, .machining = false}).text + (units == Units::mm ? " mm" : " in");
}

/** How many steps of the part after a feature are not built (C6). */
double later_of(const Place &place, const Reports &reports) {
    double later = 0;
    for (std::size_t k = place.index + 1; k < place.part->features.size(); ++k)
        if (const auto *after = reports.find(place.part->features[k]->id);
            after && (after->state == eval::State::not_built || after->state == eval::State::failed))
            ++later;
    return later;
}

json::Value read_coach(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto *given = args.member("feature");
    const std::string id = given && given->as<std::string>() ? *given->as<std::string>() : std::string();
    json::Object out{{"feature", {id}}};
    const auto place = place_of(model, id);
    if (!place)
        return {std::move(out)};
    const auto deadline = Clock::now() + BUDGET;
    const auto late = [&stop, deadline] { return Clock::now() > deadline || (stop && stop()); };
    const auto &feature = *place->part->features[place->index];
    out.emplace("name", feature.name);
    const auto reports = evaluate(model, stop);
    if (!reports)
        return {};
    const auto *report = reports->find(id);
    out.emplace("state", std::string(report ? eval::name(report->state) : feature.suppressed ? "suppressed" : "built"));
    if (!report || !report->failure)
        return {std::move(out)};

    const auto &failure = *report->failure;
    out.emplace("what", feature.name + " could not be built.");
    out.emplace("details", std::string(kernel::name(failure.error)) + ": " + failure.reason);
    out.emplace("other", eval::advice(failure));
    out.emplace("later", later_of(*place, *reports));
    std::optional<double> fits;
    const auto key = size_key(feature);
    if (!key.empty())
        if (const auto *failing = feature.params.at(key).as<double>())
            fits = largest_that_builds(model, *place, key, *failing, late);
    const bool known = failure.error != kernel::Error::kernel_failure;
    out.emplace("why", known ? (fits ? without_offer(failure.reason) : failure.reason) : std::string(GENERAL));
    if (fits)
        out.emplace("fix", json::Object{{"text", {"Try " + shown(*fits, model.units)}},
                                        {"value", {*fits}},
                                        {"command", {"edit_" + feature.type}},
                                        {"args", {json::Object{{"feature", {id}}, {key, {*fits}}}}}});
    return {std::move(out)};
}

json::Value read_coach_now(const Session &session, const json::Value &args) { return read_coach(*session.document().snapshot(), args, {}); }

} // namespace

std::vector<NamedView> coach_views() { return {{.name = "coach", .read = &read_coach_now, .needs_bodies = false}}; }

ReadApart coach_apart() { return &read_coach; }

} // namespace core::history
