/**
 * @file
 * The process of a body (R-FAB-001): how it is made, `print` among others, and which outputs a body of that process is in
 * (R-FAB-002). The document keeps it in `print_setup.bodies` when it is not the one that the body starts with; the command
 * `set_process` sets it and the view `print_processes` says which one each body has and whether the Print tab is shown.
 */
#pragma once

#include "core/commands.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"
#include "core/session.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace core::print {

/** The processes, as files name them (R-FAB-001 C1). */
inline constexpr std::array<std::string_view, 7> PROCESSES{"print", "cut", "laser", "cnc", "cast", "bought", "ref"};

/** The process a body has when nobody chose one: by the built-in type of the project (R-FAB-001 C2). */
std::string_view default_process(const Model &model);

/**
 * The process of a body of `plan`. A reference is `ref` and a footprint `bought`, whatever was chosen. Else it is the chosen one;
 * else that of the body it was split or mirrored from (R-FAB-001 C5); else that of the library part it is (C3); else the default.
 */
std::string process_of(const Model &model, const eval::Plan &plan, const eval::Body &body);

/** Whether a member can choose the process: not for a reference or a footprint, which are changed with Insert as. */
bool is_fixed(const eval::Body &body);

/** What is made of a project, by which bodies count in it (R-FAB-002). */
enum class Output {
    files,      ///< STL, 3MF, DXF, SVG, STEP and the export by process: neither ref nor bought (C1).
    cut_lists,  ///< Cut list, lumber order, sheet layout and the plans' part pages: only cut (C2).
    plates,     ///< Plates and the estimate of the filament: only print (C3).
    checks,     ///< Checks for overlaps, and measuring: all, ref too (C4).
    parts_list, ///< The parts list: all but ref (C5).
};

/** The one rule for which bodies count in an output. Every output asks it; none has a rule of its own. */
bool counts(std::string_view process, Output output);

/** The bodies that count in an output, without those combined into another; in history order. */
std::vector<eval::Body> bodies_for(const Model &model, Output output);

/** The bodies of a model with every step, those after the rollback bar too. */
eval::Plan whole_plan(Model model);

/** Gives each body of `before` that `after` would give another process the one it had, but for those in `changed`. */
void keep_processes(const Model &before, Model &after, const std::vector<std::string> &changed = {});

/** The bodies that are printed: not combined into another, not references, with the process `print`; in history order. */
std::vector<eval::Body> printed_bodies(const Model &model);

/** Whether the Print tab is shown (R-TYPE-010 C1, C2): in a 3D print project, or when a body is printed. */
bool print_tab(const Model &model);

/** The view `print_processes`. */
json::Value read_print_processes(const Session &session, const json::Value &args);

/** The command `set_process`. */
std::vector<Command> process_commands();

} // namespace core::print
