// The order of parameters, loops, what is worked out again, renaming and deleting (R-PRM-003, R-PRM-004).
#include "core/bodies.h"
#include "core/params/parameters.h"
#include "core/profiles.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <thread>

#include "params_fixtures.h"

using namespace params_fixtures;
namespace params = core::params;

namespace {

const std::string ARROW = " \xE2\x86\x92 ";

std::string loop(const std::vector<std::string> &names) { return params::loop_text(names); }

// The features and parameters that the last change replaced.
std::set<std::string> changed(const core::Model &before, const core::Model &after) {
    std::set<std::string> result;
    for (const auto &entity : core::compare(before, after).changed)
        result.insert(entity.id);
    return result;
}

double height(const core::Document &document, const std::string &body) {
    const auto shape = core::shape(*document.snapshot(), body);
    if (!shape || !*shape) {
        ADD_FAILURE() << body << " has no shape";
        return 0;
    }
    return setting(document, body, "distance");
}

// A project with `wall` and `inner`, and a block with a wall of it.
void build(core::Document &document) {
    run(document, add("width", "40", "length"));
    run(document, add("wall", "2", "length"));
    run(document, add("inner", "width - 2 * wall", "length"));
    run(document, commands::part("Box"));
    run(document, extrude("part-1", "40", "20", "wall"));
}

} // namespace

// R-PRM-003 TC-1
TEST(params_order, any_order_in_the_list) {
    // A file can have them in any order; a command adds a formula only after what it uses.
    core::Document document;
    run(document, add("rail_len", "1", "length"));
    run(document, add("belt", "rail_len * 2", "length"));
    run(document, add("travel", "500", "length"));
    run(document, add("plate", "8", "length"));
    run(document, edit(id_of(document, "rail_len"), "travel + 100"));
    EXPECT_EQ(value(document, "rail_len"), 600);
    EXPECT_EQ(value(document, "belt"), 1200);
    const auto before = document.snapshot();
    run(document, edit(id_of(document, "travel"), "1000"));
    EXPECT_EQ(value(document, "rail_len"), 1100);
    EXPECT_EQ(value(document, "belt"), 2200);
    auto model = *document.snapshot();
    EXPECT_EQ(params::settle(model, {id_of(document, "travel")}), (std::vector<std::string>{"travel", "rail_len", "belt"}));
    EXPECT_EQ(before->parameters.back(), document.snapshot()->parameters.back()) << "plate is shared, not worked out again";
    // The same from a file, where a value is never read.
    const auto read = core::read(core::write(*document.snapshot()));
    const auto *again = std::get_if<core::Model>(&read);
    ASSERT_TRUE(again);
    EXPECT_EQ(std::get<params::Quantity>(params::named(*again, "belt")->value).value, 2200);
}

// R-PRM-003 TC-2
TEST(params_order, loops_are_refused_and_named) {
    core::Document document;
    run(document, add("a", "5", "length"));
    run(document, add("b", "a - 1", "length"));
    run(document, add("c5", "1", "length"));
    for (int i = 4; i > 0; --i)
        run(document, add("c" + std::to_string(i), "c" + std::to_string(i + 1), "length"));
    const auto before = document.snapshot();
    const auto c5 = id_of(document, "c5"), a = id_of(document, "a");
    EXPECT_EQ(refusal(document, edit(a, "b + 1")), loop({"a", "b", "a"}));
    EXPECT_NE(loop({"a", "b", "a"}).find("a" + ARROW + "b" + ARROW + "a"), std::string::npos);
    EXPECT_EQ(refusal(document, edit(a, "a + 1")), loop({"a", "a"}));
    EXPECT_EQ(refusal(document, edit(c5, "c1")), loop({"c5", "c1", "c2", "c3", "c4", "c5"}));
    EXPECT_EQ(before, document.snapshot());
    EXPECT_EQ(value(document, "a"), 5);
    EXPECT_EQ(value(document, "b"), 4);
}

// R-PRM-003 TC-3, with extrudes: there are no other features with formulas yet, and no cache of shapes.
TEST(params_order, only_features_that_use_it_are_replaced) {
    core::Document document;
    run(document, add("wall", "2", "length"));
    run(document, add("side", "wall * 2", "length"));
    run(document, commands::part("Box"));
    std::set<std::string> expected{id_of(document, "wall"), id_of(document, "side")};
    for (int i = 1; i <= 20; ++i) {
        const bool uses = i >= 8 && i % 2 == 0;
        run(document, extrude("part-1", uses ? "wall + 10" : "10", i == 9 ? "side" : "10", "5"));
        if (uses || i == 9)
            expected.insert("extrude-" + std::to_string(i));
    }
    const auto before = document.snapshot();
    run(document, edit(id_of(document, "wall"), "2.4"));
    EXPECT_EQ(changed(*before, *document.snapshot()), expected);
    EXPECT_NEAR(setting(document, "extrude-8", "width"), 12.4, 1e-9);
    EXPECT_NEAR(setting(document, "extrude-9", "depth"), 4.8, 1e-9);
    EXPECT_EQ(before->parts[0]->features[0], document.snapshot()->parts[0]->features[0]);
}

// R-PRM-003 TC-4, with an extrude whose distance cannot be built
TEST(params_order, a_value_no_body_can_have_is_an_error_of_that_body) {
    core::Document document;
    run(document, add("wall", "2", "length"));
    run(document, commands::part("Box"));
    run(document, extrude("part-1", "40", "20", "10"));
    run(document, extrude("part-1", "40", "20", "wall - 1"));
    EXPECT_EQ(height(document, "extrude-2"), 1);
    run(document, edit(id_of(document, "wall"), "0.5"));
    EXPECT_EQ(value(document, "wall"), 0.5) << "the value is kept";
    EXPECT_EQ(height(document, "extrude-1"), 10);
    const auto shape = core::shape(*document.snapshot(), "extrude-2");
    ASSERT_TRUE(shape);
    ASSERT_FALSE(*shape);
    EXPECT_NE(shape->failure().reason.find("distance"), std::string::npos) << shape->failure().reason;
    run(document, edit(id_of(document, "wall"), "3"));
    EXPECT_EQ(height(document, "extrude-2"), 2) << "it is built again";
}

// R-PRM-003 TC-5
namespace {

// Whether the times of this build are held to the limit: not with sanitizers, nor without optimisation.
#if !defined(NDEBUG) || defined(__SANITIZE_ADDRESS__)
constexpr bool TIMED = false;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer) || __has_feature(undefined_behavior_sanitizer)
constexpr bool TIMED = false;
#else
constexpr bool TIMED = true;
#endif
#else
constexpr bool TIMED = true;
#endif

// One batch of 100 changes to the first parameter of each of 50 chains: the evaluation times, sorted, in milliseconds.
// `pause` is time added to each evaluation, to show that the check notices a slow engine.
std::vector<double> five_hundred_batch(core::Document &document, std::chrono::microseconds pause = {}) {
    std::vector<double> times;
    for (int round = 0; round < 100; ++round) {
        auto model = *document.snapshot();
        std::vector<std::string> heads;
        for (auto &parameter : model.parameters)
            if (parameter->name.ends_with("_0")) {
                core::Parameter copy = *parameter;
                copy.formula = std::to_string(round + 2);
                heads.push_back(copy.id);
                parameter = std::make_shared<const core::Parameter>(std::move(copy));
            }
        const auto began = std::chrono::steady_clock::now();
        const auto names = params::settle(model, heads);
        if (pause.count())
            std::this_thread::sleep_for(pause);
        times.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count());
        EXPECT_EQ(names.size(), 500u);
        EXPECT_EQ(std::get<params::Quantity>(params::named(model, "p49_9")->value).value, round + 11);
    }
    std::sort(times.begin(), times.end());
    return times;
}

// The best 95th percentile of up to `batches` batches, each printed; it stops at the first batch under `limit`. A shared
// computer holds a few rounds of one batch up, hardly all of several, so the best batch is the engine's time.
double best_p95(core::Document &document, const char *what, std::chrono::microseconds pause, double limit, int batches = 5) {
    double best = 1e9;
    for (int batch = 1; batch <= batches && best >= limit; ++batch) {
        const auto times = five_hundred_batch(document, pause);
        best = std::min(best, times[95]);
        std::printf("%s, batch %d: median %.3f ms, p95 %.3f ms\n", what, batch, times[50], times[95]);
    }
    return best;
}

} // namespace

TEST(params_order, five_hundred_are_quick) {
    core::Document document;
    for (int chain = 0; chain < 50; ++chain)
        for (int i = 0; i < 10; ++i) {
            const auto name = "p" + std::to_string(chain) + "_" + std::to_string(i);
            run(document, add(name, i ? "p" + std::to_string(chain) + "_" + std::to_string(i - 1) + " + 1" : "1", "length"));
        }
    constexpr double LIMIT = 5;
    const auto best = best_p95(document, "500 parameters", {}, LIMIT);
    // Compiled in every build, so that nothing is left unused where the times mean nothing.
    if constexpr (TIMED) {
        EXPECT_LT(best, LIMIT);
        // An engine that really is slow is noticed, in every batch.
        EXPECT_GE(best_p95(document, "500 parameters made slow on purpose", std::chrono::microseconds(6000), LIMIT, 3), LIMIT);
    }
}

// R-PRM-004 TC-1
TEST(params_uses, a_new_name_goes_into_every_formula) {
    core::Document document;
    build(document);
    run(document, add("wall_top", "9", "length"));
    const auto before = core::write(*document.snapshot());
    run(document, rename(id_of(document, "wall"), "shell_t"));
    EXPECT_EQ(named(document, "inner").formula, "width - 2 * shell_t");
    EXPECT_EQ(formula(document, "extrude-1", "distance"), "shell_t");
    EXPECT_EQ(named(document, "wall_top").formula, "9");
    EXPECT_EQ(value(document, "inner"), 36);
    EXPECT_EQ(setting(document, "extrude-1", "distance"), 2);
    EXPECT_FALSE(refusal(document, rename(id_of(document, "shell_t"), "Inner")).empty());
    ASSERT_TRUE(document.undo());
    EXPECT_EQ(core::write(*document.snapshot()), before);
}

// R-PRM-004 TC-2
TEST(params_uses, its_value_takes_its_place) {
    core::Document document;
    build(document);
    const auto wall = id_of(document, "wall");
    EXPECT_EQ(refusal(document, remove(wall)), "wall is used in 2 places");
    run(document, remove(wall, R"({"value":"now"})"));
    EXPECT_EQ(named(document, "inner").formula, "width - 2 * 2 mm");
    EXPECT_EQ(value(document, "inner"), 36);
    EXPECT_EQ(height(document, "extrude-1"), 2);
    EXPECT_FALSE(params::named(*document.snapshot(), "wall"));
    ASSERT_TRUE(document.undo());
    EXPECT_EQ(params::uses(*document.snapshot(), "wall").size(), 2u);
    EXPECT_EQ(named(document, "inner").formula, "width - 2 * wall");
}

// R-PRM-004 TC-3
TEST(params_uses, another_takes_its_place_unless_it_makes_a_loop) {
    core::Document document;
    build(document);
    run(document, add("rim", "inner / 10", "length"));
    run(document, add("lip", "3", "length"));
    run(document, add("tilt", "15", "angle"));
    const auto wall = id_of(document, "wall");
    const auto by = [&](const char *name) { return R"({"parameter":")" + id_of(document, name) + "\"}"; };
    const auto before = document.snapshot();
    EXPECT_EQ(refusal(document, remove(wall, by("rim"))), loop({"inner", "rim", "inner"}));
    EXPECT_FALSE(refusal(document, remove(wall, by("tilt"))).empty());
    EXPECT_EQ(before, document.snapshot());
    run(document, remove(wall, by("lip")));
    EXPECT_EQ(named(document, "inner").formula, "width - 2 * lip");
    EXPECT_EQ(value(document, "inner"), 34);
    EXPECT_EQ(setting(document, "extrude-1", "distance"), 3);
}

// R-PRM-004 C4: no part changes its size when a number typed in inches gives way to its value.
TEST(params_uses, a_number_gives_way_without_a_change_of_size) {
    core::Document document;
    run(document, commands::make("set_units", R"({"units":"in_fractions"})"));
    run(document, add("gap", "3"));
    run(document, commands::make("set_units", R"({"units":"mm"})"));
    run(document, add("inner", "gap + 2 mm", "length"));
    const auto size = value(document, "inner");
    run(document, remove(id_of(document, "gap"), R"({"value":"now"})"));
    EXPECT_NEAR(value(document, "inner"), size, 1e-9) << named(document, "inner").formula;
}
