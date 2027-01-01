#include "core/electronics/promote_grid.h"

#include "core/electronics/holes.h"
#include "core/electronics/legs.h"
#include "core/electronics/placed.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

constexpr double ROUNDING = 1e-6;
constexpr double EDGE = 0.5; ///< From the outer holes to the edge of a perfboard, in holes (holes.cpp).

/** A part that sits in holes, with its legs counted from `origin`. */
std::optional<OnGrid> counted(const Model &model, const Holes &holes, const Placement &placement, Point2 origin) {
    const auto placed = placed_part(model, with_spot(model, holes, placement));
    if (!placed)
        return std::nullopt;
    OnGrid result{.part = placement.part, .rotation = placement.rotation, .legs = {}, .low = {HUGE_VAL, HUGE_VAL}, .high = {-HUGE_VAL, -HUGE_VAL}};
    const auto hold = [&](Point2 at) {
        result.low = {std::min(result.low.x, at.x), std::min(result.low.y, at.y)};
        result.high = {std::max(result.high.x, at.x), std::max(result.high.y, at.y)};
    };
    for (const auto &[pin, name] : placement.holes)
        if (const auto *hole = holes.named(name)) {
            const int column = int(std::lround((hole->at.x - origin.x) / PITCH)), row = int(std::lround((hole->at.y - origin.y) / PITCH));
            result.legs.push_back({pin, column, row});
            hold({double(column), double(row)});
        }
    for (const auto &corner : placed->outline)
        hold({(corner.x - origin.x) / PITCH, (corner.y - origin.y) / PITCH});
    return result;
}

Layout perfboard(GridSize size) {
    Layout result;
    result.type = "perfboard";
    std::tie(result.columns, result.rows) = size;
    return result;
}

struct Shift {
    int columns = 0, rows = 0;
};

bool within(const OnGrid &one, Shift by, GridSize size) {
    return one.low.x + by.columns >= -EDGE - ROUNDING && one.low.y + by.rows >= -EDGE - ROUNDING && one.high.x + by.columns <= size.first - 1 + EDGE + ROUNDING &&
           one.high.y + by.rows <= size.second - 1 + EDGE + ROUNDING;
}

/** The shift along one axis that brings a span nearest to the middle and keeps it on the board; nothing when it is too long. */
std::optional<int> centred(double low, double high, int count) {
    const double middle = ((count - 1) - (low + high)) / 2;
    for (const double by : {std::round(middle), std::floor(middle), std::ceil(middle)})
        if (low + by >= -EDGE - ROUNDING && high + by <= count - 1 + EDGE + ROUNDING)
            return int(by);
    return std::nullopt;
}

OnGrid moved(OnGrid one, Shift by) {
    for (auto &leg : one.legs) {
        leg.column += by.columns;
        leg.row += by.rows;
    }
    for (auto *corner : {&one.low, &one.high})
        *corner = {corner->x + by.columns, corner->y + by.rows};
    return one;
}

bool overlap(const OnGrid &a, const OnGrid &b) {
    return a.low.x < b.high.x - ROUNDING && b.low.x < a.high.x - ROUNDING && a.low.y < b.high.y - ROUNDING && b.low.y < a.high.y - ROUNDING;
}

bool share_a_hole(const OnGrid &a, const OnGrid &b) {
    return std::ranges::any_of(a.legs, [&](const auto &leg) {
        return std::ranges::any_of(b.legs, [&](const auto &other) { return leg.column == other.column && leg.row == other.row; });
    });
}

/** Puts a part in the free place nearest to the middle. */
std::optional<OnGrid> put_beside(const OnGrid &part, const std::vector<OnGrid> &there, GridSize size) {
    std::optional<OnGrid> best;
    double nearest = HUGE_VAL;
    for (int column = -int(part.low.x) - 1; column <= size.first; ++column)
        for (int row = -int(part.low.y) - 1; row <= size.second; ++row) {
            const Shift by{column, row};
            const double away = std::hypot(((part.low.x + part.high.x) / 2) + column - ((size.first - 1) / 2.0), ((part.low.y + part.high.y) / 2) + row - ((size.second - 1) / 2.0));
            if (away >= nearest - ROUNDING || !within(part, by, size))
                continue;
            auto here = moved(part, by);
            if (std::ranges::any_of(there, [&](const OnGrid &other) { return overlap(here, other) || share_a_hole(here, other); }))
                continue;
            nearest = away;
            best = std::move(here);
        }
    return best;
}

std::optional<std::vector<OnGrid>> settle(const std::vector<OnGrid> &arranged, const std::vector<OnGrid> &beside, GridSize size) {
    std::vector<OnGrid> result;
    if (!arranged.empty()) {
        Point2 low = arranged.front().low, high = arranged.front().high;
        for (const auto &one : arranged) {
            low = {std::min(low.x, one.low.x), std::min(low.y, one.low.y)};
            high = {std::max(high.x, one.high.x), std::max(high.y, one.high.y)};
        }
        const auto columns = centred(low.x, high.x, size.first), rows = centred(low.y, high.y, size.second);
        if (!columns || !rows)
            return std::nullopt;
        for (const auto &one : arranged)
            result.push_back(moved(one, {*columns, *rows}));
    }
    for (const auto &one : beside) {
        auto put = put_beside(one, result, size);
        if (!put)
            return std::nullopt;
        result.push_back(*std::move(put));
    }
    return result;
}

} // namespace

std::variant<std::vector<OnGrid>, std::string> on_grid(const Model &model, const Layout &layout) {
    std::vector<OnGrid> result;
    const auto holes = holes_of(layout);
    if (holes.all.empty())
        return result;
    std::map<std::pair<int, int>, std::string> taken;
    for (const auto &placement : layout.placements) {
        auto one = counted(model, holes, placement, holes.all.front().at);
        if (!one)
            continue;
        for (const auto &leg : one->legs)
            if (const auto [there, is_new] = taken.emplace(std::pair(leg.column, leg.row), one->part + "." + leg.pin); !is_new)
                return there->second + " and " + one->part + "." + leg.pin;
        result.push_back(*std::move(one));
    }
    return result;
}

std::optional<OnGrid> alone_on_grid(const Model &model, const std::string &part) {
    const auto layout = perfboard({MOST_PROTO, MOST_PROTO});
    const auto holes = holes_of(layout);
    const auto sits = fit(model, layout, part, Aim{.middle = Point2{0, 0}, .hole = {}, .to_hole = {}, .rotation = {}});
    if (!sits || !sits->reason.empty())
        return std::nullopt;
    return counted(model, holes, sits->placement, holes.all.front().at);
}

std::optional<std::vector<Placement>> arrange_on_grid(const std::vector<OnGrid> &arranged, const std::vector<OnGrid> &beside, GridSize size) {
    const auto settled = settle(arranged, beside, size);
    if (!settled)
        return std::nullopt;
    const auto holes = holes_of(perfboard(size));
    const auto corner = Point2{-(size.first - 1) * PITCH / 2, -(size.second - 1) * PITCH / 2};
    std::vector<Placement> result;
    for (const auto &one : *settled) {
        Placement placement{.part = one.part, .holes = {}, .rotation = one.rotation};
        for (const auto &leg : one.legs)
            placement.holes.emplace_back(leg.pin, holes.nearest({corner.x + leg.column * PITCH, corner.y + leg.row * PITCH}, PITCH / 4)->name);
        result.push_back(std::move(placement));
    }
    return result;
}

std::optional<GridSize> least_grid(const std::vector<OnGrid> &arranged, const std::vector<OnGrid> &beside) {
    Point2 low{0, 0}, high{0, 0};
    for (std::size_t i = 0; i < arranged.size(); ++i) {
        const auto &one = arranged[i];
        low = i == 0 ? one.low : Point2{std::min(low.x, one.low.x), std::min(low.y, one.low.y)};
        high = i == 0 ? one.high : Point2{std::max(high.x, one.high.x), std::max(high.y, one.high.y)};
    }
    const auto enough = [](double length) { return std::max(1, int(std::ceil(length + 1 - 2 * EDGE - ROUNDING))); };
    GridSize size{enough(high.x - low.x), enough(high.y - low.y)};
    for (; size.first <= MOST_PROTO && size.second <= MOST_PROTO; ++size.first, ++size.second)
        if (settle(arranged, beside, size))
            return size;
    return std::nullopt;
}

} // namespace core::electronics
