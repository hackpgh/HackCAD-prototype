/** @file A job with several setups, and the blank that goes through all of them: what a cut took away stays away when it is turned over. */
#pragma once

#include "core/cam/remaining.h"
#include "core/cam/toolpath.h"
#include "machined.h"
#include "shaped_parts.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace cam_work {

/** A part in a blank that is a body of its own, so that there can be some above it and some under it. */
struct Several : Machined {
    explicit Several(const std::vector<std::string> &steps, Lies lies = {}) : Machined(steps) {
        const auto part = cam::place(*document().snapshot(), work.body, work.blank).part.value();
        const auto corner = [](double x, double y) { return core::cutting::Point{x, y}; };
        const core::cutting::Point low = corner(part.low.x - lies.margin, part.low.y - lies.margin), high = corner(part.high.x + lies.margin + lies.right, part.high.y + lies.margin + lies.back);
        // The same steps as for a shape on the part, in a part of its own.
        params_fixtures::run(*this, commands::part("Blank"));
        const auto own = document().snapshot()->parts.back()->id;
        auto sketch = on_top(part.low.z - lies.under, box(low.x, low.y, high.x, high.y), 1, false);
        for (auto &one : sketch) {
            const auto name = one.find("part-1");
            one.replace(name, 6, own);
        }
        params_fixtures::run(*this, sketch[0]);
        const auto next = [&](const std::string &command) { return std::to_string(1 + std::ranges::count_if(steps, [&](const std::string &one) { return one.find("\"" + command + "\"") != std::string::npos; })); };
        params_fixtures::run(*this, commands::make("add_extrude", R"({"part":")" + own + R"(","sketch":"sketch-)" + next("add_sketch") + R"(","regions":["line-1+line-2+line-3+line-4"],"distance":)" +
                                                                      std::to_string(part.size().z + lies.under + lies.above) + R"(,"operation":"new_body"})"));
        work.blank = {.kind = "body", .body = "extrude-" + next("add_extrude")};
        work.zero.top = lies.zero_on_top;
        work.setups[0].flip = lies.flip;
        go(0);
    }

    /** Adds a setup after the others and goes to it. */
    void turn(const std::string &flip) {
        const auto number = work.setups.size();
        work.setups.push_back({.id = "setup-" + std::to_string(number + 1), .name = std::string(1, static_cast<char>('A' + number)), .flip = flip});
        go(number);
    }

    /** Goes to a setup; `piece` is then what the program takes the blank for. */
    void go(std::size_t setup) {
        at = setup;
        piece = cam::workpiece_in(*document().snapshot(), work, work.setups[setup]);
        ASSERT_TRUE(piece);
    }

    /** The four sides of the plate. */
    json::Array walls() const {
        return faces([&](std::uint32_t face) { return piece->faces[face - 1].form == kernel::Form::flat && piece->facing(face) == 0 && piece->heights(face).first < piece->bottom + 0.01 && piece->heights(face).second > piece->top - 0.01; });
    }

    cam::Box whole() const { return cam::place(*document().snapshot(), work.body, work.blank).blank.value(); }
};

/** The real blank, as the model lies: how high up and how far down there is material at every place. */
struct Sheet {
    static constexpr double CELL = 0.25, GONE = -1e6;
    cam::Box box;
    int wide, high;
    std::vector<double> up, down;

    explicit Sheet(const cam::Box &whole)
        : box(whole), wide(static_cast<int>(std::lround(whole.size().x / CELL))), high(static_cast<int>(std::lround(whole.size().y / CELL))), up(static_cast<std::size_t>(wide * high), whole.high.z),
          down(static_cast<std::size_t>(wide * high), whole.low.z) {}

    std::size_t place(int x, int y) const { return static_cast<std::size_t>(y * wide + x); }
    bool is_gone(std::size_t i) const { return up[i] <= down[i] + 1e-9; }

    /** The highest or lowest of all that is left. */
    double reach(bool top) const {
        double result = top ? -1e300 : 1e300;
        for (std::size_t i = 0; i < up.size(); ++i)
            if (!is_gone(i))
                result = top ? std::max(result, up[i]) : std::min(result, down[i]);
        return result;
    }

    /** Where a member who touches off finds the zero; nothing when there is no material under the probe. */
    std::optional<double> touched(const cam::Frame &frame, bool on_top) const {
        const bool over = frame.z.z < 0;
        if (!on_top)
            return reach(over);
        const auto cell = [](double at, double low, int count) { return std::clamp(static_cast<int>(std::floor((at - low) / CELL)), 0, count - 1); };
        const auto i = place(cell(frame.origin.x, box.low.x, wide), cell(frame.origin.y, box.low.y, high));
        return is_gone(i) ? std::nullopt : std::optional(over ? down[i] : up[i]);
    }

    /** What the bit meets in a setup, measured from a frame. */
    milled::Blank lying(const cam::Frame &frame) const {
        const auto a = frame.in_machine(box.low), b = frame.in_machine(box.high);
        milled::Blank result({std::min(a.x, b.x), std::min(a.y, b.y)}, {std::max(a.x, b.x), std::max(a.y, b.y)}, 0);
        result.cell = CELL;
        result.wide = wide;
        result.high = high;
        result.heights.assign(up.size(), GONE);
        each(frame, [&](std::size_t here, std::size_t there) {
            if (!is_gone(here))
                result.heights[there] = frame.in_machine({0, 0, frame.z.z < 0 ? down[here] : up[here]}).z;
        });
        return result;
    }

    /** Takes over what the bit left. */
    void take(const cam::Frame &frame, const milled::Blank &left) {
        each(frame, [&](std::size_t here, std::size_t there) {
            if (is_gone(here))
                return;
            const double z = frame.in_model({0, 0, left.heights[there]}).z;
            (frame.z.z < 0 ? down : up)[here] = z;
        });
    }

  private:
    template <class See> void each(const cam::Frame &frame, const See &see) const {
        for (int y = 0; y < high; ++y)
            for (int x = 0; x < wide; ++x)
                see(place(x, y), place(frame.x.x < 0 ? wide - 1 - x : x, frame.y.y < 0 ? high - 1 - y : y));
    }
};

/** Whether everything within a circle is gone, or nothing of it, in a blank that lies as in a frame. */
inline std::pair<bool, bool> gone_around(const milled::Blank &left, core::cutting::Point at, double radius) {
    bool all = true, none = true;
    for (int y = 0; y < left.high; ++y)
        for (int x = 0; x < left.wide; ++x)
            if (const auto p = left.middle(x, y); std::hypot(p.x - at.x, p.y - at.y) < radius)
                (left.height(x, y) <= Sheet::GONE + 1 ? none : all) = false;
    return {all, none};
}

} // namespace cam_work
