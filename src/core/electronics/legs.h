/**
 * @file
 * The legs of a part in the holes of a proto board (R-ELEC-004): which hole each one reaches, and why a part cannot sit there. The
 * preview under the pointer and the command that puts the part down ask the same question here, so what looks right goes in.
 */
#pragma once

#include "core/electronics/holes.h"
#include "core/electronics/layout.h"
#include "core/electronics/placed.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** Where a part should go: its middle, or the hole of its first leg and, for a part with two leads, that of the second. */
struct Aim {
    std::optional<kernel::Point2> middle;
    std::string hole, to_hole;
    std::optional<double> rotation; ///< In degrees; without one a part keeps its turn, and a new one takes the first that fits.
};

/** One leg: the hole it reaches, or none, and what is wrong with it. */
struct Leg {
    std::string pin;
    std::string hole;   ///< Empty when there is none.
    kernel::Point2 at;  ///< Of that hole; without one, where the leg would be.
    std::string reason; ///< Empty for a good one, else as in Fit::reason.
};

/** How a part sits. */
struct Fit {
    std::vector<Leg> legs;
    Placement placement; ///< To keep on the layout when `reason` is empty; its spot, to draw it by, is not kept.
    std::string reason;  ///< `off_grid`, `off_board`, `hole_used`, `not_straddling`, `shorted`, `lead_span`; empty when it fits.
    std::string text;    ///< The reason in a sentence that names the part (UXR-ELEC-003).
    std::optional<double> span; ///< Between the leads of a part with two of them, in holes.
};

/** Whether both leads can be bent to where the holes are. */
bool has_bent_leads(const library::Electronic &part);

/** Whether all legs are through holes, and match holes 2.54 mm apart with a little bending. */
bool stands_on_grid(const library::Electronic &part);

/** Whether the legs stand in more than one row and more than one column, as those of a chip do. */
bool two_rows(const library::Electronic &part);

/** How a part of the circuit would sit; nothing when the library has no footprint of it. */
std::optional<Fit> fit(const Model &model, const Layout &layout, const std::string &designator, const Aim &aim);

/** Between the two leads of a placement that has two, in holes; nothing for other parts. */
std::optional<double> span_of(const Model &model, const Holes &holes, const Placement &placement);

/** Where the hole of each pad of a part's footprint is, in their order; nothing for a pad whose pin is in no hole of the board. */
std::vector<std::optional<kernel::Point2>> pad_holes(const library::Electronic &part, const Holes &holes, const Placement &placement);

/** A placement with the spot at which its body is drawn: between its leads, or where its legs fit the holes best. */
Placement with_spot(const Model &model, const Holes &holes, Placement placement);

} // namespace core::electronics
