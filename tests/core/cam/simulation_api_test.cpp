// The simulation of a job through the C interface (R-CAM-020, R-CAM-021).
#include "../commands.h"
#include "cam_work.h"
#include "hackcad/hc_api.h"
#include "one_cut.h"
#include "simulated.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <utility>

using namespace cam_work;

namespace {

double number(const json::Value &object, const char *name) { return *object.member(name)->as<double>(); }

struct Freed {
    void operator()(hc_context *one) const { hc_destroy(one); }
    void operator()(hc_simulation *one) const { hc_free_simulation(one); }
    void operator()(hc_mesh *one) const { hc_free_mesh(one); }
};
using Taken = std::unique_ptr<hc_simulation, Freed>;

json::Value checked(const char *text, const char *definition) {
    auto parsed = json::parse(text);
    EXPECT_TRUE(parsed) << text;
    EXPECT_EQ(schema::check(*parsed, *schema::definition(definition)).value_or(""), "") << text;
    return *std::move(parsed);
}

/** A block whose outline is cut out of its blank. */
class Block {
  public:
    Block() : context_(hc_create()) {
        run(commands::part("Block"));
        run(commands::extrude("part-1", 60, 40, 10));
        auto job = Mill::job_args("extrude-1", known_machine());
        job.emplace("material", text("softwood"));
        run(command("add_job", std::move(job)));
        run(command("add_operation", {{"setup", text("setup-1")}, {"type", text("contour")}, {"geometry", {json::Array{side_of("extrude-1", 1), side_of("extrude-1", 2), side_of("extrude-1", 3), side_of("extrude-1", 4)}}}}));
        run(command("change_operation", with_bit("operation-1", flat(6), cutting({{"side", text("outside")}, {"tabs", tabs(4, 6, 3)}}))));
        EXPECT_EQ(hc_wait_rebuild(context_.get(), 60000), HC_OK) << hc_last_error();
    }
    void run(const std::string &one) { EXPECT_EQ(hc_execute(context_.get(), one.c_str(), nullptr), HC_OK) << one << ": " << hc_last_error(); }

    static std::string request(const std::string &job = "job-1") { return json::write({json::Object{{"job", text(job)}, {"machines", {json::Array{cam::to_json(known_machine())}}}}}); }
    Taken take() {
        hc_simulation *taken = nullptr;
        EXPECT_EQ(hc_take_simulation(context_.get(), request().c_str(), &taken), HC_OK) << hc_last_error();
        return Taken(taken);
    }
    /** What the view `jobs` says of a simulation with a key. */
    std::string shown(const std::string &key) {
        const json::Value args{json::Object{{"machines", {json::Array{cam::to_json(known_machine())}}}, {"simulated", {json::Object{{"job-1", text(key)}}}}}};
        const char *answer = nullptr;
        EXPECT_EQ(hc_query(context_.get(), "jobs", json::write(args).c_str(), &answer), HC_OK) << hc_last_error();
        return word(list(checked(answer, "view:jobs"), "jobs").at(0), "simulation");
    }
    hc_context *context() { return context_.get(); }

  private:
    std::unique_ptr<hc_context, Freed> context_;
};

json::Value simulated(hc_simulation *taken, hc_simulation_progress progress = nullptr, void *user = nullptr) {
    const char *report = nullptr;
    EXPECT_EQ(hc_run_simulation(taken, progress, user, &report), HC_OK) << hc_last_error();
    return checked(report, "simulation_report");
}

} // namespace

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
