#include "core/artwork/scale.h"

#include "core/artwork/text.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

namespace core::artwork {
namespace {

/** Whether a length is a whole number of steps, but for the rounding of its numbers. */
bool is_multiple(double length, double step) {
    const double times = length / step;
    return std::abs(times - std::round(times)) < 1e-6 * std::max(1.0, times);
}

/** How many steps fit from zero up to and including the length. */
std::size_t steps_in(double length, double step) { return static_cast<std::size_t>(std::floor(length / step + 1e-6)); }

/** A number as short as it can be, with up to three decimals. */
std::string short_number(double number) {
    char text[32];
    std::snprintf(text, sizeof text, "%.3f", number);
    std::string all = text;
    all.erase(all.find_last_not_of('0') + 1);
    if (all.ends_with('.'))
        all.pop_back();
    return all;
}

kernel::Outline box_outline(const Box &box) {
    const kernel::Point2 a = box.low, b{box.high.x, box.low.y}, c = box.high, d{box.low.x, box.high.y};
    return {kernel::Line{a, b}, kernel::Line{b, c}, kernel::Line{c, d}, kernel::Line{d, a}};
}

} // namespace

std::string problem_of(const Rule &rule) {
    if (!(rule.length > 0) || !(rule.tick > 0) || !(rule.number > 0) || !(rule.length <= 1e5) || !(rule.unit > 0))
        return "The length and both distances of a scale must be more than 0.";
    if (rule.tick < 0.2)
        return "Ticks closer than 0.2 mm cannot be told apart.";
    if (rule.length / rule.tick > static_cast<double>(MOST_TICKS))
        return "A scale has at most " + std::to_string(MOST_TICKS) + " ticks.";
    if (!is_multiple(rule.number, rule.tick))
        return "Numbers stand at ticks: make Number every a multiple of Tick every.";
    return {};
}

// trace: R-FEAT-029.C1, C2, C3
Marks marks_of(const Rule &rule) {
    Marks marks;
    const double longest = std::clamp(0.4 * rule.number, 4.0, 10.0);
    marks.height = std::clamp(0.25 * rule.number, 2.5, 5.0);
    for (std::size_t i = 0; i <= steps_in(rule.length, rule.tick); ++i) {
        const double at = static_cast<double>(i) * rule.tick;
        const double part = is_multiple(at, rule.number) ? 1 : is_multiple(at, rule.number / 2) ? 0.75 : 0.5;
        marks.ticks.push_back({at, longest * part});
    }
    for (std::size_t i = 0; i <= steps_in(rule.length, rule.number); ++i) {
        const double at = static_cast<double>(i) * rule.number;
        marks.numbers.push_back({at, short_number(at / rule.unit)});
    }
    return marks;
}

Shapes rule_shapes(const Rule &rule, Way way, kernel::Point2 zero, int side) {
    const auto marks = marks_of(rule);
    const bool level = way == Way::right || way == Way::left;
    const double sign = way == Way::left || way == Way::down ? -1 : 1, half = std::min(LINE_WIDTH, rule.tick / 2) / 2;
    const double across = level ? 1 : side, gap = marks.height / 3;
    const double longest = marks.ticks.front().length;
    Shapes shapes;
    for (const auto &tick : marks.ticks) {
        const double at = sign * tick.at;
        Box box;
        if (level) {
            box.add(kernel::Point2{zero.x + at - half, zero.y});
            box.add(kernel::Point2{zero.x + at + half, zero.y + tick.length});
        } else {
            box.add(kernel::Point2{zero.x, zero.y + at - half});
            box.add(kernel::Point2{zero.x + across * tick.length, zero.y + at + half});
        }
        shapes.push_back({box_outline(box), {}, {}});
    }
    for (const auto &number : marks.numbers) {
        const auto align = level ? Align::centre : across > 0 ? Align::left : Align::right;
        const auto letters = lettering(number.text, nullptr, align).shapes;
        Move to{marks.height, 0, 0, marks.height, zero.x, zero.y};
        if (level) {
            to.e += sign * number.at;
            to.f += longest + gap;
        } else {
            to.e += across * (longest + gap);
            to.f += sign * number.at - marks.height / 2; // the middle of a figure beside its tick
        }
        for (auto &shape : moved(letters, to))
            shapes.push_back(std::move(shape));
    }
    return shapes;
}

} // namespace core::artwork
