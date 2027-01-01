/**
 * @file
 * Named fits (R-FEAT-023): the gap of Clearance, Running, Slip and Press, where it comes from, and the size it gives.
 *
 * A fit is kept as its name and the body of the part that goes in, never as the number (C4): the gap is looked up whenever
 * the plan is made, so a changed printer, machine or gap rebuilds every use (C5).
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <string_view>

namespace features {

/** The fits a member chooses from (SCR-MODEL-09 E2). */
enum class Fit { clearance, running, slip, press };

/** The fit with a name as files have it, such as `slip`; nothing for another name. */
std::optional<Fit> fit_named(std::string_view name);

/** The name of a fit as files have it. */
std::string_view name(Fit fit);

/** The name of a fit as people read it, such as `Slip`. */
std::string_view label(Fit fit);

/** How a fit feels, such as `slides in by hand`. */
std::string_view feel(Fit fit);

/** The name of its gap among the values of a printer, a machine or a stock, such as `slip` (`printer.slip`). */
std::string_view gap_name(Fit fit);

/** The built-in gap when no printer is chosen (C3, C7): clear 0.25, run 0.22, slip 0.2, press 0.05 mm. */
double built_in(Fit fit);

/** What a gap is and where it comes from. */
struct Gap {
    double value = 0;   ///< mm per side; of Press what the diameter or width loses.
    std::string from;   ///< `default`, `printer`, `machine` or `stock`.
    std::string source; ///< As the panel says it (E7), such as `Built-in default · Choose a printer`.
    std::string tested; ///< The date of the test fit that set it; empty when none did.
};

/** Whether the parts of a project are made on its machine: a machining project that has one (C6). */
bool on_machine(const core::Model &model);

/**
 * The gap of a fit for a part of a project (C1, C3, C6, C7): that of its stock where the stock has one, else that of the
 * machine for a part made on one, else that of the printer, else the built-in one.
 * @param part the part the opening is made in; null for none
 */
Gap gap_of(const core::Model &model, const core::Part *part, Fit fit);

/** A setting of the printer of the project, or what it is without one. */
double printer_value(const core::Model &model, const std::string &name, double otherwise);

/** The size of the opening for a part of this size (C1, C2): two gaps more, or for Press the gap less. */
double fitted(double size, Fit fit, double gap);

/** The diameter of a round part: of its largest round face; nothing when it has none, as a square bar. */
std::optional<double> round_size(const kernel::Shape &shape);

/** A number as people read it: at most three decimals, without trailing zeros, such as `10.4`. */
std::string number_text(double value);

/** The sum the panel shows (C8), such as `Ø10 + 0.2 per side = Ø10.4` or `Ø22 − 0.05 = Ø21.95`; `round` gives the Ø. */
std::string sum_text(double size, Fit fit, double gap, bool round);

} // namespace features
