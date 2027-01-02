#include "core/bodies.h"
#include "core/cam/board_commands.h"
#include "core/cam/cam.h"
#include "core/cam/choice.h"
#include "core/cam/gcode_header.h"
#include "core/cam/grip.h"
#include "core/cam/height_spot.h"
#include "core/cam/job_key.h"
#include "core/cam/machine.h"
#include "core/cam/material.h"
#include "core/cam/places_json.h"
#include "core/cam/project_board.h"
#include "core/cam/remaining.h"
#include "core/cam/side_export.h"
#include "core/cam/toolpath.h"
#include "core/cam/turn.h"
#include "core/cam/turn_view.h"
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

const char *name_of(Fit::State state) { return state == Fit::State::fits ? "fits" : state == Fit::State::large ? "large" : "unknown"; }

std::string name_of_body(const Model &model, const eval::Plan &plan, const std::string &id) {
    const auto *body = eval::body_in(plan, id);
    return body ? body_name(model, id, body->name, body->part) : id;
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

const char *name_of(Grip::State state) { return state == Grip::State::enough ? "enough" : state == Grip::State::warned ? "warned" : "open"; }

json::Value grip_json(const Grip &grip, const Frame &frame) {
    json::Array reasons, holds;
    for (const auto &one : grip.reasons)
        reasons.push_back(text(one));
    for (const auto &one : grip.obstacles)
        holds.push_back(box_json(box_in_model(one.box, frame)));
    return {json::Object{{"state", text(name_of(grip.state))}, {"text", text(grip.text)}, {"reasons", {std::move(reasons)}}, {"key", text(grip.key)}, {"confirmed", {grip.confirmed}}, {"holds", {std::move(holds)}}}};
}

json::Value setup_json(const Model &model, const Job &job, std::size_t place, const Placed &placed, const Remaining *left, const Material &material, const Machine *machine, const Stop &stop) {
    const auto &setup = job.setups[place];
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
                        {"operations", {std::move(operations)}},
                        {"workholding", to_json(setup.holding)}};
    if (left) {
        result.emplace("grip", grip_json(grip_of(model, job, place, *left, stop), left->frame(setup)));
        result.emplace("frame", frame_json(left->frame(setup)));
        result.emplace("box", box_json(left->blank));
    } else if (placed.blank)
        result.emplace("frame", frame_json(frame_of(*placed.blank, job.zero, setup.flip)));
    for (auto &note : left ? notes_of(model, job, *placed.blank, setup, stop) : std::vector<std::string>{})
        notes.push_back(text(std::move(note)));
    result.emplace("notes", json::Value{std::move(notes)});
    if (setup.height_map.on)
        result.emplace("heightZero", text(same_spot_text(job, setup.name, machine && measures_bits(*machine), model.units) + " " + spot_gone_text()));
    result.emplace("turn", turn_json(model, job, place_of(job, setup.id), placed, stop));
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
    // trace: R-ELEC-016.C8, R-CAM-038.C7
    std::string no_post = board_state_text(board_state(model, job));
    if (no_post.ends_with('.')) // the sentence around it has its own
        no_post.pop_back();
    if (no_post.empty())
        no_post = no_simulation;
    for (const auto &one : no_post.empty() ? blocking : std::vector<Blocker>{})
        no_post += (no_post.empty() ? "not ready: " : ", ") + one.name + " " + one.reason;

    // trace: R-CAM-017.C6
    if (no_post.empty())
        no_post = pin_problem(model, job, placed);

    const auto material = material_of(model, plan, job);
    const auto left = blanks_of(model, job, placed, stop);
    const auto key = key_of(job, placed, left, machine, material), post_key = post_key_of(job, key);
    // trace: R-CAM-022.C4, R-CAM-022.C6
    for (std::size_t i = 0; no_post.empty() && i < left.size(); ++i)
        if (const auto grip = grip_of(model, job, i, left[i], stop); !grip.may_post()) {
            no_post = "check what holds the blank in setup " + job.setups[i].name + ": " + grip.text;
            if (no_post.ends_with('.')) // the sentence around it has its own
                no_post.pop_back();
        }
    json::Array setups, tools;
    for (const auto &tool : job.tools)
        tools.push_back(tool_json(tool));
    for (std::size_t i = 0; i < job.setups.size(); ++i)
        setups.push_back(setup_json(model, job, i, placed, left.empty() ? nullptr : &left[i], material, machine, stop));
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
    if (board_state(model, job) != BoardState::none)
        result.emplace("board", source_json(model, job));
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

/** Whether what the panel says holds enough of the blank, in the setup that is asked for or the first one of a new job. */
json::Value planned_grip(const Model &model, const json::Value &args, const std::string &body, const Blank &blank, const Zero &zero, const Box &whole, const Stop &stop) {
    Job job;
    const auto known = std::ranges::find(model.jobs, json_fields::text_of(args, "job"), [](const auto &one) { return one->id; });
    if (known != model.jobs.end())
        job = **known;
    if (job.setups.empty())
        job.setups.push_back({.id = {}, .name = "A"});
    job.body = body;
    job.blank = blank;
    job.zero = zero;
    const auto wanted = std::ranges::find(job.setups, json_fields::text_of(args, "setup"), &Setup::id);
    const auto place = wanted == job.setups.end() ? std::size_t{0} : static_cast<std::size_t>(wanted - job.setups.begin());
    if (const auto *holding = args.member("workholding"))
        job.setups[place].holding = workholding_of(*holding);
    const auto left = remaining(model, job, whole, job.setups[place], stop);
    return grip_json(grip_of(model, job, place, left, stop), left.frame(job.setups[place]));
}

/** What the panel of a job shows while somebody fills it in: nothing of it is in the project yet. */
json::Value plan_apart(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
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
        result.emplace("grip", planned_grip(model, args, body, wanted, where, *placed.blank, stop));
    }
    return {std::move(result)};
}

bool never() { return false; }

json::Value jobs_view(const Session &session, const json::Value &args) { return jobs_apart(*session.document().snapshot(), args, &never); }
json::Value plan_view(const Session &session, const json::Value &args) { return plan_apart(*session.document().snapshot(), args, &never); }
json::Value paths_view(const Session &session, const json::Value &args) { return toolpaths(*session.document().snapshot(), args, &never); }
json::Value turn_view(const Session &session, const json::Value &args) { return setup_turn(*session.document().snapshot(), args, &never); }
json::Value export_view(const Session &session, const json::Value &args) { return side_export(*session.document().snapshot(), args, &never); }
json::Value choice_view(const Session &session, const json::Value &args) { return bit_choice(*session.document().snapshot(), args, &never); }

} // namespace

std::vector<NamedView> views() { return {{"jobs", &jobs_view, true}, {"job_plan", &plan_view}, {"bit_choice", &choice_view}, {"toolpaths", &paths_view}, {"setup_turn", &turn_view}, {"side_export", &export_view}}; }

std::vector<ApartView> apart_views() { return {{"jobs", &jobs_apart}, {"job_plan", &plan_apart}, {"bit_choice", &bit_choice}, {"toolpaths", &toolpaths}, {"setup_turn", &setup_turn}, {"side_export", &side_export}}; }

} // namespace core::cam
