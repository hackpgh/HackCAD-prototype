// How long the ghost of an extrude takes on a body of about 200 faces (R-FEAT-008 C1). A program of its own, so that nothing
// else runs beside it. Of the four solid tools that the test case names only the extrude exists yet; fillet, hole and shell
// are measured here once they are built.
#include "hackcad/hc_api.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "../core/commands.h"
#include "../core/preview_work.h"
#include "../core/timing.h"

namespace {

constexpr double budget_ms = 100;
constexpr int runs = timing::SLOW_BUILD.empty() ? 100 : 10; // a slow build is for the counts only
constexpr int columns = 10, rows = 4;                     // 40 studs of 5 faces each, on a block of 6

/** A line of a sketch. */
std::string line(int id, double x1, double y1, double x2, double y2) {
    return R"({"id":"line-)" + std::to_string(id) + R"(","kind":"line","start":[)" + std::to_string(x1) + "," + std::to_string(y1) +
           "],\"end\":[" + std::to_string(x2) + "," + std::to_string(y2) + "]}";
}

/** The block of preview_work with a grid of studs on its top: one join of 40 squares of a second sketch. */
hc_context *studded() {
    hc_context *context = preview_work::tower_of(1);
    std::string entities, regions;
    for (int i = 0; i < columns * rows; ++i) {
        const double x = 0.5 + (i % columns) * 2.0, y = 0.5 + (i / columns) * 2.0, s = 1.2;
        const int n = 100 + 4 * i;
        entities += std::string(entities.empty() ? "" : ",") + line(n, x, y, x + s, y) + "," + line(n + 1, x + s, y, x + s, y + s) + "," +
                    line(n + 2, x + s, y + s, x, y + s) + "," + line(n + 3, x, y + s, x, y);
        regions += std::string(regions.empty() ? "" : ",") + "\"line-" + std::to_string(n) + "+line-" + std::to_string(n + 1) + "+line-" +
                   std::to_string(n + 2) + "+line-" + std::to_string(n + 3) + "\"";
    }
    const std::string top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    EXPECT_EQ(hc_execute(context,
                         commands::make("add_sketch", R"({"part":"part-1","attachment":{"face":)" + top + R"(},"entities":[)" +
                                                          entities + R"(],"constraints":[]})")
                             .c_str(),
                         nullptr),
              HC_OK)
        << hc_last_error();
    EXPECT_EQ(hc_execute(context,
                         commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":[)" + regions +
                                                           R"(],"distance":2,"operation":"join","body":"extrude-1"})")
                             .c_str(),
                         nullptr),
              HC_OK)
        << hc_last_error();
    EXPECT_EQ(hc_wait_rebuild(context, 120000), HC_OK) << hc_last_error();
    (void)preview_work::ready(context);
    return context;
}

/** How many faces a body has, from its mesh. */
std::size_t faces(hc_context *context, const char *body) {
    const hc_mesh *mesh = nullptr;
    EXPECT_EQ(hc_fetch_mesh(context, body, 0.05, 12, &mesh), HC_OK) << hc_last_error();
    if (!mesh)
        return 0;
    std::uint32_t most = 0;
    for (std::size_t i = 0; i < mesh->triangle_count; ++i)
        most = std::max(most, mesh->triangle_faces[i]);
    hc_free_mesh(mesh);
    return std::size_t{most} + 1;
}

} // namespace

// R-FEAT-008 TC-2, for the extrude
TEST(preview_benchmark, of_an_extrude_on_a_body_of_200_faces) {
    hc_context *context = studded();
    ASSERT_GE(faces(context, "extrude-1"), 200u);
    std::vector<double> ms;
    for (int i = 0; i < runs; ++i) {
        std::uint64_t number = 0;
        const auto began = std::chrono::steady_clock::now();
        ASSERT_EQ(hc_request_preview(context, preview_work::join(3.0 + (i % 20) * 0.25).c_str(), &number), HC_OK) << hc_last_error();
        bool done = false;
        while (!done) {
            for (const auto one : preview_work::ready(context))
                done = done || one == number;
            if (!done)
                std::this_thread::sleep_for(std::chrono::microseconds(200));
        }
        ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count());
        const char *result = nullptr;
        const hc_mesh *mesh = nullptr;
        ASSERT_EQ(hc_take_preview(context, &result, &mesh), HC_OK) << hc_last_error();
        EXPECT_NE(mesh, nullptr) << result;
        hc_free_mesh(mesh);
    }
    hc_destroy(context);
    std::sort(ms.begin(), ms.end());
    const auto p95 = ms[ms.size() * 95 / 100 - 1];
    std::printf("preview_extrude_200: median %.1f ms, 95th %.1f ms, longest %.1f ms, budget %.0f ms\n", ms[ms.size() / 2], p95,
                ms.back(), budget_ms);
    if (!timing::SLOW_BUILD.empty() || timing::SIMULATOR || timing::WEBASSEMBLY)
        return; // no time to judge
    EXPECT_LT(p95, budget_ms * timing::slower()) << "95 of 100 previews within the budget";
    std::filesystem::create_directories(HACKCAD_BENCHMARK_FOLDER);
    std::ofstream(std::filesystem::path(HACKCAD_BENCHMARK_FOLDER) / "preview_extrude_200.json")
        << R"({"benchmark": "preview_extrude_200", "median_ms": )" << ms[ms.size() / 2] << R"(, "p95_ms": )" << p95 << "}\n";
}
