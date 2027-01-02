// The boards of the auto-placement spike (R-ELEC-019 C1), each a model whose last layout is the milled board, without traces.
#pragma once

#include "spikes/auto_place/bench.h"

#include "core/model.h"

#include <cstdint>
#include <string>
#include <vector>

namespace auto_place {

struct Board {
    std::string name;
    core::Model model;
    Bench bench;
};

// The night light as promote lays it out from the half breadboard: 70 x 50 mm, copper on one side, 10 connections, nothing fixed.
Board night_light();

// A handheld with 22 connections on 220 x 88 mm with copper on both sides: the D-pad, A, B, the stick, its ADC and the Pi of the board
// template "Game controller", whose buttons and stick are fixed where the template has them. X, Y, Select and Start are left out, and
// ADDR is not wired. The ADC and the Pi start at the free place nearest the middle, as promote puts parts beside the others.
Board handheld();

// The board template itself, all 31 connections, with the same start: a check board.
Board whole_handheld();

// A controller with lights, buttons, light sensors, sometimes a plug and an ADC, made from a number: promoted from the breadboard
// that HackCAD makes of it, on a board 10 mm wider and higher than the least one. Copper on one side, nothing fixed.
Board made(std::uint64_t number);

inline const std::vector<std::uint64_t> PRACTICE = {1, 2, 3, 4, 5, 6};             // For choosing the weights.
inline const std::vector<std::uint64_t> CHECK = {101, 102, 103, 104, 105, 106}; // Looked at after that only.

} // namespace auto_place
