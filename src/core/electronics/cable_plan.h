/**
 * @file
 * The cables of a project where its parts stand (R-ELEC-037): how each is bent, how long it has to be over the travel of the joints, which
 * of them still need somebody to say how they travel, and the cable chains. It is part of the wiring list, which takes its lengths here.
 */
#pragma once

#include "core/assembly/solver.h"
#include "core/electronics/cable_curve.h"
#include "core/electronics/mechanism.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/netlist.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {

/** A joint that moves one end of a cable against the other, brought to one end of its travel; the others stand as they do. */
struct CablePose {
    std::string joint = {}; ///< Such as `Carriage on Rail`; empty for how the parts stand.
    double position = 0; ///< In mm, or degrees.
    bool turns = false;
    std::optional<std::size_t> movement = {}; ///< Of the mechanism.
};

struct CableReport {
    Cable cable;
    bool placed = false; ///< Whether both ends are in the model; nothing more is known when not.
    bool asks = false;   ///< A joint moves one end, and nobody said how the cable travels (C4).
    std::string mover = {}; ///< The part of the circuit that moves then, by its designator.
    std::string joint = {}; ///< The first joint that moves it; empty for none.
    std::vector<std::string> open_ended = {}; ///< The joints that slide without a limit: the cable was not looked at over their travel.
    double length = 0;   ///< In mm, with WIRE_END at both ends, at the longest.
    double radius = 0;   ///< Where it is bent most, at rest or anywhere on the travel; meaningless in a chain.
    CablePose tightest = {};
    std::vector<kernel::Vec3> points = {}, model_points = {}; ///< The curve where the parts stand in the assembly, and where they were drawn.
    std::vector<CablePose> poses = {}; ///< At rest, and both ends of the travel of each joint that moves it.
};

/** Wires between two parts of which a joint moves one, and which are in no cable yet. */
struct MovingWires {
    std::string from, to; ///< Pins.
    std::string mover, joint;
};

/** A cable chain: one for all cables that a joint takes along. */
struct ChainReport {
    std::string joint;
    double travel = 0;
    Chain chain = {};
    std::vector<std::string> cables; ///< Their IDs.
    std::string problem; ///< Why there is no chain, as a sentence; empty when there is one.
};

struct CablePlan {
    std::vector<CableReport> cables;
    std::vector<MovingWires> wires;
    std::vector<ChainReport> chains;

    const ChainReport *chain_of(const std::string &cable) const;
};

/** The curve of a cable where parts stand; nothing when an end has no place. */
std::optional<CableCurve> curve_at(const Cable &cable, PinPlaces &places, const Stances &stand);

/** `pairs`: the ends of the loose wires. The netlist of the model has its parts already (adopt_parts()). */
CablePlan cable_plan(const Model &model, PinPlaces &places, const std::vector<std::pair<std::string, std::string>> &pairs, const std::function<bool()> &stop);

/** The cable that a wire between two pins runs in: the one between the same pins, else the first between the same parts; null for none. */
const CableReport *cable_with(const CablePlan &plan, const std::string &from, const std::string &to);

} // namespace core::electronics
