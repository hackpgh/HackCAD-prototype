#include "core/electronics/rules.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <string>

namespace core::electronics {
namespace {

constexpr double FLOOR = 0.4;       ///< The smallest clearance and width with any bit (R-ELEC-009 C2, C3).
constexpr double START_WIDTH = 0.6; ///< Of a new trace, unless the bit needs more (C3).
constexpr double STEP = 0.05;       ///< The rules are rounded up to it.

double rounded_up(double value) { return std::ceil(value / STEP - 1e-9) * STEP; }

} // namespace

double cut_width(const Bit &bit) {
    return bit.pointed ? bit.tip + 2 * bit.depth * std::tan(bit.angle / 2 * std::numbers::pi / 180) : bit.diameter;
}

Rules rules_of(const Board &board) {
    Rules rules;
    rules.checked = board.bit.has_value();
    rules.cut = board.bit ? cut_width(*board.bit) : 0;
    rules.least_clearance = rules.least_width = rounded_up(std::max(FLOOR, 2 * rules.cut));
    rules.width = std::max(board.width.value_or(std::max(START_WIDTH, rules.least_width)), rules.least_width);
    rules.clearance = std::max(board.clearance.value_or(rules.least_clearance), rules.least_clearance);
    return rules;
}

std::optional<std::string> bit_problem(const Bit &bit) {
    if (bit.depth <= 0 || bit.depth > 5)
        return "The depth of the cut is more than 0 and at most 5 mm.";
    if (bit.pointed && (bit.angle < 5 || bit.angle > 150))
        return "The angle of a V-bit is from 5° to 150°.";
    if (bit.pointed && (bit.tip < 0 || bit.tip > 3))
        return "The tip of a V-bit is from 0 to 3 mm wide.";
    if (!bit.pointed && (bit.diameter <= 0 || bit.diameter > 10))
        return "The diameter of an end mill is more than 0 and at most 10 mm.";
    return std::nullopt;
}

} // namespace core::electronics
