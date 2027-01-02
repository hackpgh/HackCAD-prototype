#include "core/cam/touch_off.h"

#include "core/cam/gcode_header.h"
#include "core/cam/stock_field.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

namespace core::cam {
namespace {

/** Heights are kept as floats, and an arc is cut as short lines. */
constexpr double LEVEL = 0.05;

/** Whether the blank is all there around the zero of a setup, and as high as it. */
bool is_there(const Stock &stock, const PlannedSetup &setup) {
    const Lying lying(setup.frame);
    const auto &side = stock.side(lying.side());
    const auto &grid = side.grid();
    const auto zero = lying.plan({0, 0});
    const int reach = static_cast<int>(std::ceil(TOUCHED / grid.cell)), across = grid.column_at(zero.x), up = grid.row_at(zero.y);
    bool any = false;
    for (int row = up - reach; row <= up + reach; ++row)
        for (int column = across - reach; column <= across + reach; ++column) {
            if (!grid.holds(column, row) || cutting::apart(grid.middle(column, row), zero) > TOUCHED)
                continue;
            any = true;
            if (stock.thickness(column, row) < LEVEL || std::abs(lying.z_of(side.at(column, row))) > LEVEL)
                return false;
        }
    return any;
}

} // namespace

// trace: R-CAM-026.C9, R-CAM-026.C10
std::vector<Refused> cut_away(const Course &course, const Job &job, Playback &playback) {
    std::vector<Refused> result;
    std::set<std::size_t> told;
    for (const auto &part : parts_of(course))
        for (std::size_t i = part.first; i < part.last; ++i) {
            const auto &step = course.steps[i];
            const bool starts = i == part.first;
            if (told.contains(part.setup) || (!starts && (measures_bits(course.machine) || same_bit(course, step, course.steps[i - 1]))))
                continue;
            const auto &setup = course.program.setups[part.setup];
            // A zero at the underside is set on the board beside the blank, which stays.
            if ((!job.zero.top && !job.zero.at) || std::abs(blank_bottom(course.program, part.setup)) < LEVEL)
                continue;
            if (is_there(playback.at(i == 0 ? -1 : course.steps[i - 1].end).stock, setup))
                continue;
            told.insert(part.setup);
            const auto &operation = course.operation(step);
            // trace: R-CAM-037.C21
            // The zero belongs to the job: one at the bottom would make the heights of any setup useless.
            const bool measured = std::ranges::any_of(job.setups, [](const Setup &one) { return one.height_map.on || !one.height_map.heights.empty(); });
            result.push_back({.setup = setup.id,
                              .operation = operation.id,
                              .text = "Z has to be set by hand before " + operation.name + " in setup " + setup.name + ", but the blank is cut away at the zero by then. " +
                                      (measured ? "Choose another zero on the top, where nothing is cut, and measure the heights again." : "Put the zero at the bottom of the blank.")});
        }
    return result;
}

} // namespace core::cam
