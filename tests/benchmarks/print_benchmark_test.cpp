// How long the orientations of a body of 100 000 triangles (R-PRT-006 TC-5) and the plates of 100 bodies (R-PRT-008 TC-5)
// take. A program of its own, so that nothing else runs beside it in the same process. In a build whose times mean nothing
// it still searches and packs, but holds the times to no budget and records none.
#include "core/print/orient.h"
#include "core/print/plates.h"

#include "core/printers.h"
#include "core/session.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <future>
#include <random>
#include <string>
#include <thread>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "../core/commands.h"
#include "../core/print_shapes.h"
#include "../core/timing.h"
#include "record.h"

namespace {

constexpr double orient_budget_ms = 2000;
constexpr double pack_budget_ms = 5000;

double since(std::chrono::steady_clock::time_point began) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count();
}

/** A dome of about 100 000 triangles, as from a file, its lower part flattened into a foot to stand on. */
kernel::Mesh dome() {
    auto mesh = print_shapes::ball(40, 158, 320);
    for (auto &point : mesh.points)
        point.position.z = std::max(point.position.z, -25.0);
    return mesh;
}

void run(core::Session &session, const std::string &command) {
    ASSERT_TRUE(std::holds_alternative<std::uint64_t>(session.execute(command))) << command;
}

bool holds_to_budget() { return timing::SLOW_BUILD.empty() && !timing::SIMULATOR; }

} // namespace

// R-PRT-006 TC-5: a search stopped by a newer request ends at once; the newer one takes less than 2 s.
TEST(print_benchmark, orientations_of_100000_triangles) {
    const auto mesh = dome();
    ASSERT_GE(mesh.triangles.size(), 100000u);
    const auto solid = core::print::solid_of(mesh, true);
    const core::print::OrientOptions options{.limit = 45, .bed = core::print::Size{.x = 250, .y = 210, .z = 220}, .most = 6};

    std::atomic<bool> newer{false};
    auto first = std::async(std::launch::async, [&] { return core::print::orientations(solid, options, [&] { return newer.load(); }); });
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    const auto asked = std::chrono::steady_clock::now();
    newer = true;
    const auto stopped = first.get();
    const double stopping = since(asked);
    EXPECT_FALSE(stopped) << "the first search ran to its end";

    std::vector<double> times;
    for (int i = 0; i < 3; ++i) {
        const auto began = std::chrono::steady_clock::now();
        const auto found = core::print::orientations(solid, options);
        times.push_back(since(began));
        ASSERT_TRUE(found);
        ASSERT_FALSE(found->candidates.empty());
        EXPECT_TRUE(found->candidates.front().flat) << "it stands on its foot";
    }
    std::ranges::sort(times);
    std::printf("print_orient_100k: %zu triangles, stopped in %.1f ms, median %.1f ms, slowest %.1f ms, budget %.0f ms\n",
                mesh.triangles.size(), stopping, times[1], times[2], orient_budget_ms);
    if (!holds_to_budget())
        GTEST_SKIP() << "built " << timing::SLOW_BUILD << ": the times are not held to the budget";
    bench::record("print_orient_100k", times[1], times[2], orient_budget_ms);
    EXPECT_LT(times[2], orient_budget_ms);
    EXPECT_LT(stopping, 200);
}

// R-PRT-008 TC-5: 100 boxes with sides of 10 to 80 mm, the same each time, from their shapes to their plates.
TEST(print_benchmark, plates_of_100_bodies) {
    core::Session session;
    std::mt19937 random(50);
    std::uniform_int_distribution<int> side(10, 80);
    for (int n = 1; n <= 100; ++n) {
        run(session, commands::part("Box " + std::to_string(n)));
        run(session, commands::extrude("part-" + std::to_string(n), side(random), side(random), side(random)));
    }
    const auto &mk4 = *core::find_printer(core::builtin_printers(), "prusa-mk4");
    run(session, commands::make("set_printer", json::write(json::Value{json::Object{{"printer", core::source_json(mk4)}}})));
    const auto model = session.document().snapshot();
    const json::Value args{json::Object{}};

    std::vector<double> times;
    std::string first;
    for (int i = 0; i < 3; ++i) {
        const auto began = std::chrono::steady_clock::now();
        const auto packed = core::print::read_pack(*model, args, {});
        times.push_back(since(began));
        ASSERT_TRUE(packed.member("packing")) << json::write(packed);
        const auto text = json::write(*packed.member("packing"));
        if (first.empty())
            first = text;
        EXPECT_EQ(text, first) << "the same plates each time";
    }
    std::ranges::sort(times);
    std::printf("print_pack_100: %zu plates, median %.1f ms, slowest %.1f ms, budget %.0f ms\n",
                json::parse(first)->member("plates")->as<json::Array>()->size(), times[1], times[2], pack_budget_ms);
    if (!holds_to_budget())
        GTEST_SKIP() << "built " << timing::SLOW_BUILD << ": the times are not held to the budget";
    bench::record("print_pack_100", times[1], times[2], pack_budget_ms);
    EXPECT_LT(times[2], pack_budget_ms);
}
