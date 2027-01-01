/**
 * The view `mill_board` (SCR-ELEC-02): what stands between a board of the project and the machine, how its job stands to it, and the
 * gaps that the bit of that job cannot cut, in the coordinates of the board.
 */
#include "core/cam/board_commands.h"
#include "core/cam/board_update.h"
#include "core/cam/copper.h"
#include "core/cam/isolate.h"
#include "core/cam/machine.h"
#include "core/cam/project_board.h"
#include "core/json_fields.h"
#include "core/cam/remaining.h"
#include "core/model.h"

#include <algorithm>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

json::Value text(std::string value) { return {std::move(value)}; }

// trace: R-ELEC-016.C7
/** The gaps that an isolation of a job leaves closed on the board as it is now. */
void add_gaps(json::Array &gaps, const Model &model, const Job &job, const Operation &operation, const MilledBoard &board, bool top) {
    const auto *tool = tool_in(job, operation.tool);
    if (!tool || !tool->bit)
        return;
    const auto isolation = isolation_in(operation.settings);
    const auto cut = isolation_width(*tool->bit, isolation.depth, model.units);
    if (!cut.problem.empty())
        return;
    for (const auto &gap : isolating(top ? board.top : board.bottom, cut.width, 1, isolation.overlap).gaps)
        gaps.push_back({json::Object{{"at", {json::Object{{"x", {gap.at.x}}, {"y", {gap.at.y}}}}},
                                     {"top", {top}},
                                     {"width", {gap.width}},
                                     {"needed", {cut.width}},
                                     {"text", text(fine_length(gap.width, model.units) + " gap, the bit needs " + fine_length(cut.width, model.units))}}});
}

/** Which side of the board looks up in a setup. */
bool looks_up(const Model &model, const Job &job, const Setup &setup, const BoardCopper &source) {
    const auto piece = workpiece_in(model, job, setup);
    return !piece || copper_side(source, *piece).top;
}

// trace: R-CAM-038.C2, R-CAM-038.C3
/** The machine of the job; without one the machine that is marked for boards, or those to choose from. */
void add_machines(json::Object &result, const std::vector<Machine> &machines, const Job *job) {
    const auto shown = [](const auto &one) { return json::Value{json::Object{{"id", text(one.id)}, {"name", text(one.name)}}}; };
    if (job) {
        result.emplace("machine", shown(job->machine));
        return;
    }
    const auto marked = std::ranges::count_if(machines, &Machine::circuit_boards);
    json::Array choices;
    for (const auto &one : machines)
        if (marked == 1 && one.circuit_boards)
            result.emplace("machine", shown(one));
        else if (marked == 0 || (marked > 1 && one.circuit_boards))
            choices.push_back(shown(one));
    if (marked != 1)
        result.emplace("choices", json::Value{std::move(choices)});
}

} // namespace

json::Value mill_board_view(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto id = json_fields::text_of(args, "layout");
    const auto layout = std::ranges::find_if(model.layouts, [&](const auto &one) { return one->id == id; });
    if (layout == model.layouts.end())
        return {json::Object{{"problem", text("There is no such board.")}}};
    json::Object result;
    const auto hindrance = hindrance_of(model, **layout, stop);
    if (stop())
        return {json::Object{{"stopped", {true}}}};
    result.emplace("errors", json::Value{static_cast<double>(hindrance.errors)});
    result.emplace("open", json::Value{static_cast<double>(hindrance.open)});
    const auto body = body_of_layout(model, id);
    result.emplace("body", text(body));
    auto problem = hindrance.problem;
    json::Array gaps, left;
    const auto wanted = json_fields::text_of(args, "job");
    const auto found = std::find_if(model.jobs.rbegin(), model.jobs.rend(), [&](const auto &one) { return wanted.empty() ? !body.empty() && one->body == body : one->id == wanted; });
    const auto *job = found == model.jobs.rend() ? nullptr : found->get();
    const bool is_other = job && job->body != body; // it is to come to this board
    add_machines(result, machines_in(args), job);
    result.emplace("state", text(!job ? "none" : !is_other && board_state(model, *job) == BoardState::current ? "current" : "out_of_date"));
    const auto source = body.empty() ? std::nullopt : board_copper(model, body);
    if (problem.empty() && source)
        problem = source->problem;
    if (job) {
        result.emplace("job", text(job->id));
        auto moved = *job;
        moved.body = body;
        if (auto said = is_other ? "The milling job " + job->name + " is not for this board yet. Update the job first." : board_state_text(board_state(model, *job)); !said.empty()) {
            result.emplace("stateText", text(std::move(said)));
            if (auto anew = anew_problem(model, moved); !anew.empty())
                result.emplace("anew", text(std::move(anew)));
        }
        if (source && source->board && source->problem.empty() && !is_other) {
            for (const auto &setup : job->setups)
                for (const auto &operation : setup.operations) {
                    if (stop())
                        return {json::Object{{"stopped", {true}}}};
                    if (operation.type == ISOLATE && operation.on)
                        add_gaps(gaps, model, *job, operation, *source->board, looks_up(model, *job, setup, *source));
                }
            left = left_json(model, *job, *source, false);
        }
    }
    if (!problem.empty())
        result.emplace("problem", text(std::move(problem)));
    result.emplace("gaps", json::Value{std::move(gaps)});
    if (!left.empty())
        result.emplace("left", json::Value{std::move(left)});
    return {std::move(result)};
}

// trace: R-CAM-038.C6, SCR-CAM-05.E1, SCR-CAM-05.S3, R-CAM-038.C13
json::Value source_json(const Model &model, const Job &job) {
    const auto state = board_state(model, job);
    json::Object result{{"state", text(state == BoardState::gone ? "gone" : state == BoardState::current ? "current" : "out_of_date")}, {"text", text(board_state_text(state))}};
    if (!job.board_changes.empty()) {
        json::Array changes;
        for (const auto &one : job.board_changes)
            changes.push_back(text(one));
        result.emplace("changes", json::Value{std::move(changes)});
    }
    if (const auto *layout = layout_of_body(model, job.body)) {
        result.emplace("layout", text(layout->id));
        return {std::move(result)};
    }
    json::Array others;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (const auto *other = layout_of_body(model, feature->id))
                others.push_back({json::Object{{"id", text(other->id)}, {"name", text(feature->name)}}});
    result.emplace("others", json::Value{std::move(others)});
    return {std::move(result)};
}

json::Array left_json(const Model &model, const Job &job, const BoardCopper &source, bool in_model) {
    json::Array result;
    auto all = not_made(model, job, source);
    if (const auto *layout = layout_of_body(model, job.body))
        std::ranges::move(unknown_copper(model, *layout), std::back_inserter(all));
    for (auto &one : all) {
        json::Object said{{"text", text(std::move(one.text))}};
        if (one.at) {
            const kernel::Vec3 flat{one.at->x, one.at->y, 0};
            const auto at = in_model ? kernel::applied(source.at, flat) : flat;
            said.emplace("at", json::Value{json::Object{{"x", {at.x}}, {"y", {at.y}}, {"z", {at.z}}}});
        }
        result.push_back({std::move(said)});
    }
    return result;
}

} // namespace core::cam
