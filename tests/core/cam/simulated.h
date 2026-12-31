// Jobs that are simulated, for the tests of what the simulation finds and how long a job takes (R-CAM-020, R-CAM-021).
#pragma once

#include "core/cam/playback.h"
#include "core/cam/program.h"
#include "core/cam/run_time.h"
#include "core/cam/simulation.h"
#include "setups.h"

#include <algorithm>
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

} // namespace cam_work
