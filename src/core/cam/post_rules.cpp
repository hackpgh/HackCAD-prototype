#include "core/cam/post_rules.h"

#include "core/cam/board_job.h"
#include "core/cam/cut_before.h"
#include "core/cam/grip.h"
#include "core/cam/height_spot.h"
#include "core/cam/job_key.h"
#include "core/cam/placement.h"
#include "core/cam/project_board.h"
#include "core/cam/touch_off.h"
#include "core/cam/turn.h"
#include "core/json_fields.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

std::string with_stop(std::string text) {
    if (!text.empty() && !text.ends_with('.'))
        text += '.';
    return text;
}

/** Collects the reasons, with one function for each thing that is looked at. */
class Rules {
  public:
    Rules(const Checked &checked, const Stop &stop) : checked_(checked), stop_(stop) {}

    std::vector<Reason> all(Proof *proof) {
        board();
        place_and_grip();
        operations();
        if (checked_.planning.program)
            program(*checked_.planning.program);
        simulation(proof);
        machine();
        return std::move(reasons_);
    }

  private:
    void add(Reason reason) { reasons_.push_back(std::move(reason)); }

    // trace: R-ELEC-016.C8, R-CAM-038.C7
    /** Nothing is written for a board that was changed or deleted after its job was made. */
    void board() {
        const auto state = board_state(checked_.model, checked_.job);
        if (state == BoardState::out_of_date || state == BoardState::gone)
            add({.code = state == BoardState::gone ? "board_gone" : "job_out_of_date", .text = with_stop(board_state_text(state))});
        if (const auto *layout = layout_of_body(checked_.model, checked_.job.body); layout && layout->board.link)
            add({.code = "board_linked", .text = linked_problem(*layout)});
    }

    // trace: R-CAM-023.C7, R-CAM-022.C4
    void place_and_grip() {
        const auto &job = checked_.job;
        const auto placed = cam::place(checked_.model, job.body, job.blank);
        if (!placed.problem.empty() || !placed.blank) {
            add({.code = "placement", .text = with_stop(placed.problem)});
            return;
        }
        if (const auto problem = zero_problem(*placed.blank, job.zero))
            add({.code = "placement", .text = with_stop(*problem)});
        if (checked_.machine)
            if (const auto fit = fit_of(*placed.blank, reach_of(checked_.machine), job.machine.name, checked_.model.units); fit.state == Fit::State::large)
                add({.code = "placement", .text = with_stop(fit.text)});
        if (const auto problem = pin_problem(checked_.model, job, placed); !problem.empty())
            add({.code = "pins", .text = with_stop(problem)});
        // trace: R-CAM-036.C2, R-CAM-038.C4, R-CAM-038.C14
        // A pin in the waste of an ordinary part is meant; a hole through a board never is, however it came there.
        for (const auto &pin : pins_in_board(checked_.model, job))
            add({.code = "pins", .text = "The hole for " + pin + " goes through the board. Put the pins beside it."});
        const auto left = blanks_of(checked_.model, job, placed, stop_);
        for (std::size_t i = 0; i < left.size(); ++i)
            if (const auto grip = grip_of(checked_.model, job, i, left[i], stop_); !grip.may_post())
                add({.code = "grip", .text = "Nobody has confirmed what holds the blank in setup " + job.setups[i].name + ": " + with_stop(grip.text), .setup = job.setups[i].id});
    }

    // trace: R-CAM-023.C5, R-CAM-023.C6
    void operations() {
        const auto &planning = checked_.planning;
        for (const auto &one : planning.refused)
            add({.code = "operation", .text = with_stop(one.text), .setup = one.setup, .operation = one.operation});
        if (!planning.program && planning.refused.empty() && reasons_.empty())
            add({.code = "placement", .text = with_stop(planning.problem.empty() ? "The paths of this job were not worked out" : planning.problem)});
        for (const auto &setup : checked_.job.setups) {
            if (std::ranges::none_of(setup.operations, &Operation::on))
                add({.code = "empty_setup", .text = "Setup " + setup.name + " has nothing to cut. Add an operation to it, or delete the setup.", .setup = setup.id});
            for (const auto &operation : setup.operations)
                if (operation.on)
                    typed(setup, operation);
        }
    }

    void typed(const Setup &setup, const Operation &operation) {
        const auto typed = typed_in(operation.settings);
        const std::array<std::pair<const char *, std::optional<double>>, 3> values{{{"feed", typed.feed}, {"plunge feed", typed.plunge}, {"spindle speed", typed.speed}}};
        for (const auto &[name, value] : values)
            if (value && !(std::isfinite(*value) && *value > 0))
                add({.code = "number", .text = operation.name + " in setup " + setup.name + " has a " + name + " that is not over 0. Type another one.", .setup = setup.id, .operation = operation.id});
    }

    void program(const Program &program) {
        for (std::size_t i = 0; i < program.setups.size(); ++i) {
            const auto &setup = program.setups[i];
            if (!setup.doubt.empty())
                add({.code = "thickness", .text = with_stop(setup.doubt), .setup = setup.id});
            for (std::size_t j = 0; j < setup.operations.size(); ++j) {
                const auto &operation = setup.operations[j];
                numbers(setup, operation);
                for (const auto &one : operation.path.blocks)
                    add({.code = "copper", .text = operation.name + " in setup " + setup.name + ": " + with_stop(one), .setup = setup.id, .operation = operation.id});
                levels(program, i, operation);
                if (std::ranges::none_of(checked_.steps, [&](const Step &step) { return step.setup == i && step.operation == j && !step.linking; }))
                    add({.code = "operation", .text = operation.name + " in setup " + setup.name + " has a toolpath without a move. Change it, or switch it off.", .setup = setup.id, .operation = operation.id});
                if (operation.type == "tap" && checked_.machine)
                    tap(setup, operation);
            }
        }
        if (!checked_.machine || checked_.steps.empty() || !usable(checked_.machine->travel[2]))
            return;
        const Course course{.program = program, .steps = checked_.steps, .machine = *checked_.machine, .dry_run = checked_.dry_run};
        for (std::size_t i = 0; i < program.setups.size(); ++i)
            height(course, i);
    }

    // trace: R-CAM-037.C11, R-CAM-037.C12
    /** A map that cannot be used, or one of a machine that turns its readings into other heights now. */
    void levels(const Program &program, std::size_t index, const Planned &operation) {
        const auto &setup = program.setups[index];
        const auto refuse = [&](const std::string &why) { add({.code = "height_map", .text = operation.name + " in setup " + setup.name + " follows the height map. " + why, .setup = setup.id, .operation = operation.id}); };
        if (!operation.path.unlevelled.empty())
            return refuse(operation.path.unlevelled);
        if (!operation.path.level || !checked_.machine)
            return;
        const auto place = std::ranges::find(checked_.job.setups, setup.id, &Setup::id);
        const auto kept = json_fields::text_of(json::Value{place->height_map.measured_for}, "reading");
        if (kept != reading_key(*checked_.machine))
            return refuse("The units, directions or scales of " + checked_.machine->name + " were changed after the heights were measured. Measure all points again.");
        // trace: R-CAM-037.C23
        if (const auto fault = cut_away_fault(CutBefore(program, checked_.job, index), setup, place->height_map); !fault.empty())
            return refuse(fault);
        // trace: R-CAM-037.C21
        double radius = 0;
        for (const auto &one : setup.operations)
            radius = std::max(radius, one.bit.width() / 2);
        if (const auto fault = spot_fault(program, index, radius); !fault.empty())
            refuse(fault);
    }

    // trace: R-CAM-023.C6
    void numbers(const PlannedSetup &setup, const Planned &operation) {
        const auto &numbers = operation.path.numbers;
        const auto limits = checked_.machine ? limits_of(*checked_.machine) : Limits{};
        struct Value {
            const char *name;
            std::optional<double> value, lowest, highest;
            const char *unit;
        };
        for (const auto &one : std::array<Value, 3>{{{"feed", numbers.feed, {}, limits.feed_xy, " mm/min"}, {"plunge feed", numbers.plunge, {}, limits.feed_z, " mm/min"}, {"spindle speed", numbers.speed, limits.lowest, limits.highest, " rpm"}}}) {
            const auto wrong = [&](const std::string &how) {
                add({.code = "number", .text = "The " + std::string(one.name) + " of " + operation.name + " in setup " + setup.name + " " + how, .setup = setup.id, .operation = operation.id});
            };
            const auto shown = [&](double value) { return stock::decimals(value) + one.unit; };
            if (!one.value || !std::isfinite(*one.value) || *one.value <= 0)
                wrong("is missing or not over 0.");
            else if (one.highest && *one.value > *one.highest + 1e-6)
                wrong("is " + shown(*one.value) + ", and the machine goes up to " + shown(*one.highest) + ".");
            else if (one.lowest && *one.value < *one.lowest - 1e-6)
                wrong("is " + shown(*one.value) + ", and the machine starts at " + shown(*one.lowest) + ".");
        }
    }

    // trace: R-CAM-013.C6
    void tap(const PlannedSetup &setup, const Planned &operation) {
        const auto &machine = *checked_.machine;
        if (!machine.tapping || machine.control != "gcode" || !has_block(machine.dialect, "spindle_reverse"))
            add({.code = "tap_reversal", .text = operation.name + " in setup " + setup.name + " cuts a thread, and this machine cannot turn its spindle backwards by itself: the tap would break. Cut the thread by hand and switch the operation off.", .setup = setup.id, .operation = operation.id});
    }

    // trace: R-CAM-024.C5, R-CAM-027.C10, R-CAM-027.C11
    void height(const Course &course, std::size_t setup) {
        const double needed = height_needed(course, setup), there = *checked_.machine->travel[2];
        if (needed <= there)
            return;
        const auto shown = [&](double value) { return stock::length_text(value, checked_.model.units); };
        const auto &one = course.program.setups[setup];
        add({.code = "z_travel",
             .text = (course.dry_run ? "The dry run of setup " : "Setup ") + one.name + " needs " + shown(needed) + " of travel up and down, and " + checked_.machine->name + " has " + shown(there) + ". Use lower clamps, a thinner blank or shallower cuts.",
             .setup = one.id,
             .value = "travel along Z"});
    }

    // trace: R-CAM-023.C1, R-CAM-023.C2
    void simulation(Proof *proof) {
        const auto old = [&] { add({.code = "old_simulation", .text = "The job was changed after it was simulated. Simulate again."}); };
        if (!proof || proof->outcome == Simulation::Outcome::not_simulated) {
            add({.code = "no_simulation", .text = "This job has not been simulated to its end. Simulate it first."});
            return;
        }
        if (!checked_.planning.program || proof->key != key_of(checked_.model, checked_.job, checked_.machine, stop_) || proof->fingerprint != fingerprint_of(proof->key, *checked_.planning.program)) {
            old();
            return;
        }
        const auto &program = *checked_.planning.program;
        for (const auto &one : proof->findings) {
            const auto &setup = program.setups.at(one.setup);
            const auto &operation = setup.operations.at(one.operation);
            add({.code = "finding", .text = operation.name + " in setup " + setup.name + ": " + with_stop(one.text), .setup = setup.id, .operation = operation.id, .moment = one.moment});
        }
        if (proof->outcome == Simulation::Outcome::findings && proof->findings.empty())
            old(); // never passed
        if (!checked_.machine || !proof->playback || checked_.steps.empty()) {
            if (!proof->playback)
                old();
            return;
        }
        const Course course{.program = program, .steps = checked_.steps, .machine = *checked_.machine, .dry_run = checked_.dry_run};
        for (auto &one : cut_away(course, checked_.job, *proof->playback))
            add({.code = "zero_cut_away", .text = std::move(one.text), .setup = std::move(one.setup), .operation = std::move(one.operation)});
    }

    // trace: R-CAM-023.C3, R-CAM-023.C4
    void machine() {
        if (!checked_.machine) {
            add({.code = "machine_missing", .text = "The machine " + checked_.job.machine.name + " of this job is not in the list of machines. Choose another one."});
            return;
        }
        for (const auto &one : blockers(*checked_.machine))
            add({.code = "machine_not_ready", .text = blocker_text(one), .value = one.name});
        if (const auto problem = template_problem(*checked_.machine))
            add({.code = "template", .text = "The commands of " + checked_.machine->name + " cannot be used: " + with_stop(*problem), .value = "template"});
    }

    std::string blocker_text(const Blocker &one) const {
        const auto &name = checked_.machine->name;
        if (one.name == "bit-change block" && one.reason == "missing")
            return "The bit-change commands of " + name + " have not been set up.";
        return name + " is not set up: " + one.name + (one.reason == "missing" ? " is missing." : ": " + with_stop(one.reason));
    }

    const Checked &checked_;
    const Stop &stop_;
    std::vector<Reason> reasons_;
};

} // namespace

// trace: R-CAM-023.C8, R-CAM-023.C10
std::vector<Reason> reasons_against(const Checked &checked, Proof *proof, const Stop &stop) { return Rules(checked, stop).all(proof); }

} // namespace core::cam
