/**
 * @file
 * The parts of the circuit that stand in the model (R-ELEC-031): an electronic library part that is inserted is a part of the circuit
 * too, and each of its pins has a place. A part of the netlist names its body in the model by the ID of the feature; a part on a milled
 * board has the place that the board gives it; one on a proto board has none, because a proto board has no body.
 */
#pragma once

#include "core/electronics/netlist.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/**
 * Gives each electronic library part of the model its part of the netlist. A part of the netlist that is of the same library part, has no
 * body and is on no board is taken first, so that a circuit that was drawn before its parts were inserted stays one circuit. The answer
 * depends on the model alone; the views ask it of a copy, and a command keeps it with its change.
 */
void adopt_parts(Model &model);

/** Takes the parts out of the circuit whose bodies were deleted from the model with a part or a feature. */
void forget_bodies(const Model &before, Model &model);

/** Where a pin is. */
struct PinPlace {
    std::string part;     ///< The part of the project whose axes `at` is in.
    std::string host;     ///< The body that the pin is held by; empty when it hangs on none.
    kernel::Vec3 at;
};

/** The places of the pins of a model; they are worked out once for each part. */
class PinPlaces {
public:
    explicit PinPlaces(const Model &model) : m_model(model) {}
    /** Of a pin as `<designator>.<number>`; nothing when it is in no body of the model. */
    std::optional<PinPlace> of(const std::string &pin);
    /** The way that a cable leaves a pin, in the axes of the project's part: up from the part, and down from wires that hang below it. */
    kernel::Vec3 up(const std::string &pin);
    /** The layout that a part is on; empty for none. */
    std::string layout_of(const std::string &designator) const;

private:
    /** Where the part of a pin stands, in the axes of the part of the project that has it. */
    struct Stand {
        std::string part, host;
        kernel::Motion at;
    };
    std::optional<Stand> stand_of(const Part &part);

    const Model &m_model;
    std::map<std::string, std::optional<Stand>, std::less<>> m_stands;
};

/** Where the parts of the project stand: the first place of each in the assembly, else where it was drawn, which is no motion. */
struct Stances {
    std::map<std::string, std::string, std::less<>> paths; ///< By part, the instance; none for one that is not placed.
    std::map<std::string, kernel::Motion, std::less<>> at;

    kernel::Vec3 of(const PinPlace &place) const;
    kernel::Vec3 turned(const std::string &part, const kernel::Vec3 &way) const;
    /** What moves as one with a place: the path of its instance, else empty. */
    std::string mover(const PinPlace &place) const;
};
Stances stances(const Model &model);

} // namespace core::electronics
