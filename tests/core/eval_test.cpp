// Computing the steps of a model (R-HIST-001) and what becomes of failures (R-HIST-003).
#include "core/document.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/json.h"
#include "core/kernel/retry.h"
#include "core/model.h"
#include "core/params/sizes.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "eval_fixtures.h"

using namespace eval;

namespace {

/** Computes plans with one cache, and notes the steps that were really computed. */
struct Bench {
    Cache cache;
    std::vector<std::string> computed;
    std::string fails = {}; ///< The ID of a step that is to fail.
    Results last;
    evals::Probed probe{[this](const Step &step) -> std::optional<kernel::Failure> {
        computed.push_back(step.id);
        if (step.id == fails)
            return kernel::Failure{kernel::Error::kernel_failure, "It was asked to."};
        return {};
    }};

    explicit Bench(std::size_t limit = Cache::LIMIT) : cache(limit) {}

    const Results &run(const Plan &plan) {
        computed.clear();
        How how{cache, evals::types()};
        how.last_good = &last;
        auto results = evaluate(plan, how);
        EXPECT_TRUE(results);
        last = std::move(*results);
        EXPECT_EQ(last.evaluated, computed.size());
        return last;
    }
};

/** Extrude 1, Fillet 2 and Shell 3 of R-HIST-001 TC-1. */
Plan lidless_box(double radius = 2) {
    return {{{"block-1", "part-1", {evals::block_step(1, 10), evals::step("fillet", 2, {{"radius", radius}}),
                                    evals::step("shell", 3, {{"wall", 1}})}}}};
}

} // namespace

// R-HIST-001 TC-1
TEST(eval, computes_only_the_changed_step_and_those_after_it) {
    using Steps = std::vector<std::string>;
    Bench bench;
    const auto first = bench.run(lidless_box());
    EXPECT_EQ(bench.computed, (Steps{"block-1", "fillet-2", "shell-3"}));
    ASSERT_TRUE(first.bodies[0].solid);
    const double height = 10, cut = 4 * 2 * 2 * height, inside = 32 * 22 * 6;
    EXPECT_NEAR(evals::volume(first.bodies[0]), 40 * 30 * height - cut - inside, 1e-6);

    const auto wider = bench.run(lidless_box(3));
    EXPECT_EQ(bench.computed, (Steps{"fillet-2", "shell-3"}));
    EXPECT_NE(wider.bodies[0].key, first.bodies[0].key);

    const auto back = bench.run(lidless_box());
    EXPECT_EQ(bench.computed, Steps{});
    EXPECT_EQ(back.bodies[0].key, first.bodies[0].key);
    EXPECT_EQ(back.bodies[0].solid, first.bodies[0].solid);
}

// R-HIST-001 TC-2
TEST(eval, a_suppressed_step_passes_on_what_it_gets) {
    Bench bench;
    auto plan = lidless_box();
    plan.bodies.push_back({"block-9", "part-2", {evals::block_step(9, 5)}});
    bench.run(plan);
    auto until_fillet = plan;
    until_fillet.bodies[0].steps.pop_back();
    const auto fillet = bench.run(until_fillet).bodies[0];

    plan.bodies[0].steps[2].suppressed = true;
    const auto &now = bench.run(plan);
    EXPECT_TRUE(bench.computed.empty());
    EXPECT_EQ(now.bodies[0].key, fillet.key);
    EXPECT_EQ(evals::volume(now.bodies[0]), evals::volume(fillet));
    EXPECT_EQ(evals::states(now.bodies[0]), "built built suppressed");
    EXPECT_TRUE(now.bodies[0].up_to_date);
}

// R-HIST-001 TC-3
TEST(eval, gives_the_same_with_a_small_cache) {
    const Plan plan{{evals::tower(50)}};
    naming::FaceNames names;
    double volume = 0;
    for (const std::size_t limit : {std::size_t{512} << 20, std::size_t{1} << 20}) {
        Bench bench(limit);
        for (int i = 0; i < 5; ++i) {
            const auto &body = bench.run(plan).bodies[0];
            ASSERT_TRUE(body.up_to_date);
            if (names.empty()) {
                names = body.solid->faces;
                volume = evals::volume(body);
                EXPECT_GT(names.size(), 200u);
            }
            EXPECT_EQ(body.solid->faces, names);
            EXPECT_NEAR(evals::volume(body), volume, 1e-9 * volume);
            EXPECT_LE(bench.cache.size(), limit);
            EXPECT_EQ(bench.computed.empty(), i > 0 && limit > (1u << 20)) << "the small one is too small for all steps";
        }
    }
}

// R-HIST-001.C6: in whatever order the results came to the cache.
TEST(eval, the_order_of_rebuilds_does_not_matter) {
    const Plan one = lidless_box(2), two = lidless_box(3);
    const auto last_of = [](const std::vector<Plan> &plans) {
        Bench bench;
        for (const auto &plan : plans)
            bench.run(plan);
        return bench.last;
    };
    const auto a = last_of({one, two}), b = last_of({two, one, two});
    EXPECT_EQ(a.bodies[0].key, b.bodies[0].key);
    EXPECT_EQ(a.bodies[0].solid->faces, b.bodies[0].solid->faces);
    EXPECT_EQ(evals::volume(a.bodies[0]), evals::volume(b.bodies[0]));
}

TEST(eval, stops_before_the_next_step) {
    Cache cache;
    std::atomic<bool> stop{false};
    int computed = 0;
    evals::Probed probe([&](const Step &) -> std::optional<kernel::Failure> {
        stop = ++computed == 2;
        return {};
    });
    How how{cache, evals::types()};
    how.stop = &stop;
    EXPECT_FALSE(evaluate(lidless_box(), how));
    EXPECT_EQ(computed, 2);
    EXPECT_EQ(cache.count(), 2u) << "what was finished is kept";
}

// R-HIST-003 TC-1
TEST(eval, a_failed_step_keeps_the_last_good_shape) {
    const Plan plan{{evals::tower(10)}};
    for (std::size_t k = 2; k <= 10; ++k) {
        Bench bench;
        const auto good = evals::volume(bench.run(plan).bodies[0]);
        Plan edited{{evals::tower(10, 12)}};
        bench.fails = edited.bodies[0].steps[k - 1].id;
        const auto &body = bench.run(edited).bodies[0];
        EXPECT_EQ(bench.computed.size(), k) << "nothing after the failed step is tried";
        std::string expected;
        for (std::size_t i = 1; i <= 10; ++i)
            expected += std::string(i == 1 ? "" : " ") + (i < k ? "built" : i == k ? "failed" : "not_built");
        EXPECT_EQ(evals::states(body), expected);
        EXPECT_FALSE(body.up_to_date);
        EXPECT_EQ(body.failed, edited.bodies[0].steps[k - 1].name);
        EXPECT_EQ(evals::volume(body), good);
        EXPECT_EQ(body.steps[k - 1].failure->reason, "It was asked to.");
        if (k < 10) {
            EXPECT_EQ(body.steps[9].waits_for, body.failed);
        }

        // The last good shape outlives a second failure, and goes when all is well.
        bench.run({{evals::tower(10, 13)}});
        EXPECT_EQ(evals::volume(bench.last.bodies[0]), good);
        bench.fails.clear();
        EXPECT_TRUE(bench.run(edited).bodies[0].up_to_date);
        EXPECT_GT(evals::volume(bench.last.bodies[0]), good);
    }
}

// R-HIST-003 TC-3, with bodies for parts
TEST(eval, a_failure_stays_with_those_that_need_it) {
    const auto plan = [](double a, double b) {
        auto socket = evals::step("socket", 5, {});
        socket.uses = {"block-1"};
        return Plan{{{"block-1", "part-a", {evals::block_step(1, a, 10, 10), evals::step("boss", 2, {{"x", 1}, {"y", 1}, {"height", a + 2}})}},
                     {"block-3", "part-b", {evals::block_step(3, b)}},
                     {"block-4", "part-c", {evals::block_step(4, 30), socket}}}};
    };
    Bench bench;
    const auto c = evals::volume(bench.run(plan(10, 10)).bodies[2]);
    EXPECT_NEAR(c, 40 * 30 * 30 - 1000 - 8, 1e-6);
    bench.fails = "boss-2";
    const auto &now = bench.run(plan(11, 20));
    EXPECT_NEAR(evals::volume(now.bodies[1]), 40 * 30 * 20, 1e-6);
    EXPECT_TRUE(now.bodies[1].up_to_date);
    EXPECT_EQ(evals::volume(now.bodies[2]), c);
    EXPECT_FALSE(now.bodies[2].up_to_date);
    EXPECT_EQ(now.bodies[2].failed, "Boss 2");
    const auto *a = now.body("block-1"); // as an export would ask
    ASSERT_TRUE(a && a->solid);
    EXPECT_FALSE(a->up_to_date);
    EXPECT_EQ(a->failed, "Boss 2");
    EXPECT_EQ(now.body("block-8"), nullptr);

    // Without a last good shape of A there is nothing to make C from.
    Bench fresh;
    fresh.fails = "boss-2";
    const auto &first = fresh.run(plan(11, 20));
    EXPECT_FALSE(first.bodies[0].solid);
    EXPECT_EQ(evals::states(first.bodies[2]), "built not_built");
    EXPECT_EQ(first.bodies[2].steps[1].waits_for, "Boss 2");
    EXPECT_TRUE(first.bodies[1].up_to_date);
}

// R-HIST-003.C2: whatever goes wrong has a kind, a reason and an advice.
TEST(eval, every_fault_becomes_a_failure) {
    Registry types = evals::types();
    types["throws"] = {1, [](const Inputs &) -> kernel::Result<Solid> { throw std::runtime_error("no such edge"); }};
    types["throws_anything"] = {1, [](const Inputs &) -> kernel::Result<Solid> { throw 7; }};
    auto formula = evals::block_step(1, 10);
    formula.problem = kernel::Failure{kernel::Error::bad_input, "`wall` has no value."};
    auto lost = evals::step("socket", 1, {});
    lost.uses = {"block-7"};
    const struct {
        Step step;
        const char *says;
    } cases[] = {{evals::step("throws", 1, {}), "no such edge"},
                 {evals::step("throws_anything", 1, {}), "unknown reason"},
                 {evals::step("from_the_future", 1, {}), "does not know"},
                 {evals::block_step(1, -5), ""},
                 {formula, "`wall` has no value."},
                 {lost, "block-7"}};
    for (const auto &c : cases) {
        Cache cache;
        const auto results = evaluate({{{"body", "part-1", {c.step}}}}, {cache, types});
        const auto &step = results->bodies[0].steps[0];
        EXPECT_EQ(step.state, State::failed) << c.step.type;
        ASSERT_TRUE(step.failure);
        EXPECT_NE(step.failure->reason.find(c.says), std::string::npos) << step.failure->reason;
        EXPECT_NE(step.failure->reason, "");
        EXPECT_NE(advice(*step.failure), "");
        EXPECT_FALSE(results->bodies[0].solid);
    }
}

// What failed once fails again without being tried, but not for want of memory.
TEST(eval, failures_are_kept) {
    Registry types;
    int tries = 0;
    auto error = kernel::Error::bad_input;
    types["fails"] = {1, [&](const Inputs &) -> kernel::Result<Solid> { return ++tries, kernel::Failure{error, "No."}; }};
    Cache cache;
    const Plan plan{{{"body", "part-1", {evals::step("fails", 1, {})}}}};
    (void)evaluate(plan, {cache, types});
    EXPECT_EQ(evaluate(plan, {cache, types})->bodies[0].steps[0].failure->reason, "No.");
    EXPECT_EQ(tries, 1);
    cache.clear();
    error = kernel::Error::out_of_memory;
    (void)evaluate(plan, {cache, types});
    (void)evaluate(plan, {cache, types});
    EXPECT_EQ(tries, 3);
}

// R-HIST-003 TC-2. The kernel cannot be made to fail at one tolerance only, so the tries are made by the test.
TEST(eval, tries_a_wider_tolerance) {
    std::vector<double> tried;
    double used = -1;
    const auto from = [&](double enough, kernel::Error error) {
        tried.clear();
        return kernel::with_tolerances(
            [&](double tolerance) -> kernel::Result<int> {
                tried.push_back(tolerance);
                return tolerance >= enough ? kernel::Result<int>(7) : kernel::Failure{error, "Too fine."};
            },
            &used);
    };
    EXPECT_TRUE(from(1e-4, kernel::Error::kernel_failure));
    EXPECT_EQ(tried, (std::vector<double>{0, 1e-5, 1e-4}));
    EXPECT_EQ(used, 1e-4);
    EXPECT_TRUE(from(0, kernel::Error::kernel_failure));
    EXPECT_EQ(tried.size(), 1u);
    EXPECT_FALSE(from(1, kernel::Error::kernel_failure));
    EXPECT_EQ(tried.size(), 3u);
    EXPECT_FALSE(from(1, kernel::Error::empty_result)) << "an answer, not a fault";
    EXPECT_EQ(tried.size(), 1u);

    // Whoever reads the step is told, also when the result comes from the cache.
    const Registry types{{"loose", {1, [&](const Inputs &inputs) -> kernel::Result<Solid> {
                                        const auto made = evals::solid(kernel::box(10, 10, 10), inputs.step);
                                        (void)from(1e-4, kernel::Error::kernel_failure);
                                        auto solid = *made;
                                        solid.tolerance = used;
                                        return solid;
                                    }}}};
    Cache cache;
    const Plan plan{{{"body", "part-1", {evals::step("loose", 1, {})}}}};
    for (int i = 0; i < 2; ++i) {
        const auto results = evaluate(plan, {cache, types});
        EXPECT_EQ(results->bodies[0].steps[0].state, State::built);
        EXPECT_EQ(results->bodies[0].steps[0].tolerance, 1e-4);
    }
}

// What has no part in a shape starts no rebuild: units, names of parts, sketches that nothing uses.
TEST(eval_plan, holds_what_shapes_depend_on) {
    core::Document document;
    const auto run = [&](const std::string &type, const std::string &args) {
        const auto result = document.execute(commands::make(type, args));
        EXPECT_TRUE(std::holds_alternative<std::uint64_t>(result)) << type;
    };
    run("create_part", R"({"name":"Box"})");
    run("add_parameter", R"({"name":"wall","formula":"10 mm"})");
    run("add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})");
    run("edit_extrude", R"({"feature":"extrude-1","distance":"wall * 2"})");
    const auto plan = plan_of(*document.snapshot());
    ASSERT_EQ(plan.bodies.size(), 1u);
    ASSERT_EQ(plan.bodies[0].steps.size(), 1u);
    EXPECT_EQ(plan.bodies[0].steps[0].values.at("distance"), 20);

    run("add_sketch", R"({"part":"part-1","entities":[{"id":"point-1","kind":"point","position":[0,0]}],"constraints":[]})");
    run("add_parameter", R"({"name":"lid","formula":"3 mm"})");
    run("rename_parameter", R"({"parameter":"parameter-1","name":"height"})");
    EXPECT_EQ(plan_of(*document.snapshot()), plan);

    run("edit_parameter", R"({"parameter":"parameter-1","formula":"11 mm"})");
    EXPECT_EQ(plan_of(*document.snapshot()).bodies[0].steps[0].values.at("distance"), 22);
    EXPECT_TRUE(plan_of(*document.snapshot(), "extrude-7").bodies.empty());
}

// A type of step states the lengths of its feature and where its step goes (#224): plan_of() and params::size_of() read
// them from registry(), and nothing else names the type. A type that leaves out either fails here by its name.
TEST(eval_plan, every_type_states_its_sizes_and_where_its_step_goes) {
    for (const auto &[name, type] : registry()) {
        SCOPED_TRACE("type " + name);
        if (is_added({"step-1", name, name, {}, {}}))
            continue; // no feature has it: the step of a pattern or a mirror adds it to another body (copies_test)
        ASSERT_NE(type.place, nullptr) << "The type " << name << " does not say where plan_of() puts its step (StepType::place)";
        core::Feature feature{name + "-1", name, "A " + name, {}};
        for (const auto &size : type.sizes)
            feature.params[size] = json::Value{10.0};
        const auto made = std::make_shared<const core::Feature>(feature);
        core::Model model;
        model.parts.push_back(std::make_shared<const core::Part>(core::Part{"part-1", "Part 1", {made}}));

        const auto plan = plan_of(model);
        ASSERT_EQ(plan.bodies.size(), 1u) << "The type " << name << " places no step, or more than one";
        ASSERT_EQ(plan.bodies[0].steps.size(), 1u);
        const auto &step = plan.bodies[0].steps[0];
        EXPECT_EQ(step.type, name);
        // A type that takes more than its sizes from its feature, as the faces of a push-pull, may miss that here; never
        // one of its sizes.
        if (step.problem) {
            EXPECT_NE(type.read, nullptr) << step.problem->reason;
            for (const auto &size : type.sizes)
                EXPECT_FALSE(step.problem->reason.starts_with("The " + size + " ")) << step.problem->reason;
        }
        // Beside its sizes a type with a `read` may put settings that are no lengths into the values, as the angle of a
        // revolve (#30); never one without a `read`.
        for (const auto &[value, number] : step.values)
            if (std::ranges::find(type.sizes, value) == type.sizes.end())
                EXPECT_NE(type.read, nullptr) << value;
        for (const auto &size : type.sizes) {
            EXPECT_EQ(step.values.count(size), 1u) << size;
            EXPECT_EQ(core::params::size_of(*made, size), 10.0) << "The parameters cannot give the " << size << " of " << name;
        }
        // A setting that the function reads and the type does not state is missing from the step, and what is thrown
        // for it ("map::at") becomes a failure that says the step stopped. A type that needs a body before it gets none
        // here, and must say so as a failure of its own.
        const auto computed = run(type, {step, nullptr, {}});
        EXPECT_TRUE(computed || !computed.failure().reason.starts_with("The step stopped"))
            << "The type " << name << " reads a setting that it does not state in StepType::sizes: " << computed.failure().reason;
    }
}
