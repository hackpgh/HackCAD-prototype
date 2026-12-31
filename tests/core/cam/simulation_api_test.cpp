// The simulation of a job through the C interface (R-CAM-020, R-CAM-021).
#include "block_api.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>

using namespace cam_work;

// trace: R-CAM-020/TC-8, R-CAM-020/C11, F-CAM-4/AC5
TEST(simulation_api, a_result_counts_until_something_of_its_job_changes) {
    Block block;
    const auto taken = block.take();
    const char *moment = nullptr;
    EXPECT_EQ(hc_seek_simulation(taken.get(), 1, &moment), HC_NOT_FOUND);

    // Stopped when nine tenths of it are done.
    double done = 0;
    const auto stopped = simulated(taken.get(), [](void *user, double part) { return static_cast<int>((*static_cast<double *>(user) = part) >= 0.9); }, &done);
    EXPECT_GE(done, 0.9);
    EXPECT_EQ(word(stopped, "outcome"), "not_simulated");
    EXPECT_FALSE(word(stopped, "reason").empty());
    EXPECT_FALSE(stopped.member("key"));
    EXPECT_EQ(hc_seek_simulation(taken.get(), 1, &moment), HC_NOT_FOUND);

    const auto report = simulated(taken.get());
    ASSERT_EQ(word(report, "outcome"), "passed") << json::write(report);
    EXPECT_FALSE(list(report, "unknown").empty());
    EXPECT_EQ(block.shown(word(report, "key")), "current");
    EXPECT_EQ(block.shown("other"), "out_of_date");

    block.run(command("change_operation", {{"operation", text("operation-1")}, {"settings", {json::Object{{"feed", num(1100)}}}}}));
    EXPECT_EQ(block.shown(word(report, "key")), "out_of_date");
    const auto again = simulated(block.take().get());
    EXPECT_NE(word(again, "fingerprint"), word(report, "fingerprint"));
    EXPECT_EQ(block.shown(word(again, "key")), "current");
    // Back to what it was, it is the first one again.
    block.run(command("change_operation", {{"operation", text("operation-1")}, {"settings", {json::Object{{"feed", num(1200)}}}}}));
    EXPECT_EQ(word(simulated(block.take().get()), "fingerprint"), word(report, "fingerprint"));
}

// trace: R-CAM-021/C2, R-CAM-021/C3
TEST(simulation_api, every_moment_has_its_move_and_the_tiles_that_look_different) {
    Block block;
    const auto taken = block.take();
    const auto report = simulated(taken.get());
    const double length = number(report, "length");
    const auto &setup = list(report, "setups").at(0);
    EXPECT_EQ(number(setup, "begin"), 0);
    EXPECT_EQ(number(setup, "end"), length);
    EXPECT_EQ(number(list(setup, "operations").at(0), "end"), length);
    const auto seek = [&](double seconds) {
        const char *moment = nullptr;
        EXPECT_EQ(hc_seek_simulation(taken.get(), seconds, &moment), HC_OK) << hc_last_error();
        return checked(moment, "simulation_moment");
    };
    const auto first = seek(0);
    const auto count = list(first, "tiles").size();
    EXPECT_GT(count, 0U);
    std::size_t triangles = 0;
    for (std::uint32_t tile = 0; tile < count; ++tile) {
        hc_mesh *mesh = nullptr;
        ASSERT_EQ(hc_simulation_tile(taken.get(), tile, &mesh), HC_OK) << hc_last_error();
        triangles += std::unique_ptr<hc_mesh, Freed>(mesh)->triangle_count;
    }
    EXPECT_GE(triangles, 12U);
    hc_mesh *mesh = nullptr;
    EXPECT_EQ(hc_simulation_tile(taken.get(), static_cast<std::uint32_t>(count), &mesh), HC_NOT_FOUND);

    // From move to move to the end, which has none after it.
    double at = 0, moves = 0;
    for (auto now = first; now.member("next"); now = seek(at), ++moves) {
        const double next = number(now, "end") > at + 1e-9 ? number(now, "end") : number(now, "next");
        ASSERT_GT(next, at);
        at = next;
    }
    EXPECT_GT(moves, 10);
    const auto last = seek(length + 100);
    EXPECT_NEAR(number(last, "seconds"), length, 1e-9);
    EXPECT_TRUE(list(seek(length), "tiles").empty());
    EXPECT_FALSE(list(seek(0), "tiles").empty());
}

TEST(simulation_api, wrong_requests_are_refused) {
    Block block;
    hc_simulation *taken = nullptr;
    EXPECT_EQ(hc_take_simulation(block.context(), Block::request("job-7").c_str(), &taken), HC_NOT_FOUND);
    EXPECT_EQ(hc_take_simulation(block.context(), "{}", &taken), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_take_simulation(nullptr, Block::request().c_str(), &taken), HC_BAD_ARGUMENT);
    EXPECT_EQ(taken, nullptr);
    hc_free_simulation(nullptr);
}
