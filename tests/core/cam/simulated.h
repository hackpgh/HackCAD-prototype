// Jobs that are simulated, for the tests of what the simulation finds and how long a job takes (R-CAM-020, R-CAM-021).
#pragma once

#include "core/cam/playback.h"
#include "core/cam/program.h"
#include "core/cam/run_time.h"
#include "core/cam/simulation.h"
#include "setups.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace cam_work {

using cam::Trouble;

/** A machine on which nothing is missing. */
inline cam::Machine known_machine() {
    auto machine = wide();
    machine.acceleration = 400;
    return machine;
}

/** A part whose job can be changed after its paths are there, so that it contains a mistake that HackCAD itself does not make. */
struct Simulated : Several {
    using Several::Several;

    cam::Program program(const cam::Machine &machine = known_machine()) {
        auto planned = cam::program_of(*document().snapshot(), work, &machine, store);
        EXPECT_EQ(planned.problem, "");
        EXPECT_TRUE(planned.program);
        return planned.program ? *std::move(planned.program) : cam::Program{};
    }
};

inline std::string all_of(const cam::Simulation &result) {
    std::string all = result.reason;
    for (const auto &one : result.findings)
        all += "[" + std::to_string(static_cast<int>(one.kind)) + " setup " + std::to_string(one.setup) + " operation " + std::to_string(one.operation) + " move " + std::to_string(one.move) + " size " + std::to_string(one.size) + " at " +
               std::to_string(one.at.x) + ", " + std::to_string(one.at.y) + ", " + std::to_string(one.at.z) + ": " + one.text + "]";
    return all;
}
inline std::string texts_of(const std::vector<cam::Remark> &remarks) {
    std::string all;
    for (const auto &one : remarks)
        all += one.text + "\n";
    return all;
}
inline std::vector<cam::Finding> of_kind(const cam::Simulation &result, Trouble kind) {
    std::vector<cam::Finding> found;
    std::ranges::copy_if(result.findings, std::back_inserter(found), [&](const cam::Finding &one) { return one.kind == kind; });
    return found;
}
inline void expect_clean(const cam::Simulation &result) { EXPECT_EQ(result.outcome, cam::Simulation::Outcome::passed) << all_of(result); }

/** Every path of an operation, to be changed. */
template <class Change> void change_paths(cam::Planned &operation, const Change &change) {
    for (auto &one : operation.path.paths) {
        auto copy = *one;
        change(copy);
        one = std::make_shared<const cam::Path>(std::move(copy));
    }
}

/** A square of moves from a place, down and up again. */
inline std::shared_ptr<const cam::Path> moves(std::vector<cam::Move> all) { return std::make_shared<const cam::Path>(cam::Path{.moves = std::move(all)}); }

/** The blank after all setups of a program, cut by the tests' own code, which shares nothing with the simulation. */
inline Sheet swept(const cam::Program &program) {
    Sheet sheet(program.blank);
    for (const auto &setup : program.setups) {
        auto lying = sheet.lying(setup.frame);
        for (const auto &operation : setup.operations)
            sweep(lying, operation.path, end_of(operation.bit));
        sheet.take(setup.frame, lying);
    }
    return sheet;
}

/** Compares what the simulation leaves with that. */
inline void expect_same_left(const cam::Program &program, const cam::Simulation &result) {
    const auto sheet = swept(program);
    const auto last = result.playback->at(result.playback->length());
    const auto &grid = last.stock.top.grid();
    int compared = 0, off = 0;
    for (int y = 2; y + 2 < sheet.high; ++y)
        for (int x = 2; x + 2 < sheet.wide; ++x) {
            const auto here = sheet.place(x, y);
            // At a wall both are right to within a cell; only level places can be compared.
            bool level = true;
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx)
                    level = level && std::abs(sheet.up[sheet.place(x + dx, y + dy)] - sheet.up[here]) < 1e-6 && std::abs(sheet.down[sheet.place(x + dx, y + dy)] - sheet.down[here]) < 1e-6;
            if (!level)
                continue;
            const core::cutting::Point at{sheet.box.low.x + (x + 0.5) * Sheet::CELL, sheet.box.low.y + (y + 0.5) * Sheet::CELL};
            const int column = static_cast<int>((at.x - grid.low.x) / grid.cell), row = static_cast<int>((at.y - grid.low.y) / grid.cell);
            ++compared;
            const double left = std::max(0.0, last.stock.thickness(column, row)), wanted = sheet.is_gone(here) ? 0 : sheet.up[here] - sheet.down[here];
            off += std::abs(left - wanted) > 0.02;
        }
    EXPECT_GT(compared, 5000);
    EXPECT_EQ(off, 0);
}

} // namespace cam_work
