#include "core/bodies.h"
#include "core/cam/cam.h"
#include "core/cam/choice.h"
#include "core/cam/machine.h"
#include "core/cam/material.h"
#include "core/cam/remaining.h"
#include "core/cam/toolpath.h"
#include "core/eval/plan.h"
#include "core/json_fields.h"
#include "core/session.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

json::Value text(std::string value) { return {std::move(value)}; }

json::Value vector_json(const kernel::Vec3 &one) { return {json::Object{{"x", {one.x}}, {"y", {one.y}}, {"z", {one.z}}}}; }

json::Value box_json(const Box &box) { return {json::Object{{"low", vector_json(box.low)}, {"high", vector_json(box.high)}}}; }

json::Value frame_json(const Frame &frame) {
    return {json::Object{{"origin", vector_json(frame.origin)}, {"x", vector_json(frame.x)}, {"y", vector_json(frame.y)}, {"z", vector_json(frame.z)}}};
}

const char *name_of(Fit::State state) { return state == Fit::State::fits ? "fits" : state == Fit::State::large ? "large" : "unknown"; }

Reach reach_of(const Machine *machine) { return machine ? Reach{.x = machine->travel[0], .y = machine->travel[1]} : Reach{}; }

std::string name_of_body(const Model &model, const eval::Plan &plan, const std::string &id) {
    const auto *body = eval::body_in(plan, id);
    return body ? body_name(model, id, body->name, body->part) : id;
}

/** The key of a job: another one as soon as anything differs that a toolpath or a simulation comes from (R-CAM-003 C6). Names and the numbers of bits are none of it. */
std::string key_of(Job job, const Placed &placed, const std::vector<Remaining> &left, const Machine *machine, const Material &material) {
    job.name.clear();
    job.material = material.id;
    for (auto &tool : job.tools) {
        tool.number = 0;
        if (tool.bit) {
            tool.bit->name.clear();
            tool.bit->drawer.clear();
            tool.bit->unknown.clear();
        }
    }
    std::ranges::sort(job.tools, {}, &Tool::id);
    for (auto &setup : job.setups) {
        setup.name.clear();
        for (auto &operation : setup.operations)
            operation.name.clear();
    }
    eval::Hasher hash;
    hash.add(json::write(to_json(job))).add(placed.part_key);
    if (placed.blank)
        hash.add(json::write(box_json(*placed.blank)));
    // Only a job that counts on a thinner blank gets another key by it; what was made of the others before stays good.
    for (const auto &one : left)
        if (!one.taken.empty() || one.doubt)
            hash.add(json::write(box_json(one.blank)));
    hash.add(machine ? json::write(to_json(*machine)) : std::string());
    return eval::text_of(hash.key());
}

/** The key of the files of a job: also another one when a bit gets another number or name, which its files say (R-CAM-008 C9). */
std::string post_key_of(const Job &job, const std::string &key) {
    eval::Hasher hash;
    hash.add(key);
    for (const auto &tool : job.tools)
        hash.add(std::to_string(tool.number)).add(tool.id).add(tool.bit ? tool.bit->name : std::string());
    return eval::text_of(hash.key());
}

/** Whether something that was made with a key is one of the job as it is now. */
const char *state_of(const json::Value *made, const std::string &job, const std::string &key) {
    const auto *kept = made ? made->member(job) : nullptr;
    return !kept ? "none" : *kept->as<std::string>() == key ? "current" : "out_of_date";
}

json::Value tool_json(const Tool &tool) {
    return {json::Object{{"number", {static_cast<double>(tool.number)}},
                         {"id", text(tool.id)},
                         {"name", text(tool.bit ? tool.bit->name : tool.id)},
                         {"kind", text(tool.bit ? kind_text(*tool.bit) : std::string())},
                         {"drawer", text(tool.bit ? tool.bit->drawer : std::string())}}};
}

/** What stands in the way of an operation: no bit, or a face or an edge that is not there any more. */
json::Value operation_json(const Model &model, const Job &job, const Operation &operation, const Material &material) {
    auto geometry = operation.geometry;
    auto problem = operation.on ? renew_geometry(model, job.body, geometry) : std::nullopt;
    const auto *tool = tool_in(job, operation.tool);
    if (operation.on && !problem && tool && tool->bit) {
        auto need = need_of(operation.type, operation.need, operation.settings, material.id, material.sheet);
        if (has_toolpath(operation.type))
            need.depth = std::nullopt; // the path says it, which knows how far the part lies below the top of the blank
        problem = harm_of(*tool->bit, need, model.units);
    }
    return {json::Object{{"id", text(operation.id)},
                         {"name", text(operation.name)},
                         {"type", text(operation.type)},
                         {"tool", text(operation.tool)},
                         {"toolNumber", {static_cast<double>(tool ? tool->number : 0)}},
                         {"toolName", text(tool && tool->bit ? tool->bit->name : operation.tool)},
                         {"on", {operation.on}},
                         {"geometry", {std::move(geometry)}},
                         {"need", {operation.need}},
                         {"settings", {operation.settings}},
                         {"state", text(problem ? "problem" : operation.tool.empty() ? "needs_bit" : "no_toolpath")},
                         {"problem", text(problem.value_or(std::string()))}}};
}

json::Value setup_json(const Model &model, const Job &job, const Setup &setup, const Placed &placed, const Remaining *left, const Material &material, const Stop &stop) {
    json::Array pins, operations, notes;
    for (const auto &pin : setup.pins)
        pins.push_back(to_json(pin));
    for (const auto &operation : setup.operations)
        operations.push_back(operation_json(model, job, operation, material));
    json::Object result{{"id", text(setup.id)},
                        {"name", text(setup.name)},
                        {"flip", text(setup.flip)},
                        {"side", text(setup.flip == "none" ? "top" : "bottom")},
                        {"pins", {std::move(pins)}},
                        {"operations", {std::move(operations)}}};
    if (left) {
        result.emplace("frame", frame_json(left->frame(setup)));
        result.emplace("box", box_json(left->blank));
    } else if (placed.blank)
        result.emplace("frame", frame_json(frame_of(*placed.blank, job.zero, setup.flip)));
    for (auto &note : left ? notes_of(model, job, *placed.blank, setup, stop) : std::vector<std::string>{})
        notes.push_back(text(std::move(note)));
    result.emplace("notes", json::Value{std::move(notes)});
    return {std::move(result)};
}

/** The one line of a job: its machine, the size of its blank and whether that fits, or what is wrong (R-CAM-001 C7). */
std::string line_of(const std::string &machine, const Machine *found, const std::string &size, const std::string &problem, Fit::State state) {
    static const std::string DOT = " \xC2\xB7 ";
    if (!found)
        return machine + DOT + "machine missing";
    const auto blocking = short_text(blockers(*found));
    auto line = machine + (size.empty() ? "" : DOT + size);
    if (!problem.empty())
        return line + DOT + "does not work: " + problem;
    if (state == Fit::State::large)
        return line + DOT + "too large";
    if (state == Fit::State::fits)
        line += DOT + "fits";
    return blocking.empty() ? line : line + DOT + "not ready: " + blocking;
}

/** The size of a blank as people read it. */
struct Texts {
    std::string size, thickness;
};
Texts texts_of(const std::optional<Box> &blank, Units units) {
    if (!blank)
        return {};
    const auto size = blank->size();
    return {.size = size_text(size.x, size.y, units), .thickness = stock::length_text(size.z, units)};
}

json::Value job_json(const Model &model, const eval::Plan &plan, const Job &job, const std::vector<Machine> &machines, const json::Value &args, const Stop &stop) {
    const auto *machine = find(machines, job.machine.id);
    const auto placed = place(model, job.body, job.blank);
    auto problem = placed.problem;
    if (problem.empty())
        problem = zero_problem(*placed.blank, job.zero).value_or(std::string());
    const auto fit = placed.blank ? fit_of(*placed.blank, reach_of(machine), job.machine.name, model.units) : Fit{};
    const auto [size, thickness] = texts_of(placed.blank, model.units);
    const auto blocking = machine ? blockers(*machine) : std::vector<Blocker>{};

    // A machine that is not ready can still be planned for and simulated; its files cannot be written (DLG-CAM-01 S3).
    const std::string no_simulation = !machine ? "machine missing" : !problem.empty() ? problem : fit.text;
    std::string no_post = no_simulation;
    for (const auto &one : no_post.empty() ? blocking : std::vector<Blocker>{})
        no_post += (no_post.empty() ? "not ready: " : ", ") + one.name + " " + one.reason;

    const auto material = material_of(model, plan, job);
    std::vector<Remaining> left;
    for (const auto &setup : job.setups)
        if (placed.problem.empty())
            left.push_back(remaining(model, job, *placed.blank, setup, stop));
    const auto key = key_of(job, placed, left, machine, material), post_key = post_key_of(job, key);
    json::Array setups, tools;
    for (const auto &tool : job.tools)
        tools.push_back(tool_json(tool));
    for (std::size_t i = 0; i < job.setups.size(); ++i)
        setups.push_back(setup_json(model, job, job.setups[i], placed, left.empty() ? nullptr : &left[i], material, stop));
    json::Object result{
        {"id", text(job.id)},
        {"name", text(job.name)},
        {"body", text(job.body)},
        {"bodyName", text(name_of_body(model, plan, job.body))},
        {"machine", {json::Object{{"id", text(job.machine.id)}, {"name", text(job.machine.name)}, {"found", {machine != nullptr}}, {"ready", {machine && blocking.empty()}}, {"short", text(short_text(blocking))}}}},
        {"blank", to_json(job.blank)},
        {"zero", to_json(job.zero)},
        {"size", text(size)},
        {"thickness", text(thickness)},
        {"fit", text(name_of(fit.state))},
        {"problem", text(problem.empty() ? fit.text : problem)},
        {"line", text(line_of(job.machine.name, machine, size, problem, fit.state))},
        {"setups", {std::move(setups)}},
        {"material", {json::Object{{"id", text(material.id)}, {"name", text(word_for(MATERIALS, material.id))}, {"stock", text(material.stock)}, {"sheet", {material.sheet}}}}},
        {"tools", {std::move(tools)}},
        {"gap", text(gap_text(job))},
        {"key", text(key)},
        {"simulation", text(state_of(args.member("simulated"), job.id, key))},
        {"postKey", text(post_key)},
        {"posted", text(state_of(args.member("posted"), job.id, post_key))},
        {"refusals", {json::Object{{"simulate", text(no_simulation)}, {"post", text(no_post)}}}}};
    if (placed.blank)
        result.emplace("box", box_json(*placed.blank));
    return {std::move(result)};
}

json::Value jobs_apart(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto machines = machines_in(args);
    const auto plan = eval::plan_of(model);
    json::Array jobs;
    for (const auto &job : model.jobs) {
        if (stop())
            return {json::Object{{"stopped", {true}}}};
        jobs.push_back(job_json(model, plan, *job, machines, args, stop));
    }
    if (stop())
        return {json::Object{{"stopped", {true}}}};
    return {json::Object{{"jobs", {std::move(jobs)}}}};
}

/** What the panel of a job shows while somebody fills it in: nothing of it is in the project yet. */
json::Value plan_apart(const Model &model, const json::Value &args, const std::function<bool()> &) {
    const auto plan = eval::plan_of(model);
    json::Array bodies;
    for (const auto &body : plan.bodies)
        if (body.merged_into.empty())
            bodies.push_back({json::Object{{"id", text(body.id)}, {"name", text(body_name(model, body.id, body.name, body.part))}}});
    auto body = json_fields::text_of(args, "body");
    if (body.empty() && !bodies.empty())
        body = json_fields::text_of(bodies.front(), "id");
    json::Object result{{"bodies", {bodies}}, {"body", text(body)}, {"margin", {usual_margin(model.units)}}};

    const auto *given = args.member("machine");
    const auto machine = given ? std::optional(machine_of(*given)) : std::nullopt;
    const auto *blank = args.member("blank"), *zero = args.member("zero");
    const auto wanted = blank ? blank_of(*blank) : Blank{.margin = usual_margin(model.units)};
    const auto where = zero ? zero_of(*zero) : Zero{};
    const auto placed = body.empty() ? Placed{.problem = "Draw a part first. A job cuts a body."} : place(model, body, wanted);
    const auto fit = placed.blank ? fit_of(*placed.blank, reach_of(machine ? &*machine : nullptr), machine ? machine->name : std::string(), model.units) : Fit{};
    auto problem = placed.problem.empty() ? zero_problem(*placed.blank, where).value_or(std::string()) : placed.problem;
    if (problem.empty())
        problem = fit.text;
    if (problem.empty() && !machine)
        problem = "Choose a machine.";
    const auto [size, thickness] = texts_of(placed.blank, model.units);
    result.emplace("size", text(size));
    result.emplace("thickness", text(thickness));
    result.emplace("fit", text(name_of(fit.state)));
    result.emplace("problem", text(problem));
    result.emplace("travel", text(machine && machine->travel[0] && machine->travel[1] ? travel_text(*machine->travel[0], *machine->travel[1], model.units) : std::string()));
    if (placed.part)
        result.emplace("part", box_json(*placed.part));
    if (placed.blank) {
        result.emplace("box", box_json(*placed.blank));
        result.emplace("frame", frame_json(frame_of(*placed.blank, where, "none")));
    }
    return {std::move(result)};
}

bool never() { return false; }

json::Value jobs_view(const Session &session, const json::Value &args) { return jobs_apart(*session.document().snapshot(), args, &never); }
json::Value plan_view(const Session &session, const json::Value &args) { return plan_apart(*session.document().snapshot(), args, &never); }
json::Value paths_view(const Session &session, const json::Value &args) { return toolpaths(*session.document().snapshot(), args, &never); }
json::Value choice_view(const Session &session, const json::Value &args) { return bit_choice(*session.document().snapshot(), args, &never); }

} // namespace

std::vector<NamedView> views() { return {{"jobs", &jobs_view, true}, {"job_plan", &plan_view}, {"bit_choice", &choice_view}, {"toolpaths", &paths_view}}; }

std::vector<ApartView> apart_views() { return {{"jobs", &jobs_apart}, {"job_plan", &plan_apart}, {"bit_choice", &bit_choice}, {"toolpaths", &toolpaths}}; }

} // namespace core::cam
