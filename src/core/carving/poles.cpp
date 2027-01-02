#include "core/carving/poles.h"

#include "core/kernel/carved.h"
#include "core/kernel/spline_grid.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace core::carving {
namespace {

/** Poles that the longer side can have without the ends: kernel::MOST_POLES is for both sides the same. */
constexpr double LONG_SIDE = static_cast<double>(kernel::MOST_POLES - 3);
/** About as many places are looked at to tell how far the surface is from the picture. */
constexpr double LOOKED_AT = 250'000;

std::size_t poles_along(double length, double longest, std::size_t samples) {
    const auto wanted = static_cast<std::size_t>(std::lround(length / longest * LONG_SIDE)) + 1;
    return std::clamp<std::size_t>(std::min(wanted, samples), 2, kernel::MOST_POLES);
}

/** Places from 0 to 1, counted in samples. */
std::vector<double> in_samples(std::vector<double> places, std::size_t samples) {
    for (auto &place : places)
        place *= static_cast<double>(samples - 1);
    return places;
}

/** From 0 at the edge to 1 at `fade` mm from it, level at both ends. */
double softened(double from_edge, double fade) {
    const double t = std::clamp(from_edge / fade, 0.0, 1.0);
    return t * t * (3 - 2 * t);
}

/** Goes over to `level` towards the edges. `across` and `down` are places from 0 to 1. */
void fade_edges(std::vector<double> &heights, const std::vector<double> &across, const std::vector<double> &down, const Sizes &sizes, double level) {
    if (!(sizes.fade > 0))
        return;
    for (std::size_t row = 0; row < down.size(); ++row)
        for (std::size_t column = 0; column < across.size(); ++column) {
            const double x = std::min(across[column], 1 - across[column]) * sizes.width, y = std::min(down[row], 1 - down[row]) * sizes.height;
            auto &height = heights[row * across.size() + column];
            height = level + (height - level) * softened(x, sizes.fade) * softened(y, sizes.fade);
        }
}

/** Every so many samples, and the last one. */
std::vector<double> looked_at(std::size_t samples, std::size_t step) {
    std::vector<double> places;
    for (std::size_t i = 0; i < samples; i += step)
        places.push_back(static_cast<double>(i));
    return places;
}

std::vector<Mix> surface_shares(std::size_t poles, const std::vector<double> &places, std::size_t samples) {
    std::vector<Mix> all;
    for (const double place : places) {
        const auto at = kernel::spline_shares(poles, place / static_cast<double>(samples - 1));
        Mix mix{at.first, {at.shares.begin(), at.shares.end()}};
        mix.shares.resize(std::min(mix.shares.size(), poles - at.first));
        all.push_back(std::move(mix));
    }
    return all;
}

} // namespace

double linked_height(const Depths &depths, double width) { return width * depths.down / depths.across; }

// trace: R-CAM-031.C6, C7
std::string problem_of(const Sizes &sizes, Units units) {
    const auto words = [&](double length) { return stock::length_text(length, units); };
    if (!(sizes.width > 0))
        return "The width must be more than 0.";
    if (!(sizes.height > 0))
        return "The height must be more than 0.";
    if (!(sizes.depth > 0))
        return "The depth must be more than 0.";
    if (!(sizes.base > 0))
        return "The base must be more than 0.";
    if (sizes.stock && sizes.depth + sizes.base > *sizes.stock + 1e-6)
        return "The depth and the base are " + words(sizes.depth + sizes.base) + " together, which is more than the stock is thick (" +
               words(*sizes.stock) + ").";
    const double shorter = std::min(sizes.width, sizes.height);
    if (sizes.smoothing < 0 || sizes.smoothing > shorter / 4)
        return "The smoothing can be at most a quarter of the shorter side, " + words(shorter / 4) + ".";
    if (sizes.fade < 0 || sizes.fade > shorter / 2)
        return "The edge fade can be at most half of the shorter side, " + words(shorter / 2) + ".";
    return {};
}

// trace: R-CAM-031.C4, C5, C8
Poles poles_of(const Depths &depths, const Sizes &sizes) {
    std::vector<double> samples;
    samples.reserve(depths.samples.size());
    for (const auto sample : depths.samples) {
        const double low = static_cast<double>(sizes.black_high ? sample : WHITE - sample) / WHITE; // below the highest point
        samples.push_back((sizes.raised ? 1 - low : -low) * sizes.depth);
    }
    const double longest = std::max(sizes.width, sizes.height);
    Poles made{.columns = poles_along(sizes.width, longest, depths.columns), .rows = poles_along(sizes.height, longest, depths.rows), .heights = {}};
    const auto smooth_x = sizes.smoothing / sizes.width * static_cast<double>(depths.columns - 1);
    const auto smooth_y = sizes.smoothing / sizes.height * static_cast<double>(depths.rows - 1);
    const auto reach = [](std::size_t of, std::size_t poles) { return of == poles ? 0 : 0.75 * static_cast<double>(of - 1) / static_cast<double>(poles - 1); };
    const auto across = kernel::spline_places(made.columns), down = kernel::spline_places(made.rows);
    auto heights = mixed(samples, depths.columns, mixes(depths.columns, in_samples(across, depths.columns), std::max(smooth_x, reach(depths.columns, made.columns))),
                         mixes(depths.rows, in_samples(down, depths.rows), std::max(smooth_y, reach(depths.rows, made.rows))));
    const auto [lowest, highest] = std::ranges::minmax(samples);
    for (auto &height : heights) // what rounding may have added
        height = std::clamp(height, lowest, highest);
    const auto [low, high] = std::ranges::minmax(heights);
    const double level = sizes.raised ? low : high;
    fade_edges(heights, across, down, sizes, level);

    const auto step = static_cast<std::size_t>(std::max(1.0, std::ceil(std::sqrt(static_cast<double>(samples.size()) / LOOKED_AT))));
    const auto columns = looked_at(depths.columns, step), rows = looked_at(depths.rows, step);
    auto wanted = mixed(samples, depths.columns, mixes(depths.columns, columns, smooth_x), mixes(depths.rows, rows, smooth_y));
    const auto to_one = [](std::vector<double> places, std::size_t count) {
        for (auto &place : places)
            place /= static_cast<double>(count - 1);
        return places;
    };
    fade_edges(wanted, to_one(columns, depths.columns), to_one(rows, depths.rows), sizes, level);
    const auto there = mixed(heights, made.columns, surface_shares(made.columns, columns, depths.columns), surface_shares(made.rows, rows, depths.rows));
    std::size_t away = 0;
    for (std::size_t i = 0; i < there.size(); ++i) {
        const double off = std::abs(there[i] - wanted[i]);
        made.off = std::max(made.off, off);
        away += off > NEAR;
    }
    made.share_off = static_cast<double>(away) / static_cast<double>(there.size());

    made.heights.reserve(heights.size());
    for (std::size_t row = made.rows; row-- > 0;) // the picture has its top row first
        made.heights.insert(made.heights.end(), heights.begin() + static_cast<std::ptrdiff_t>(row * made.columns),
                            heights.begin() + static_cast<std::ptrdiff_t>((row + 1) * made.columns));
    made.base = (sizes.raised ? 0 : -sizes.depth) - sizes.base;
    return made;
}

} // namespace core::carving
