// The router table with paths for both of its setups, for the tests of what is simulated (R-CAM-021).
#pragma once

#include "bit_work.h"
#include "one_cut.h"
#include "simulated.h"
#include "table_job.h"

#include <chrono>
#include <cstddef>
#include <string>
#include <utility>

#include <gtest/gtest.h>

namespace cam_work {

inline double seconds_since(std::chrono::steady_clock::time_point start) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); }

/** The router table as members cut it: everything that its model has, from both sides, with a bit for each. */
inline cam::Program router_table(RouterTable &table) {
    auto more = from_model();
    more.emplace("material", text("plywood"));
    EXPECT_EQ(table.add_job("extrude-1", known_machine(), std::move(more)), "");
    table.good("add_setup", {{"job", text("job-1")}, {"flip", text("x")}});
    table.good("add_model_operations", {{"setup", text("setup-2")}});
    for (std::size_t setup = 0; setup < 2; ++setup)
        for (const auto operations = table.job().setups[setup].operations; const auto &one : operations) {
            auto bit = flat(6.35);
            if (one.type == "drill")
                bit = {.id = "drill", .name = "Drill", .type = "drill", .diameter = 5.6134, .angle = 118, .cutting_length = 40, .reach = 45, .shank = 5, .flutes = 2};
            else if (one.type == "countersink")
                bit = {.id = "sink", .name = "Countersink", .type = "countersink", .diameter = 12.7, .angle = 82, .cutting_length = 12, .reach = 25, .shank = 6.35, .flutes = 1};
            else if (one.type == "engrave")
                bit = {.id = "v60", .name = "V", .type = "v_bit", .diameter = 6.35, .angle = 60, .cutting_length = 10, .reach = 25, .shank = 6.35, .flutes = 2};
            bit.cutting["plywood"] = {.chip_load = 0.05, .depth_per_pass = 3, .speed = 18000};
            auto args = with_bit(one.id, bit, cutting());
            args.insert_or_assign("tool", text(bit.id));
            table.good("change_operation", std::move(args));
        }
    const auto machine = known_machine();
    const auto start = std::chrono::steady_clock::now();
    auto planned = cam::program_of(*table.document().snapshot(), table.job(), &machine);
    ::testing::Test::RecordProperty("paths_ms", static_cast<int>(seconds_since(start) * 1000));
    EXPECT_EQ(planned.problem, "");
    return planned.program ? *std::move(planned.program) : cam::Program{};
}

} // namespace cam_work
