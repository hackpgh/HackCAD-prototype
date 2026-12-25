/**
 * @file
 * The process of a body (R-FAB-001, as far as R-TYPE-010 needs it): how it is made, `print` among others. The document keeps
 * it in `print_setup.bodies` when it is not the default of the project type; the command `set_process` sets it and the view
 * `print_processes` says which bodies are printed and whether the Print tab is shown.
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

/** The process of a body: `ref` for a reference, else the chosen one, that of the library part it is, or the default. */
std::string process_of(const Model &model, const eval::Body &body);

/** The bodies that are printed: not combined into another, not references, with the process `print`; in history order. */
std::vector<eval::Body> printed_bodies(const Model &model);

/** Whether the Print tab is shown (R-TYPE-010 C1, C2): in a 3D print project, or when a body is printed. */
bool print_tab(const Model &model);

/** The view `print_processes`. */
json::Value read_print_processes(const Session &session, const json::Value &args);

/** The command `set_process`. */
std::vector<Command> process_commands();

} // namespace core::print
