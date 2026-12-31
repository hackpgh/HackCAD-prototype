/**
 * @file
 * A list of connections that was pasted as text (R-ELEC-033 C1 to C4), such as `U1 D9 -> R1 1 : LED`: read line by line, with the
 * reason for each line that cannot be used. The text comes from anywhere, so nothing of it is trusted.
 */
#pragma once

#include "core/electronics/netlist.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace core::electronics {

/** The most that a pasted list may hold: letters in all, lines, and letters in a line. */
inline constexpr std::size_t MOST_LIST_BYTES = 64 * 1024, MOST_LIST_LINES = 1000, LONGEST_LIST_LINE = 500;

/** A line that is neither empty nor a comment. */
struct PinLine {
    std::size_t number = 0; ///< From 1.
    std::string text;       ///< Shortened and without control characters.
    std::string from, to;   ///< Its pins, as `<designator>.<number>`; empty when they were not found.
    std::string net;        ///< The name after the colon.
    std::string reason;     ///< Why it cannot be used, as a sentence; empty for a good line.
};

/** What a text gives on a project. */
struct PinList {
    std::vector<PinLine> lines;
    std::string problem; ///< Why nothing of the text was read, such as too much of it.
    Model model;         ///< With the connections of the good lines.
};

/**
 * Reads a text and tries each line on top of the ones before it. `chosen` holds the numbers of the lines to use; empty for all. The
 * model has its parts already (adopt_parts()).
 */
PinList read_pin_list(const Model &model, std::string_view text, const std::vector<std::size_t> &chosen = {}, const std::function<bool()> &stop = {});

} // namespace core::electronics
