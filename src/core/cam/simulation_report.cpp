#include "core/cam/simulation_report.h"

#include "core/cam/job_key.h"
#include "core/cam/places_json.h"
#include "core/cam/run_time.h"
#include "core/cam/toolpath.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

json::Value text(std::string value) { return {std::move(value)}; }
json::Value number(double value) { return {value}; }

const char *word_of(Trouble kind) {
    switch (kind) {
    case Trouble::gouge:
        return "gouge";
    case Trouble::uncut:
        return "uncut";
    case Trouble::rapid:
        return "rapid";
    case Trouble::too_short:
        return "too_short";
    case Trouble::clamp:
        return "clamp";
    case Trouble::travel:
        break;
    }
    return "travel";
}

const char *word_of(Section section) { return section == Section::bit ? "bit" : section == Section::shank ? "shank" : "holder"; }

json::Value remarks_json(const std::vector<Remark> &remarks) {
    json::Array all;
    for (const auto &one : remarks) {
        json::Object remark{{"text", text(one.text)}};
        if (!one.setup.empty())
            remark.emplace("setup", text(one.setup));
        if (!one.operation.empty())
            remark.emplace("operation", text(one.operation));
        all.push_back({std::move(remark)});
    }
    return {std::move(all)};
}

/** When the last step of an operation ends; changing the bit before it is a part of its time. */
double end_of(const std::vector<Step> &steps, std::size_t setup, std::size_t operation, double before) {
    const auto last = std::ranges::find_if(steps.rbegin(), steps.rend(), [&](const Step &one) { return one.setup == setup && one.operation == operation; });
    return last == steps.rend() ? before : last->end;
}

/** What holds the blank of a setup, as boxes in the model. */
json::Value holds_json(const PlannedSetup &setup) {
    json::Array holds;
    for (const auto &one : setup.obstacles)
        holds.push_back(box_json(box_in_model(one.box, setup.frame)));
    return {std::move(holds)};
}

/** The setups and operations one after the other without a gap, as the scrubber shows them (R-CAM-021 C3). */
json::Value times_json(const Program &program, const std::vector<Step> &steps) {
    json::Array setups;
    double at = 0;
    for (std::size_t s = 0; s < program.setups.size(); ++s) {
        const auto &setup = program.setups[s];
        const double begin = at;
        json::Array operations;
        for (std::size_t o = 0; o < setup.operations.size(); ++o) {
            const auto &operation = setup.operations[o];
            const double from = std::exchange(at, end_of(steps, s, o, at));
            json::Array bit;
            for (const auto &one : BitShape(operation.bit).cylinders())
                bit.push_back({json::Object{{"from", number(one.from)}, {"radius", number(one.radius)}, {"section", text(word_of(one.section))}}});
            operations.push_back({json::Object{{"id", text(operation.id)}, {"name", text(operation.name)}, {"begin", number(from)}, {"end", number(at)}, {"time", text(time_text(at - from))}, {"bit", {std::move(bit)}}}});
        }
        setups.push_back({json::Object{{"id", text(setup.id)}, {"name", text(setup.name)}, {"begin", number(begin)}, {"end", number(at)}, {"time", text(time_text(at - begin))}, {"up", vector_json(setup.frame.z)}, {"holds", holds_json(setup)}, {"operations", {std::move(operations)}}}});
    }
    return {std::move(setups)};
}

} // namespace

json::Value not_simulated(const std::string &reason) { return {json::Object{{"outcome", text("not_simulated")}, {"reason", text(reason)}}}; }

// trace: R-CAM-020.C8, R-CAM-020.C11, R-CAM-020.C12
json::Value report_of(const Program &program, const Simulation &simulation, const std::string &key) {
    if (simulation.outcome == Simulation::Outcome::not_simulated)
        return not_simulated(simulation.reason);
    json::Array findings, finished;
    for (const auto &one : simulation.findings) {
        const auto &setup = program.setups[one.setup];
        findings.push_back({json::Object{{"kind", text(word_of(one.kind))},
                                         {"setup", text(setup.id)},
                                         {"operation", text(setup.operations[one.operation].id)},
                                         {"move", number(one.move)},
                                         {"moment", number(one.moment)},
                                         {"at", vector_json(one.at)},
                                         {"around", box_json(one.around)},
                                         {"size", number(one.size)},
                                         {"text", text(one.text)}}});
    }
    for (const auto &one : simulation.finished)
        finished.push_back({json::Object{{"setup", text(one.setup)},
                                         {"name", text(one.name)},
                                         {"reached", number(one.reached)},
                                         {"asked", number(one.asked)},
                                         {"reachedText", text(stock::length_text(one.reached, program.units))},
                                         {"askedText", text(stock::length_text(one.asked, program.units))},
                                         {"off", {one.off}}}});
    const double length = simulation.steps.back().end;
    return {json::Object{{"outcome", text(simulation.outcome == Simulation::Outcome::passed ? "passed" : "findings")},
                         {"reason", text({})},
                         {"key", text(key)},
                         {"fingerprint", text(fingerprint_of(key, program))},
                         {"machine", text(program.machine)},
                         {"length", number(length)},
                         {"time", text(time_text(length))},
                         {"setups", times_json(program, simulation.steps)},
                         {"findings", {std::move(findings)}},
                         {"notes", remarks_json(simulation.notes)},
                         {"unknown", remarks_json(simulation.unknown)},
                         {"finished", {std::move(finished)}}}};
}

json::Value report_of(const Program &program, const std::vector<Step> &steps, const Moment &moment, double seconds, const std::vector<std::size_t> &tiles) {
    const auto &step = steps[moment.step];
    // The bit is changed for the operation that comes.
    const auto &whose = moment.changing && seconds > step.end && moment.step + 1 < steps.size() ? steps[moment.step + 1] : step;
    const auto &setup = program.setups[whose.setup];
    json::Array changed;
    for (const auto tile : tiles)
        changed.push_back(number(static_cast<double>(tile)));
    json::Object result{{"seconds", number(std::clamp(seconds, 0.0, steps.back().end))},
                        {"setup", text(setup.id)},
                        {"operation", text(setup.operations[whose.operation].id)},
                        {"move", number(step.number)},
                        {"begin", number(step.begin)},
                        {"end", number(step.end)},
                        {"tip", vector_json(moment.tip)},
                        {"changing", {moment.changing}},
                        {"tiles", {std::move(changed)}}};
    if (moment.step + 1 < steps.size())
        result.emplace("next", number(steps[moment.step + 1].end));
    return {std::move(result)};
}

} // namespace core::cam
