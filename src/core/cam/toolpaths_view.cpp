/**
 * The view `toolpaths`: where the bit goes in every operation of a job, in the model, for the picture; what stays because the bit
 * does not get there; and why the files of the job cannot be written yet. It is read beside the window (R-CAM-012 C3).
 */
#include "core/cam/cam.h"
#include "core/cam/machine.h"
#include "core/cam/proposals.h"
#include "core/cam/remaining.h"
#include "core/cam/toolpath.h"
#include "core/eval/plan.h"
#include "core/json_fields.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

/** How far the picture of an arc may lie beside it, in mm. */
constexpr double DRAWN = 0.02;

json::Value text(std::string value) { return {std::move(value)}; }

const char *word_of(Progress progress) {
    switch (progress) {
    case Progress::ready:
        return "ready";
    case Progress::problem:
        return "problem";
    case Progress::needs_bit:
        return "needs_bit";
    case Progress::off:
        return "off";
    case Progress::not_built:
        break;
    }
    return "not_built";
}

/** A time as people read it: `45 s`, `3 min 20 s`, `1 h 5 min`. */
std::string time_text(double seconds) {
    const auto all = static_cast<long>(std::ceil(seconds));
    if (all < 60)
        return std::to_string(all) + " s";
    if (all < 3600)
        return std::to_string(all / 60) + " min" + (all % 60 ? " " + std::to_string(all % 60) + " s" : "");
    return std::to_string(all / 3600) + " h" + (all / 60 % 60 ? " " + std::to_string(all / 60 % 60) + " min" : "");
}

/** Collects the lines of the paths: one goes on for as long as the bit cuts, or does not (R-CAM-009 C10). */
class Lines {
  public:
    explicit Lines(const Frame &frame) : frame_(frame) {}

    void add(const Path &path) {
        cutting::Point at;
        double z = 0;
        bool first = true;
        std::optional<bool> was_cutting;
        for (const auto &move : path.moves) {
            const bool now = move.motion != Motion::rapid;
            if (!first && was_cutting != now) {
                close(was_cutting.value_or(now));
                put(at.x, at.y, z);
            } else if (first) {
                put(move.to.x, move.to.y, move.z);
            }
            was_cutting = now;
            if (!first)
                walk(at, z, move);
            first = false;
            at = move.to;
            z = move.z;
        }
        close(was_cutting.value_or(false));
    }

    json::Array cuts, above;

  private:
    void put(double x, double y, double z) {
        const auto point = frame_.in_model({x, y, z});
        for (const double value : {point.x, point.y, point.z})
            line_.push_back({std::round(value * 1e4) / 1e4});
    }
    void walk(cutting::Point at, double z, const Move &move) {
        const auto off = at - move.centre;
        const double radius = std::hypot(off.x, off.y);
        const double step = radius > DRAWN ? 2 * std::acos(1 - DRAWN / radius) : 1;
        const int steps = move.sweep == 0 ? 1 : std::max(1, static_cast<int>(std::ceil(std::abs(move.sweep) / step)));
        const double from = std::atan2(off.y, off.x);
        for (int i = 1; i < steps; ++i) {
            const double part = static_cast<double>(i) / steps, angle = from + move.sweep * part;
            put(move.centre.x + radius * std::cos(angle), move.centre.y + radius * std::sin(angle), z + (move.z - z) * part);
        }
        put(move.to.x, move.to.y, move.z);
    }
    void close(bool cutting) {
        if (line_.size() > 3)
            (cutting ? cuts : above).push_back({std::move(line_)});
        line_ = {};
    }

    const Frame &frame_;
    json::Array line_;
};

std::string counted(std::size_t count, const char *one, const char *many) { return std::to_string(count) + " " + (count == 1 ? one : many); }

// trace: R-CAM-010.C7
void put_unreached(json::Object &result, const Toolpath &path, const Frame &frame, double z, Units units) {
    json::Array places;
    std::size_t corners = 0;
    std::optional<double> narrowest;
    for (const auto &one : path.unreached) {
        corners += one.corner ? 1 : 0;
        if (!one.corner)
            narrowest = std::min(narrowest.value_or(one.width), one.width);
        const auto width = stock::length_text(one.width, units);
        const auto at = frame.in_model({one.at.x, one.at.y, z});
        places.push_back({json::Object{{"at", {json::Object{{"x", {at.x}}, {"y", {at.y}}, {"z", {at.z}}}}},
                                       {"width", {one.width}},
                                       {"corner", {one.corner}},
                                       {"text", text(!one.corner        ? "This place is only " + width + " wide."
                                                     : one.width > 0.1 ? "This corner needs a bit of " + width + " or smaller."
                                                                       : "This corner is sharp. A round bit always leaves some material in it.")}}});
    }
    const auto narrow = path.unreached.size() - corners;
    std::string said;
    if (narrow)
        said = "The bit does not fit in " + counted(narrow, "narrow place", "narrow places") + ". The narrowest is " + stock::length_text(*narrowest, units) + " wide.";
    if (corners)
        said += (said.empty() ? "" : " ") + ("The bit does not fit in " + counted(corners, "corner", "corners") + ".");
    result.emplace("unreached", json::Value{std::move(places)});
    result.emplace("cannotReach", text(said));
}

json::Value operation_json(const Operation &operation, const Toolpath &path, const Frame &frame, Units units) {
    Lines lines(frame);
    for (const auto &one : path.paths)
        lines.add(*one);
    json::Array warnings;
    for (const auto &one : path.warnings)
        warnings.push_back(text(one));
    json::Object result{{"id", text(operation.id)},
                        {"state", text(word_of(path.progress))},
                        {"problem", text(path.problem)},
                        {"warnings", {std::move(warnings)}},
                        {"cuts", {std::move(lines.cuts)}},
                        {"above", {std::move(lines.above)}},
                        {"layers", {static_cast<double>(path.layers)}},
                        {"tabs", {static_cast<double>(path.tabs)}}};
    if (path.progress == Progress::ready) {
        result.emplace("depth", json::Value{path.depth});
        result.emplace("depthText", text(stock::length_text(path.depth, units)));
        if (path.seconds) {
            result.emplace("seconds", json::Value{*path.seconds});
            result.emplace("time", text(time_text(*path.seconds)));
        }
    }
    put_unreached(result, path, frame, path.floors.empty() ? 0 : path.floors.back(), units);
    return {std::move(result)};
}

// trace: R-CAM-012.C6, R-CAM-012.C7
/** Why the files of a job cannot be written because of an operation; empty when it does not stand in the way. */
std::string refusal_of(const Operation &operation, const Toolpath &path) {
    switch (path.progress) {
    case Progress::off:
        return {};
    case Progress::problem:
        return operation.name + ": " + path.problem;
    case Progress::needs_bit:
        return operation.name + " needs a bit.";
    case Progress::not_built:
        return operation.name + " has no toolpath yet.";
    case Progress::ready:
        break;
    }
    return path.seconds ? std::string() : operation.name + " has no feed. Enter the chip load of its bit in the tool library.";
}

/** One job with the paths of its operations; nothing when it was stopped. */
std::optional<json::Value> job_json(const Model &model, const eval::Plan &plan, const Job &job, const Machine *machine, const std::function<bool()> &stop) {
    const auto placed = place(model, job.body, job.blank);
    const Shop shop{.model = model, .job = job, .material = material_of(model, plan, job), .limits = machine ? limits_of(*machine) : Limits{}, .tapping = machine && machine->tapping, .store = paths(), .stop = stop};
    json::Array setups;
    std::string refusal;
    for (const auto &setup : job.setups) {
        if (stop())
            return {};
        const auto piece = workpiece_in(model, job, setup, stop);
        if (stop())
            return {};
        json::Array operations, other_side;
        for (const auto &operation : setup.operations) {
            Toolpath path;
            if (piece)
                path = toolpath(shop, operation, *piece);
            else if (operation.on)
                path = {.progress = Progress::problem, .problem = placed.problem.empty() ? "The body of this job cannot be built now. Repair it first." : placed.problem};
            else
                path.progress = Progress::off;
            if (path.stopped)
                return {};
            if (refusal.empty())
                refusal = refusal_of(operation, path);
            operations.push_back(operation_json(operation, path, piece ? piece->frame : Frame{}, model.units));
        }
        std::size_t missing = 0;
        if (piece) {
            auto found = proposals(model, job, setup, *piece);
            missing = found.operations.size();
            for (auto &one : found.other_side)
                other_side.push_back(text(std::move(one)));
        }
        setups.push_back({json::Object{{"id", text(setup.id)}, {"operations", {std::move(operations)}}, {"otherSide", {std::move(other_side)}}, {"missing", {static_cast<double>(missing)}}}});
    }
    return json::Value{json::Object{{"id", text(job.id)}, {"refusal", text(refusal)}, {"setups", {std::move(setups)}}}};
}

} // namespace

json::Value toolpaths(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto wanted = json_fields::text_of(args, "job");
    const auto machines = machines_in(args);
    const auto plan = eval::plan_of(model);
    json::Array jobs;
    for (const auto &job : model.jobs) {
        if (!wanted.empty() && job->id != wanted)
            continue;
        auto one = job_json(model, plan, *job, find(machines, job->machine.id), stop);
        if (!one)
            return {json::Object{{"stopped", {true}}}};
        jobs.push_back(*std::move(one));
    }
    return {json::Object{{"jobs", {std::move(jobs)}}}};
}

} // namespace core::cam
