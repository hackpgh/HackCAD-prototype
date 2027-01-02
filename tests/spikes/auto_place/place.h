// The ways of placing that the spike compares (R-ELEC-019 C2).
#pragma once

#include "spikes/auto_place/bench.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace auto_place {

// What the improver pays for, in mm of airwire. The values are set 41 of `auto_place_spike weights`, the best on the practice boards.
struct Weights {
    double crossing = 5;  // For each crossing of two airwires.
    double role = 0.5;    // For each mm that a connector or switch is from the edge, or the controller from the middle.
    double gap = 1;       // The room between two parts that it asks for, in mm.
    double overlap = 0;   // For a pair of parts that is nearer than that, or a part over the edge, besides 20 for each mm of it.
};

inline constexpr std::size_t STEPS = 240000; // Always as many, so that no clock decides.

enum class Method { as_is, improved, scattered };
inline constexpr std::array<Method, 3> METHODS = {Method::as_is, Method::improved, Method::scattered};
std::string_view name_of(Method method);

// as_is: the start as it is, whatever the seed. improved: changes the start by small random steps, and keeps what pays. scattered: the
// same from random places, to see what the start is worth.
Places place(const Bench &bench, Method method, const Weights &weights, std::uint64_t seed, std::size_t steps = STEPS);

} // namespace auto_place
