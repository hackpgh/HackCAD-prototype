/**
 * @file
 * The wiring list of a project (R-ELEC-031, SCR-ELEC-06): every connection of the circuit that no board makes, as a wire from pin to
 * pin, with how long it has to be. It is worked out from the netlist and the model each time and kept nowhere; what the netlist keeps
 * of a wire is that a member drew it, and a length that was typed.
 */
#pragma once

#include "core/electronics/cable_plan.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/netlist.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** A wire longer than the way between its pins, at each end, for the solder joint or the plug. */
inline constexpr double WIRE_END = 20;

/** What is cut of a wire for each part of its length: a tenth more (C6). */
inline constexpr double WIRE_SPARE = 1.1;
/** The length to cut for a wire: with WIRE_SPARE, rounded up to the next 10 mm (C6). */
double with_spare(double length);

/** A connection that needs a loose wire. */
struct WireRow {
    std::string from, to; ///< Pins, as `<designator>.<number>`.
    std::string net;      ///< Its ID.
    std::string colour;   ///< As a wire on a board has it.
    bool drawn = false;   ///< Whether a member drew this wire; else the shortest one was chosen.
    bool typed = false;   ///< Whether its length was typed.
    std::optional<double> length;      ///< In mm, with both ends; nothing when a pin has no place in the model.
    std::string how;                   ///< `typed`, `faces`, `straight`, `travel`, `cable` or `chain`; empty without a length.
    std::vector<std::string> open_ended; ///< The joints between its ends that slide without a limit, which the length cannot reckon with.
    std::vector<kernel::Vec3> points;  ///< The line to draw, where the parts stand in the assembly; empty when a pin has no place.
    std::vector<kernel::Vec3> model_points; ///< The same where the parts were drawn, as the Model tab shows them.

    std::optional<double> spare() const { return length ? std::optional(with_spare(*length)) : std::nullopt; }
};

/** The list of a model. */
struct WireList {
    std::vector<WireRow> rows; ///< By net; in a net first those that a member drew.
    double length = 0, spare = 0; ///< Of all rows that have one.
    std::size_t unknown = 0;      ///< How many rows have none.
    CablePlan cables;             ///< R-ELEC-037.
};

/** Which connections need a wire, without lengths: `places` says what is where. The netlist of the model has its parts already (adopt_parts()). */
std::vector<WireRow> loose_wires(const Model &model, PinPlaces &places);

/** The list with its lengths. The last lists are remembered, so that asking again for a model that is the same costs nothing. */
std::shared_ptr<const WireList> wire_list(const Model &model, const std::function<bool()> &stop = {});

/** The pins that leave a net when the wire of a row is taken away: those on one side of it, that of `to` unless the ground or supply comes from there. */
std::vector<std::string> beyond(const Model &model, const std::vector<WireRow> &rows, std::size_t row);

/** For the parts list (C6): by colour how many wires, and the length of all with spare. */
struct WireStock {
    std::string colour;
    std::size_t count = 0, unknown = 0;
    double length = 0;
};
std::vector<WireStock> wire_stock(const WireList &list);

/** The list as a file for a spreadsheet: `wiring-list.csv`. */
std::string wiring_csv(const Model &model, const std::function<bool()> &stop = {});

} // namespace core::electronics
