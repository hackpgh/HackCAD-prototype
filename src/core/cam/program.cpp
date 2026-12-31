#include "core/cam/program.h"

#include "core/attach/body.h"
#include "core/cam/grip.h"
#include "core/cam/hole_place.h"
#include "core/cam/material.h"
#include "core/cam/remaining.h"
#include "core/cam/turn.h"
#include "core/cam/workpiece.h"
#include "core/eval/plan.h"
#include "core/exchange/facets.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

/** How far the picture of the part may lie beside it, in mm: a tenth of what counts as cut into it. */
constexpr double CLOSE = 0.01;
constexpr double TURN = 10;

/** A body as triangles in the coordinates of the model, without a gap: under one the bit could go into the part and nobody would see it. */
std::optional<kernel::AccurateMesh> mesh_of(const attach::Bodies &bodies, const std::string &id) {
    const auto body = bodies(id);
    if (!body)
        return {};
    // The quick mesher first; a face that it leaves open may close with the other.
    for (const bool quick : {true, false})
        if (auto made = kernel::accurate_mesh(body->shape(), CLOSE, TURN, quick); made && exchange::check_facets(made->mesh).open.empty())
            return *std::move(made);
    return {};
}

/** The round holes that the operations of a setup cut, each once. */
std::vector<Measured> measured_in(const Workpiece &piece, const Setup &setup) {
    std::vector<Measured> result;
    const HoleReader reader(piece);
    for (const auto &operation : setup.operations) {
        if (!operation.on || operation.type == "tap" || operation.type == "engrave" || operation.type == "v_carve")
            continue;
        const auto target = target_of(*piece.body, operation.geometry);
        if (!target.problem.empty())
            continue;
        std::vector<std::uint32_t> round;
        std::ranges::copy_if(target.chosen.faces, std::back_inserter(round), [&](std::uint32_t face) { return piece.faces[face - 1].form == kernel::Form::cylinder; });
        for (const auto face : round) {
            const auto found = reader.round({face}); // one that is no hole says why, and is not measured
            for (const auto &hole : found.holes)
                if (std::ranges::none_of(result, [&](const Measured &one) { return cutting::apart(one.at, hole.at) < 0.01 && std::abs(one.asked - 2 * hole.radius) < 0.001; }))
                    result.push_back({.name = operation.name, .asked = 2 * hole.radius, .at = hole.at, .level = (hole.top + hole.bottom) / 2});
        }
    }
    return result;
}

std::string doubt_text(const Setup &setup, const Doubt &doubt, Units units) {
    return "Measure the blank before setup " + setup.name + ". Nobody can say how thick it is there: between " + stock::length_text(doubt.least, units) + " and " + stock::length_text(doubt.most, units) + ". " + doubt.why;
}

// trace: R-CAM-020.C14, R-CAM-020.C16
/** The pins under a setup, and what nobody can tell about them. */
void add_pins(PlannedSetup &planned, const Model &model, const Job &job, std::size_t setup, const Placed &placed, const Workpiece &piece) {
    const double thickness = placed.blank->size().z, top = piece.blank_bottom + pin_height(thickness);
    const auto pins = standing_pins(job, setup);
    for (const auto &pin : pins) {
        const double radius = pin.diameter / 2;
        // An arc is simulated as short lines, which lie a little beside it.
        planned.obstacles.push_back({.box = {{pin.at.x - radius, pin.at.y - radius, piece.blank_bottom}, {pin.at.x + radius, pin.at.y + radius, top}}, .name = pin.name, .radius = radius, .keep = PIN_CLEAR - 0.005});
    }
    if (!pins.empty())
        planned.unknown.push_back("The pins count as standing in the lower half of the blank. " + pin_length_text(thickness, model.units));
    auto check = check_pins(model, job, setup, placed, &piece);
    if (!check.problem.empty())
        planned.unknown.push_back("The blank counts as lying exactly in its place, and nobody can tell whether it does. " + check.problem + (check.problem.ends_with('.') ? "" : "."));
    std::ranges::move(check.notes, std::back_inserter(planned.notes));
}

// trace: R-CAM-020.C15
/** As deep as an operation is meant to go below the blank. */
double lowest_of(const Operation &operation, const Toolpath &path, const Workpiece &piece) {
    if (operation.type == "pin_holes")
        return piece.blank_bottom - PIN_BELOW;
    const double through = piece.blank_bottom - BELOW;
    return path.floors.empty() ? through : std::min(through, *std::ranges::min_element(path.floors));
}

} // namespace

std::string time_text(double seconds) {
    const auto all = static_cast<long>(std::ceil(seconds));
    if (all < 60)
        return std::to_string(all) + " s";
    if (all < 3600)
        return std::to_string(all / 60) + " min" + (all % 60 ? " " + std::to_string(all % 60) + " s" : "");
    return std::to_string(all / 3600) + " h" + (all / 60 % 60 ? " " + std::to_string(all / 60 % 60) + " min" : "");
}

// trace: R-CAM-012.C6, R-CAM-012.C7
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

/** Without a machine nothing is known about how far and how fast it goes; that is said, and is no reason to stop. */
Planning program_of(const Model &model, const Job &job, const Machine *machine, PathStore &store, const Stop &stop) {
    const auto fail = [](std::string problem) { return Planning{.program = {}, .problem = std::move(problem)}; };
    const auto placed = place(model, job.body, job.blank);
    if (!placed.problem.empty())
        return fail(placed.problem);
    const auto bodies = attach::bodies_of(model);
    auto part = mesh_of(bodies, job.body);
    if (!part)
        return fail("The faces of the part do not close, so nobody could tell whether the bit cuts into it. Repair the body first.");
    Program program{.blank = *placed.blank, .part = std::move(part->mesh), .inexact = part->distance, .setups = {}, .limits = {}, .machine = job.machine.name, .units = model.units};
    if (job.blank.kind == "body") {
        auto cast = mesh_of(bodies, job.blank.body);
        if (!cast)
            return fail("The faces of the body that is the blank of this job do not close. Repair it first.");
        program.cast = std::move(cast->mesh);
    }
    if (machine) {
        program.limits = limits_of(*machine);
        for (std::size_t axis = 0; axis < program.travel.size(); ++axis)
            program.travel[axis] = usable(machine->travel[axis]);
        program.acceleration = usable(machine->acceleration);
    }
    const Shop shop{.model = model, .job = job, .material = material_of(model, eval::plan_of(model), job), .limits = program.limits, .tapping = machine && machine->tapping, .store = store, .stop = stop};
    std::vector<Refused> refused;
    for (std::size_t number = 0; number < job.setups.size(); ++number) {
        const auto &setup = job.setups[number];
        const auto left = remaining(model, job, *placed.blank, setup, stop);
        const auto piece = workpiece_in(model, job, setup, stop);
        if (stop())
            return {.program = {}, .problem = {}, .stopped = true};
        if (!piece) {
            refused.push_back({.setup = setup.id, .text = "The body of this job cannot be built or placed in its blank in setup " + setup.name + ". Repair it first."});
            continue;
        }
        PlannedSetup planned{.id = setup.id, .name = setup.name, .frame = piece->frame, .notes = notes_of(model, job, *placed.blank, setup, stop), .doubt = left.doubt ? doubt_text(setup, *left.doubt, model.units) : std::string()};
        auto grip = grip_of(model, job, number, left, stop);
        planned.obstacles = std::move(grip.obstacles);
        planned.unheld = std::move(grip.unheld);
        add_pins(planned, model, job, number, placed, *piece);
        for (const auto &operation : setup.operations) {
            if (!operation.on)
                continue;
            auto path = toolpath(shop, operation, *piece);
            if (path.stopped)
                return {.program = {}, .problem = {}, .stopped = true};
            if (auto refusal = refusal_of(operation, path); !refusal.empty()) {
                refused.push_back({.setup = setup.id, .operation = operation.id, .text = std::move(refusal)});
                continue;
            }
            const double lowest = lowest_of(operation, path, *piece);
            const auto *tool = tool_in(job, operation.tool);
            planned.operations.push_back({.id = operation.id, .name = operation.name, .type = operation.type, .bit = *tool->bit, .path = std::move(path), .lowest = lowest, .tool = tool->number});
        }
        planned.measured = measured_in(*piece, setup);
        program.setups.push_back(std::move(planned));
    }
    if (!refused.empty()) {
        auto first = refused.front().text;
        return {.program = {}, .problem = std::move(first), .refused = std::move(refused)};
    }
    return {.program = std::move(program)};
}

} // namespace core::cam
