/**
 * @file
 * Looks at every move of an isolation, whether it leaves the copper whole and the groove closed all around it (R-CAM-035 C5). The cells
 * of the simulation are as wide as such a groove, too coarse for that; here the moves themselves are measured against the copper.
 */
#pragma once

#include "core/cam/playback.h"
#include "core/cam/simulation.h"

#include <cstddef>

namespace core::cam {

/** How much of the edge of a trace an isolation may take, in mm. */
inline constexpr double COPPER_GIVES = 0.02;

/** Adds what is wrong with the isolations of a setup to the findings. */
void check_copper(Simulation &result, const Program &program, std::size_t setup);

} // namespace core::cam
