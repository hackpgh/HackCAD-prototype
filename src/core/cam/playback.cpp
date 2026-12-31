#include "core/cam/playback.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <vector>

namespace core::cam {
namespace {

/** So many cells are looked at again at the most to get to a moment: that takes well under the 100 ms of R-CAM-021 C2. */
constexpr double AGAIN = 2e6;
/** The smallest cell of the picture, in mm. */
constexpr double SMALLEST = 0.2;
/** Moments this near are one, in seconds. */
constexpr double SAME = 1e-6;

double cell_for(const Box &blank, std::size_t cells) {
    const auto size = blank.size();
    return std::max(SMALLEST, std::sqrt(size.x * size.y / static_cast<double>(cells)));
}

} // namespace

Playback::Playback(const Program &program, const std::vector<Step> &steps, std::size_t cells) : steps_(steps), now_(blank_of(program, cell_for(program.blank, cells))) {
    for (std::size_t s = 0; s < program.setups.size(); ++s)
        for (std::size_t o = 0; o < program.setups[s].operations.size(); ++o)
            tools_.push_back({.setup = s, .operation = o, .lying = Lying(program.setups[s].frame), .bit = BitShape(program.setups[s].operations[o].bit)});
    kept_.push_back({.next = 0, .stock = now_});
    last_ = kept_.front();
}

const Playback::Tool &Playback::tool(const Step &step) const {
    return *std::ranges::find_if(tools_, [&](const Tool &one) { return one.setup == step.setup && one.operation == step.operation; });
}

double Playback::cut(Stock &stock, const Step &step, double part) const {
    const auto &with = tool(step);
    auto &side = stock.side(with.lying.side());
    const double cell = side.grid().cell, radius = with.bit.radius() / cell;
    double looked = 0;
    for (const auto &stroke : strokes_of(with.lying, step.from, step.from_z, step.move, part)) {
        // Pointed and round ends go down in many small steps, and each of them looks at all cells under the bit.
        const double steps = with.bit.flat() ? 1 : std::max(1.0, std::abs(stroke.to_z - stroke.from_z) / STEP_DOWN);
        looked += 2 * radius * cutting::apart(stroke.from, stroke.to) / cell + 4 * radius * radius * steps;
        take_away(side, with.bit, stroke);
    }
    return looked;
}

void Playback::add(std::size_t step) {
    looked_ += cut(now_, steps_[step], 1);
    if (looked_ < AGAIN)
        return;
    looked_ = 0;
    now_.top.settle();
    now_.underside.settle();
    const auto &before = kept_.back().stock;
    for (const auto side : {Face::top, Face::underside})
        for (std::size_t i = 0; i < now_.side(side).tiles(); ++i)
            room_ += now_.side(side).same_tile(before.side(side), i) ? 0 : sizeof(Heights::Tile);
    kept_.push_back({.next = step + 1, .stock = now_});
}

void Playback::finish() { now_ = {}; }

// trace: R-CAM-021.C2, R-CAM-021.C6
Moment Playback::at(double seconds) {
    Moment result;
    if (steps_.empty())
        return result;
    const auto after = std::ranges::upper_bound(steps_, seconds, {}, &Step::begin);
    const bool before_all = after == steps_.begin();
    result.step = before_all ? 0 : static_cast<std::size_t>(after - steps_.begin()) - 1;
    // Where one move ends and the next begins, the one before is just done: a finding at its end belongs to it.
    if (result.step > 0 && seconds - steps_[result.step].begin < SAME && std::abs(steps_[result.step - 1].end - seconds) < SAME)
        --result.step;
    const auto &step = steps_[result.step];
    result.part = before_all ? 0 : step.end > step.begin ? std::clamp((seconds - step.begin) / (step.end - step.begin), 0.0, 1.0) : 1;
    result.changing = before_all || seconds > step.end + SAME;
    // The nearest state before it: the last one that was asked for, or one that was kept.
    const auto &kept = *std::prev(std::ranges::upper_bound(kept_, result.step, {}, &Kept::next));
    if (last_.next > result.step || last_.next < kept.next)
        last_ = kept;
    for (; last_.next < result.step; ++last_.next)
        cut(last_.stock, steps_[last_.next], 1);
    result.stock = last_.stock;
    result.at = step.from;
    result.z = step.from_z;
    if (result.part > 0) {
        cut(result.stock, step, result.part);
        const auto &lying = tool(step).lying;
        const auto last = strokes_of(lying, step.from, step.from_z, step.move, result.part).back();
        result.at = lying.place(last.to);
        result.z = lying.z_of(last.to_z);
    }
    const auto &lying = tool(step).lying;
    const auto plan = lying.plan(result.at);
    const double height = lying.height(result.z);
    result.tip = {plan.x, plan.y, lying.side() == Face::top ? height : -height};
    return result;
}

} // namespace core::cam
