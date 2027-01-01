#include "core/cam/board_job.h"

#include "core/cam/choice.h"
#include "core/cam/job_fields.h"
#include "core/cam/material.h"
#include "core/cam/milled_board.h"
#include "core/cam/order.h"
#include "core/cam/project_board.h"
#include "core/cam/remaining.h"
#include "core/cam/toolpath.h"
#include "core/cam/turn.h"
#include "core/eval/plan.h"
#include "core/electronics/layout.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using Problem = std::optional<Refusal>;

/** The widest pointed bit that somebody has and that cuts no wider than `most` at a depth. */
const Bit *widest_point(const std::vector<Bit> &bits, double depth, double most, Units units, double *width = nullptr) {
    const Bit *best = nullptr;
    double widest = 0;
    for (const auto &bit : bits) {
        if (bit.type != "v_bit" || !bit.owned())
            continue;
        const auto cut = isolation_width(bit, depth, units);
        if (cut.problem.empty() && cut.width <= most + GAP_GIVES && cut.width > widest) {
            best = &bit;
            widest = cut.width;
        }
    }
    if (width)
        *width = widest;
    return best;
}

/** The pointed bit that cuts the narrowest line. */
const Bit *finest_point(const std::vector<Bit> &bits, double depth, Units units) {
    const Bit *best = nullptr;
    double finest = 0;
    for (const auto &bit : bits) {
        if (bit.type != "v_bit" || !bit.owned())
            continue;
        if (const auto cut = isolation_width(bit, depth, units); cut.problem.empty() && (!best || cut.width < finest)) {
            best = &bit;
            finest = cut.width;
        }
    }
    return best;
}

/** Wider than any cut that is worth making around a trace, in mm. */
constexpr double WIDE = 1;

// trace: R-ELEC-016.C1
/** The pointed bit that a board of the project was drawn for, when somebody has it and it gets into the narrowest gap at the depth of the board. */
const Bit *planned_point(const std::vector<Bit> &bits, const Model &model, const std::string &body, double most) {
    const auto *layout = layout_of_body(model, body);
    if (!layout || !layout->board.bit || !layout->board.bit->pointed)
        return nullptr;
    const auto &wanted = *layout->board.bit;
    const auto found = std::ranges::find_if(bits, [&](const Bit &bit) {
        return bit.type == "v_bit" && bit.owned() && bit.angle && std::abs(*bit.angle - wanted.angle) < 0.5 && std::abs(bit.mm(bit.tip_width.value_or(0)) - wanted.tip) < 0.005;
    });
    if (found == bits.end() || wanted.depth < COPPER_THICKNESS + INTO_BOARD)
        return nullptr;
    const auto cut = isolation_width(*found, wanted.depth, model.units);
    return cut.problem.empty() && cut.width <= most + GAP_GIVES ? &*found : nullptr;
}

double outline_width(const Job &job) {
    for (const auto &setup : job.setups)
        for (const auto &operation : setup.operations)
            if (const auto *tool = is_outline(operation) ? tool_in(job, operation.tool) : nullptr; tool && tool->bit)
                return tool->bit->width();
    return BOARD_OUTLINE;
}

bool is_isolation(const Operation &one) { return one.type == ISOLATE; }

} // namespace

void choose_bits(const Model &model, Job &job, Setup &setup, const std::vector<Bit> &bits, const BoardCopper &source) {
    const auto piece = workpiece_in(model, job, setup);
    if (!piece)
        return;
    const auto material = material_of(model, eval::plan_of(model), job);
    for (auto &operation : setup.operations) {
        if (!operation.tool.empty())
            continue;
        const Bit *chosen = nullptr;
        if (operation.type == ISOLATE) {
            const auto gaps = narrow_gaps(copper_side(source, *piece).copper, WIDE);
            const double most = gaps.empty() ? WIDE : gaps.front().width;
            chosen = operation.settings.contains("depth") ? nullptr : planned_point(bits, model, job.body, most);
            if (chosen)
                operation.settings.emplace("depth", json::Value{layout_of_body(model, job.body)->board.bit->depth});
            else
                chosen = widest_point(bits, USUAL_ISOLATION_DEPTH, most, model.units);
            if (!chosen)
                chosen = finest_point(bits, USUAL_ISOLATION_DEPTH, model.units);
        } else {
            auto need = need_of(operation.type, operation.need, operation.settings, material.id, material.sheet);
            if (!ask_of_body(need, model, *piece, operation).empty())
                continue;
            if (is_outline(operation))
                need.narrowest = std::min(need.narrowest.value_or(BOARD_OUTLINE), BOARD_OUTLINE);
            std::vector<std::string> used;
            for (const auto &tool : job.tools)
                used.push_back(tool.id);
            if (const auto best = best_bit(bits, need, used, true, model.units))
                chosen = best->bit;
            else if (const auto *drill = operation.type == "drill" && need.hole ? nearest_drill(bits, *need.hole) : nullptr; drill && std::abs(difference_of(*drill, *need.hole)) <= DRILL_DIFFERENCE)
                chosen = drill;
        }
        if (!chosen)
            continue;
        operation.tool = chosen->id;
        tool_for(job, chosen->id).bit = *chosen;
    }
}

// trace: R-CAM-036.C2
std::optional<Refusal> give_pins(const Model &model, Job &job, const Reach &reach, double diameter, std::size_t setup) {
    auto found = new_pins(model, job, setup, diameter);
    const double needed = std::max(found.margin.value_or(0), margin_beside(diameter, outline_width(job), model.units));
    if (job.blank.kind == "margin" && job.blank.margin < needed) {
        job.blank.margin = needed;
        if (auto refused = check_blank(model, job, reach))
            return refused;
        found = new_pins(model, job, setup, diameter);
    }
    if (!found.problem.empty())
        return Refusal{std::move(found.problem)};
    job.setups[setup].pins = std::move(found.pins);
    return {};
}

// trace: R-CAM-036.C2, R-CAM-038.C4
std::vector<std::string> pins_in_board(const Model &model, const Job &job, double room) {
    std::vector<std::string> result;
    const auto source = std::ranges::all_of(job.setups, [](const Setup &one) { return one.pins.empty(); }) ? std::nullopt : board_copper(model, job.body);
    const auto placed = source ? place(model, job.body, job.blank) : Placed{};
    const auto piece = placed.blank ? workpiece_in(model, job, job.setups.front()) : std::nullopt;
    if (!piece)
        return result;
    const auto side = copper_side(*source, *piece);
    for (const auto &hole : holes_in(job, 0, *placed.blank)) {
        const double radius = hole.diameter / 2 + room;
        const auto hit = [&](const CopperShape &shape) { return distance_to(shape, hole.at) < radius; };
        if (in_part(*piece, hole.at, radius) || std::ranges::any_of(side.copper, hit) || std::ranges::any_of(side.below, hit))
            result.push_back(hole.name);
    }
    return result;
}

double pin_room(const Job &job) { return std::max(PIN_WALL, outline_width(job) + PIN_CLEAR); }

void remember_board(const Model &model, Job &job) {
    job.board_revision = board_revision(model, job.body);
    const auto source = job.board_revision.empty() ? std::nullopt : board_copper(model, job.body);
    job.board_thickness = source ? source->board->form.thickness : 0;
}

// trace: R-CAM-036.C1, R-CAM-036.C2, R-CAM-036.C4, R-CAM-036.C5, R-CAM-036.C8
std::variant<Applied, Refusal> add_board_job(Applied result, const json::Value &args) {
    auto &model = result.model;
    Job job;
    const auto number = project_commands::next_number(model, "job");
    job.id = "job-" + number;
    job.name = "Job " + number;
    job.blank.margin = usual_margin(model.units);
    job.material = "circuit_board";
    take_job(job, args);
    const auto source = board_copper(model, job.body);
    if (!source)
        return Refusal{"This part is no board with copper on it. Import the copper layers of a board first."};
    if (const auto *layout = layout_of_body(model, job.body); layout && layout->board.link)
        return Refusal{linked_problem(*layout)};
    const auto &board = *source->board;
    const auto reach = reach_in(args);
    if (auto refused = check_blank(model, job, reach))
        return *refused;
    const auto bits = library_in(args);

    const auto add_side = [&](const char *flip, const std::function<bool(const Operation &)> &wanted) {
        auto setup = new_setup(model, job);
        setup.flip = flip;
        take_holding(setup, args);
        job.setups.push_back(std::move(setup));
        const auto before = model;
        take_from_model(before, model, job, job.setups.size() - 1, wanted);
    };
    const bool both = !board.top.empty() && !board.bottom.empty();
    if (both)
        add_side("none", &is_isolation);
    add_side(board.bottom.empty() ? "none" : "x", {});
    for (auto &setup : job.setups)
        choose_bits(model, job, setup, bits, *source);
    if (both) {
        if (auto refused = give_pins(model, job, reach))
            return *refused;
        settle_pin_drilling(job, "operation-" + project_commands::next_number(model, "operation"));
        const auto holes = std::ranges::find(job.setups.front().operations, "pin_holes", &Operation::type);
        if (holes != job.setups.front().operations.end() && holes->tool.empty()) {
            const Need need{.type = "drill", .hole = USUAL_PIN};
            if (const auto best = best_bit(bits, need, {}, true, model.units)) {
                holes->tool = best->bit->id;
                tool_for(job, best->bit->id).bit = *best->bit;
            }
        }
    }
    sort_out_tools(job);
    remember_board(model, job);
    result.name = job.name;
    model.jobs.push_back(std::make_shared<const Job>(std::move(job)));
    return result;
}

const Bit *nearest_drill(const std::vector<Bit> &bits, double hole) {
    const Bit *nearest = nullptr;
    for (const auto &bit : bits)
        if (bit.type == "drill" && bit.owned() && (!nearest || std::abs(difference_of(bit, hole)) < std::abs(difference_of(*nearest, hole))))
            nearest = &bit;
    return nearest;
}

// trace: R-CAM-035.C9
std::optional<FinerCut> finer_cut(const std::vector<Bit> &bits, const Bit *now, double depth, double gap, double copper, Units units) {
    double width = 0;
    if (const auto *bit = widest_point(bits, depth, gap, units, &width))
        return FinerCut{.bit = bit, .width = width};
    const double least = copper + INTO_BOARD;
    if (!now || least >= depth)
        return {};
    const auto fits = depth_for_width(*now, gap);
    if (!fits || *fits < least)
        return {};
    // Down to a hundredth of a mm, which is what the panel shows.
    const double offered = std::max(least, std::floor(std::min(*fits, depth) * 100 + 1e-6) / 100);
    return FinerCut{.depth = offered, .width = isolation_width(*now, offered, units).width};
}

} // namespace core::cam
