#pragma once

#include "core/cam/copper.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <utility>
#include <vector>

/** Copper by chance, and a picture of it in small squares that knows nothing of how the contours are worked out. */
namespace random_copper {

using core::cam::Copper;
using core::cam::CopperShape;
using cutting_point = core::cutting::Point;

/** Traces, pads and areas on a board of `size` mm. With `net` all places lie on a coarse net, so that many edges lie on one line. */
inline Copper make(std::mt19937 &chance, double size, int count, bool net) {
    const auto any = [&](double low, double high) { return std::uniform_real_distribution<double>(low, high)(chance); };
    const auto pick = [&](int most) { return std::uniform_int_distribution<int>(0, most)(chance); };
    const auto round = [&](double value) { return net ? std::round(value * 2) / 2 : std::round(value * 1000) / 1000; };
    const auto place = [&] { return cutting_point{round(any(1, size - 1)), round(any(1, size - 1))}; };
    Copper copper;
    for (int i = 0; i < count; ++i) {
        const auto at = place();
        switch (pick(5)) {
        case 0:
            copper.push_back({.lines = {{at}}, .radius = net ? 0.5 : round(any(0.3, 1))});
            break;
        case 1: { // a pad with corners
            const double a = round(any(0.6, 2)), b = round(any(0.6, 2));
            copper.push_back({.lines = {{at, {at.x + a, at.y}, {at.x + a, at.y + b}, {at.x, at.y + b}}}, .area = true});
            break;
        }
        case 2: { // an area with a window, and sometimes a pad in it
            const double wide = net ? 3 : any(2.5, 4);
            copper.push_back({.lines = {{at, {at.x + wide, at.y}, {at.x + wide, at.y + wide}, {at.x, at.y + wide}}, {{at.x + 0.5, at.y + 0.5}, {at.x + 0.5, at.y + wide - 0.5}, {at.x + wide - 0.5, at.y + wide - 0.5}, {at.x + wide - 0.5, at.y + 0.5}}}, .area = true});
            if (pick(1))
                copper.push_back({.lines = {{{at.x + wide / 2, at.y + wide / 2}}}, .radius = round(any(0.2, 0.8))});
            break;
        }
        default: {
            CopperShape trace{.lines = {{at}}, .radius = net ? 0.25 : any(0.1, 0.5)};
            for (int k = 0; k <= pick(3); ++k) {
                const auto last = trace.lines[0].back();
                const double way = net ? 0.5 * (1 + pick(6)) : any(0.2, 4), turn = net ? pick(7) * std::numbers::pi / 4 : any(0, 6.283);
                trace.lines[0].push_back({round(std::clamp(last.x + way * std::cos(turn), 0.5, size - 0.5)), round(std::clamp(last.y + way * std::sin(turn), 0.5, size - 0.5))});
            }
            copper.push_back(trace);
        }
        }
    }
    return copper;
}

/** How far a point is from the edge or the middle line of a shape, less its radius, and below 0 on it: worked out again on its own. */
inline double off(const CopperShape &shape, cutting_point p) {
    double least = 1e300;
    bool in = false;
    for (const auto &line : shape.lines)
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (!shape.area && i + 1 == line.size() && line.size() > 1)
                break;
            const auto a = line[i], b = line[(i + 1) % line.size()];
            const double dx = b.x - a.x, dy = b.y - a.y, length = dx * dx + dy * dy;
            const double t = length > 0 ? std::min(1.0, std::max(0.0, ((p.x - a.x) * dx + (p.y - a.y) * dy) / length)) : 0;
            least = std::min(least, std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy));
            if (shape.area && (a.y > p.y) != (b.y > p.y) && p.x < a.x + (p.y - a.y) / dy * dx)
                in = !in;
        }
    return in ? -least : least - shape.radius;
}
inline double off(const Copper &copper, cutting_point p) {
    double least = 1e300;
    for (const auto &shape : copper)
        least = std::min(least, off(shape, p));
    return least;
}

/** A square picture whose cells are cut away one by one, and what still hangs together in it. */
class Picture {
  public:
    Picture(double low, double size, double cell) : low_(low), cell_(cell), count_(static_cast<int>(size / cell)), cut_(static_cast<std::size_t>(count_) * static_cast<std::size_t>(count_)) {}

    cutting_point middle(int column, int row) const { return {low_ + (column + 0.5) * cell_, low_ + (row + 0.5) * cell_}; }
    /** Takes away all cells whose middle is within `radius` of a point. */
    void cut(cutting_point p, double radius) {
        const auto cell = [&](double at) { return std::clamp(static_cast<int>(std::floor((at - low_) / cell_)), 0, count_ - 1); };
        for (int row = cell(p.y - radius); row <= cell(p.y + radius); ++row)
            for (int column = cell(p.x - radius); column <= cell(p.x + radius); ++column) {
                const auto at = middle(column, row);
                if (std::hypot(at.x - p.x, at.y - p.y) <= radius)
                    cut_[place(column, row)] = true;
            }
    }
    bool is_cut(int column, int row) const { return cut_[place(column, row)]; }
    int count() const { return count_; }
    /** For each stretch of cells that hang together, which shapes have copper in it. */
    std::vector<std::set<std::size_t>> islands(const Copper &copper) const {
        std::vector<std::set<std::size_t>> result;
        std::vector<bool> seen(cut_.size());
        for (int row = 0; row < count_; ++row)
            for (int column = 0; column < count_; ++column) {
                if (cut_[place(column, row)] || seen[place(column, row)])
                    continue;
                auto &island = result.emplace_back();
                std::vector<std::pair<int, int>> open{{column, row}};
                seen[place(column, row)] = true;
                while (!open.empty()) {
                    const auto [x, y] = open.back();
                    open.pop_back();
                    for (std::size_t i = 0; i < copper.size(); ++i)
                        if (!island.contains(i) && off(copper[i], middle(x, y)) < -cell_ / 2)
                            island.insert(i);
                    for (const auto &[dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}})
                        if (const int nx = x + dx, ny = y + dy; nx >= 0 && ny >= 0 && nx < count_ && ny < count_ && !cut_[place(nx, ny)] && !seen[place(nx, ny)]) {
                            seen[place(nx, ny)] = true;
                            open.emplace_back(nx, ny);
                        }
                }
            }
        return result;
    }

  private:
    std::size_t place(int column, int row) const { return static_cast<std::size_t>(row) * static_cast<std::size_t>(count_) + static_cast<std::size_t>(column); }
    double low_, cell_;
    int count_;
    std::vector<bool> cut_;
};

} // namespace random_copper
