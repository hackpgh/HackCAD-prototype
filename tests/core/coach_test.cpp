// The view `coach` (R-APP-017): what a failed step is, why it failed with the sizes that were measured, and the largest size that
// builds, found by trying it.
#include "core/eval/steps.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/queries.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <regex>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "eval_fixtures.h"

namespace {

const std::string END = "extrude-1/region(line-1,line-2,line-3,line-4)/end";

// The edge between the top of the block and one of its sides, as add_fillet takes it.
std::string top_edge(int line) {
    const auto side = "extrude-1/line-" + std::to_string(line) + "/side";
    return R"({"feature":"extrude-1","path":")" + std::min(side, END) + "+" + std::max(side, END) + R"("})";
}

struct Block : commands::Work {
    double seconds = 0;

    Block(double width, double depth, double height) {
        good(commands::part("Part"));
        good(commands::extrude("part-1", width, depth, height));
    }
    json::Value coach(const std::string &feature) {
        const auto start = std::chrono::steady_clock::now();
        auto read = core::apart_views().at("coach")(model(), *json::parse(R"({"feature":")" + feature + R"("})"), {});
        seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        return read;
    }
    std::string state(const std::string &feature) {
        const auto read = coach(feature);
        return *read.member("state")->as<std::string>();
    }
};

std::string text(const json::Value &read, const char *name) {
    const auto *found = read.member(name);
    return found && found->as<std::string>() ? *found->as<std::string>() : std::string();
}

// Checks the coach of a failed step and its first fix: the largest tidy size that builds.
void coached(Block &work, const std::string &feature, const std::string &type, const std::string &key, double failing,
             const std::string &measured) {
    const auto read = work.coach(feature);
    EXPECT_LE(work.seconds, 1.0);
    EXPECT_EQ(text(read, "state"), "failed");
    const auto what = text(read, "what");
    EXPECT_NE(what.find(text(read, "name")), std::string::npos) << what;
    const auto why = text(read, "why");
    EXPECT_TRUE(std::regex_search(why, std::regex("\\b" + measured + "(\\.0+)? mm"))) << why;
    const auto *fix = read.member("fix");
    ASSERT_NE(fix, nullptr) << json::write(read);
    const double value = *fix->member("value")->as<double>();
    EXPECT_LT(value, failing);
    EXPECT_GT(value, 0);
    EXPECT_NEAR(std::fmod(value, 0.5), 0, 1e-9) << value;
    EXPECT_EQ(text(*fix, "command"), "edit_" + type);
    EXPECT_NE(text(*fix, "text").find("Try "), std::string::npos);

    ASSERT_EQ(work.run(commands::make(text(*fix, "command"), json::write(*fix->member("args")))), "ok");
    EXPECT_EQ(work.state(feature), "built");
    ASSERT_EQ(work.run(commands::make("edit_" + type, R"({"feature":")" + feature + R"(",")" + key + R"(":)" + std::to_string(value + 0.5) +
                                                         "}")),
              "ok");
    EXPECT_EQ(work.state(feature), "failed");
}

} // namespace

// R-APP-017 TC-1: a fillet too large for a plate, and a shell too thick for a cube.
TEST(coach, gives_the_measured_cause_and_the_largest_size_that_builds) {
    Block plate(20, 20, 3);
    plate.good(commands::make("add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[)" + top_edge(1) + "," + top_edge(2) + "," +
                                                top_edge(3) + "," + top_edge(4) + R"(]}],"sizeA":4})"));
    coached(plate, "fillet-1", "fillet", "sizeA", 4, "3");

    Block cube(10, 10, 10);
    cube.good(commands::make("add_shell", R"({"part":"part-1","body":"extrude-1","faces":[{"feature":"extrude-1","path":")" + END +
                                              R"("}],"wall":6})"));
    coached(cube, "shell-1", "shell", "wall", 6, "10");
}

// A step that is built has nothing to coach; one that is not there neither.
TEST(coach, says_only_the_state_of_a_step_that_did_not_fail) {
    Block plate(20, 20, 3);
    const auto read = plate.coach("extrude-1");
    EXPECT_EQ(text(read, "state"), "built");
    EXPECT_EQ(read.member("fix"), nullptr);
    EXPECT_EQ(text(plate.coach("fillet-9"), "state"), "");
}

// R-APP-017 C6, C7: a failure that the coach does not know is explained in general words, with the text of the kernel apart, and
// the steps after it are counted.
TEST(coach, explains_an_unknown_failure_and_counts_the_steps_after_it) {
    Block plate(20, 20, 7);
    const evals::Probed failing([](const eval::Step &step) -> std::optional<kernel::Failure> {
        if (step.id != "fillet-1")
            return std::nullopt;
        return kernel::Failure{.error = kernel::Error::kernel_failure, .reason = "BRep_API: command not done"};
    });
    const auto edges = [](int line) { return R"({"part":"part-1","groups":[{"letter":"A","edges":[)" + top_edge(line) + "]}],\"sizeA\":1.25}"; };
    plate.good(commands::make("add_fillet", edges(1)));
    plate.good(commands::make("add_chamfer", edges(2)));
    plate.good(commands::make("add_chamfer", edges(3)));
    const auto read = plate.coach("fillet-1");
    EXPECT_EQ(text(read, "state"), "failed");
    EXPECT_EQ(read.member("later")->as<double>() ? *read.member("later")->as<double>() : -1, 2);
    EXPECT_EQ(text(read, "why").find("BRep"), std::string::npos) << text(read, "why");
    EXPECT_FALSE(text(read, "why").empty());
    EXPECT_FALSE(text(read, "other").empty());
    EXPECT_NE(text(read, "details").find("BRep_API: command not done"), std::string::npos);
}
