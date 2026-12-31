/**
 * @file
 * The rule for emergency stops (R-ELEC-035): pressing one has to break the current of every motor by itself, or through a relay whose
 * coil gets its current through it, so that it works even if the program has crashed. The rule follows the wires of the netlist and what
 * the library says of the pins (library::POWERS). It helps to find a mistake in the wiring; it does not certify a machine.
 *
 * Where the netlist does not say enough, the rule takes the worse case: a part of which nothing is known lets the current through, a
 * controller drives every coil it can, and a relay keeps its first state until its coil is known to be without current. The ground is no
 * way for the current of a motor, so an emergency stop between a motor and the ground counts as passed by.
 */
#pragma once

#include "core/model.h"

#include <string>
#include <vector>

namespace core::electronics {

/** One thing that the rule says. */
struct StopFinding {
    enum class Kind {
        breaks,     ///< The emergency stop breaks the power of `motors`.
        only_tells, ///< It reaches only `controller`: an error (C3).
        bypassed,   ///< A way from a supply to the one of `motors` does not go through it: an error (C4).
        loose,      ///< One of its contacts is connected to nothing: a warning (C5).
        nothing,    ///< It is connected, but no motor with a supply is.
        missing,    ///< `motors` have a supply and the project has no emergency stop.
        unsupplied, ///< No supply of `motors` is known, so nothing can be said of them.
    };
    Kind kind = Kind::breaks;
    std::string stop = {};                ///< The designator of the emergency stop; empty where it is of none.
    std::vector<std::string> motors = {}; ///< The designators of motors, and of drivers without one.
    std::string relay = {};              ///< The designator of the relay that breaks the power; empty when the contact does.
    std::string controller = {};
};

/** What the rule says of every emergency stop and motor of a project, the emergency stops in their order. */
std::vector<StopFinding> check_stops(const Model &model);

} // namespace core::electronics
