/**
 * @file
 * What shells are told of rebuilds.
 */
#include "core/eval/views.h"

#include "core/naming/words.h"
#include "core/schema.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace eval {
namespace {

json::Value number(std::uint64_t value) { return {static_cast<double>(value)}; }

json::Value texts(const std::vector<std::string> &list) {
    json::Array result;
    for (const auto &one : list)
        result.push_back({one});
    return {std::move(result)};
}

json::Value to_json(const StepReport &step) {
    json::Object values;
    for (const auto &[name, value] : step.values)
        values.emplace(name, json::Value{value});
    json::Object result{{"id", {step.id}}, {"name", {step.name}}, {"state", {std::string(name(step.state))}},
                        {"values", {std::move(values)}}};
    if (step.failure) {
        result.emplace("error", json::Value{std::string(kernel::name(step.failure->error))});
        result.emplace("reason", json::Value{step.failure->reason});
        result.emplace("advice", json::Value{advice(*step.failure)});
    }
    if (!step.check.empty())
        result.emplace("reason", json::Value{step.check});
    if (!step.waits_for.empty())
        result.emplace("waitsFor", json::Value{step.waits_for});
    if (!step.off.empty())
        result.emplace("off", json::Value{step.off});
    if (!step.because.empty())
        result.emplace("because", json::Value{step.because});
    json::Array parts;
    for (const auto &pick : step.picks) {
        json::Array candidates;
        for (const auto &one : pick.outcome.candidates)
            candidates.push_back({json::Object{{"path", {one.path}}, {"what", {naming::words(pick.reference.part, one.path)}}, {"score", {one.score}}}});
        json::Object part{{"kind", {std::string(naming::name(pick.reference.part))}},
                          {"path", {pick.reference.path}},
                          {"what", {naming::words(pick.reference.part, pick.reference.path)}},
                          {"state", {std::string(naming::name(pick.outcome.state))}},
                          {"candidates", {std::move(candidates)}}};
        if (!pick.outcome.reason.empty())
            part.emplace("reason", pick.outcome.reason);
        parts.push_back({std::move(part)});
    }
    if (!parts.empty())
        result.emplace("references", json::Value{std::move(parts)});
    if (step.unnamed > 0)
        result.emplace("unnamed", json::Value{static_cast<double>(step.unnamed)});
    if (step.tolerance > 0)
        result.emplace("tolerance", json::Value{step.tolerance});
    return {std::move(result)};
}

} // namespace

json::Value to_json(const Event &event) {
    json::Object result{{"schema", {static_cast<double>(schema::version())}}, {"job", number(event.job)},
                        {"revision", number(event.revision)}};
    const char *type = "rebuild_started";
    switch (event.kind) {
    case Event::Kind::started: result.emplace("steps", number(event.steps)); break;
    case Event::Kind::cancelled: type = "rebuild_cancelled"; break;
    case Event::Kind::step:
        type = "rebuild_step";
        result.emplace("body", json::Value{event.body});
        result.emplace("feature", json::Value{event.step});
        result.emplace("state", json::Value{std::string(name(event.state))});
        break;
    case Event::Kind::ended:
        type = "rebuild_ended";
        result.emplace("changed", texts(event.changed));
        result.emplace("removed", texts(event.removed));
        result.emplace("evaluated", number(event.evaluated));
        result.emplace("milliseconds", number(static_cast<std::uint64_t>(event.time.count())));
        break;
    }
    result.emplace("type", json::Value{std::string(type)});
    return {std::move(result)};
}

json::Value read_rebuild(const Worker &worker, json::Value sketches) {
    const auto &shown = *worker.shown();
    json::Array bodies;
    for (const auto &body : shown.bodies) {
        json::Array steps;
        for (const auto &step : body.steps)
            steps.push_back(to_json(step));
        json::Object one{{"id", {body.id}}, {"part", {body.part}}, {"upToDate", {body.up_to_date}},
                         {"shown", {body.mesh != nullptr}}, {"steps", {std::move(steps)}}};
        if (!body.up_to_date)
            one.emplace("failed", json::Value{body.failed});
        if (!body.name.empty()) // R-FEAT-022 C2
            one.emplace("name", json::Value{body.name});
        if (!body.material.empty()) // R-FEAT-033 C3
            one.emplace("material", json::Value{body.material});
        bodies.push_back({std::move(one)});
    }
    return {json::Object{{"running", {worker.busy()}}, {"job", number(shown.job)}, {"revision", number(shown.revision)},
                         {"bodies", {std::move(bodies)}}, {"sketches", std::move(sketches)}}};
}

} // namespace eval
