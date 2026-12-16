// How long a part of 50 steps takes to rebuild (R-HIST-001). A program of its own, so that nothing else runs beside it in
// the same process. Only how many steps are computed is checked. The time is printed and compared with a baseline
// (tools/benchmarks.py) but not held to the second of C8: that is a promise for the hardware floor, which no machine that
// runs the tests is, and a shared one can take twice as long.
#include "core/eval/evaluator.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "../core/eval_fixtures.h"
#include "../core/timing.h"

namespace {

constexpr double budget_ms = 1000;
constexpr std::size_t steps = 50;
constexpr std::size_t runs = timing::SLOW_BUILD.empty() ? 10 : 1; // a slow build is for the counts only

} // namespace

// R-HIST-001 TC-4
TEST(rebuild_benchmark, of_a_part_of_50_steps) {
    /** One way to rebuild: what changed, and how many steps that takes. */
    struct Case {
        const char *name;
        std::size_t computed;
        std::vector<double> ms{};
    };
    std::vector<Case> cases{{"rebuild_50", steps}, {"rebuild_50_first_step", steps}, {"rebuild_50_last_step", 1}};
    for (std::size_t i = 0; i < runs; ++i) {
        eval::Cache cache; // empty for each run
        auto body = evals::tower(static_cast<int>(steps));
        for (auto &one : cases) {
            if (&one == &cases[1])
                body.steps.front().values.at("height") += 1;
            else if (&one == &cases[2])
                body.steps.back().values.at("height") += 1;
            eval::How how{cache, evals::types()};
            how.meshes = true;
            const auto began = std::chrono::steady_clock::now();
            const auto results = eval::evaluate({{body}}, how);
            one.ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count());
            ASSERT_TRUE(results);
            ASSERT_TRUE(results->bodies.front().up_to_date) << evals::states(results->bodies.front());
            ASSERT_EQ(results->evaluated, one.computed) << one.name;
        }
    }
    for (auto &one : cases) {
        std::sort(one.ms.begin(), one.ms.end());
        std::printf("%s: %zu steps computed, median %.1f ms, longest %.1f ms, budget %.0f ms\n", one.name, one.computed,
                    one.ms[runs / 2], one.ms.back(), budget_ms);
    }
    if (!timing::SLOW_BUILD.empty() || timing::SIMULATOR)
        return; // no time to compare with

    // What the comparison with the baseline reads (tools/benchmarks.py).
    std::filesystem::create_directories(HACKCAD_BENCHMARK_FOLDER);
    for (const auto &one : cases)
        std::ofstream(std::filesystem::path(HACKCAD_BENCHMARK_FOLDER) / (std::string(one.name) + ".json"))
            << "{\"benchmark\": \"" << one.name << "\", \"median_ms\": " << one.ms[runs / 2] << ", \"p95_ms\": " << one.ms.back() << "}\n";
}
