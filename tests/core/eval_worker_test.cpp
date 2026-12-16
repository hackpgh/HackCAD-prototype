// Rebuilding on a thread of its own (R-HIST-002), alone and through the C interface. Steps wait at a gate, not for time.
#include "core/context.h"
#include "core/eval/worker.h"
#include "core/json.h"
#include "core/schema.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "eval_fixtures.h"

#include "temporary.h"
#include "timing.h"

using namespace eval;
using namespace std::chrono_literals;

namespace {

constexpr auto LONG = 60s;
constexpr int LONG_MS = 60000;

struct Destroy {
    void operator()(hc_context *context) const { hc_destroy(context); }
};
using Context = std::unique_ptr<hc_context, Destroy>;

bool run(const Context &context, const std::string &command) { return hc_execute(context.get(), command.c_str(), nullptr) == HC_OK; }

/** The events since the last call, each as type, job and revision, and the step and its state. */
std::vector<std::string> poll(const Context &context) {
    const char *text = "";
    EXPECT_EQ(hc_poll_events(context.get(), &text), HC_OK);
    std::vector<std::string> all;
    const auto events = json::parse(text);
    for (const auto &event : *events->as<json::Array>()) {
        const auto type = *event.member("type")->as<std::string>();
        if (type == "document_changed")
            continue;
        const auto number = [&](const char *name) { return std::to_string(static_cast<int>(*event.member(name)->as<double>())); };
        all.push_back(type.substr(8) + " " + number("job") + " " + number("revision"));
        if (type == "rebuild_step")
            all.back() += " " + *event.member("feature")->as<std::string>() + " " + *event.member("state")->as<std::string>();
    }
    return all;
}

/** The height of a body as the window gets it; 0 when there is none. */
double height(const Context &context, const char *body = "extrude-1") {
    const hc_mesh *mesh = nullptr;
    if (hc_fetch_mesh(context.get(), body, SCREEN_CHORD, SCREEN_ANGLE, &mesh) != HC_OK)
        return 0;
    double highest = 0;
    for (std::size_t i = 2; i < mesh->point_count * 3; i += 3)
        highest = std::max(highest, static_cast<double>(mesh->positions[i]));
    hc_free_mesh(mesh);
    return highest;
}

/** A part with three blocks of sizes that no other test has, and so are not in the cache that all share. */
Context three_blocks(double width) {
    Context context(hc_create());
    EXPECT_TRUE(run(context, commands::part("Box")));
    for (int i = 1; i <= 3; ++i)
        EXPECT_TRUE(run(context, commands::extrude("part-1", width, 20 + i, 10)));
    EXPECT_EQ(hc_wait_rebuild(context.get(), LONG_MS), HC_OK);
    poll(context);
    return context;
}

double distance_of(const Step &step) { return step.values.at("distance"); }

} // namespace

// R-HIST-002 TC-1: each of 50 edits comes while the job of the one before is at its first step.
TEST(eval_worker, fifty_quick_edits_give_one_result) {
    evals::Gate gate;
    std::atomic<int> total{0};
    evals::Probed probe([&](const Step &step) -> std::optional<kernel::Failure> {
        ++total;
        gate.pass(step.type == "block" ? step.values.at("height") : step.values.at("height") - 5);
        return {};
    });
    Cache cache;
    Worker worker(cache, evals::types());
    const auto edit = [](int i) { return 10 + i * 0.1; };
    std::vector<double> took;
    for (int i = 1; i <= 50; ++i) {
        const auto began = std::chrono::steady_clock::now();
        worker.request({{evals::tower(20, edit(i))}}, static_cast<std::uint64_t>(i));
        took.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count());
        if (i > 1)
            gate.open(edit(i - 1)); // the kernel comes back from the outdated step
        ASSERT_TRUE(gate.came(edit(i))) << i;
    }
    EXPECT_TRUE(worker.busy());
    EXPECT_TRUE(worker.shown()->bodies.empty());
    gate.open();
    ASSERT_TRUE(worker.wait(LONG));

    int started = 0, cancelled = 0, ended = 0;
    for (const auto &event : worker.take()) {
        started += event.kind == Event::Kind::started;
        cancelled += event.kind == Event::Kind::cancelled;
        if (event.kind == Event::Kind::ended) {
            ++ended;
            EXPECT_EQ(event.revision, 50u);
            EXPECT_EQ(event.evaluated, 20u);
        }
    }
    EXPECT_EQ(started, 50);
    EXPECT_EQ(cancelled, 49);
    EXPECT_EQ(ended, 1);
    EXPECT_EQ(total, 49 + 20) << "an outdated job goes no further than the step it is at";
    EXPECT_EQ(worker.shown()->bodies[0].steps[0].values.at("height"), 15);
    std::sort(took.begin(), took.end());
    if (timing::SLOW_BUILD.empty()) {
        EXPECT_LT(took[took.size() / 2], 5) << "ms: a request waits for nothing";
    }
}

// R-HIST-002.C3: a result that nobody took before the next edit is not shown, but what it computed is used.
TEST(eval_worker, an_outdated_result_is_dropped) {
    Cache cache;
    Worker worker(cache, evals::types());
    worker.request({{evals::tower(5, 10)}}, 1);
    ASSERT_TRUE(worker.wait(LONG));
    worker.request({{evals::tower(5, 11)}}, 2);
    ASSERT_TRUE(worker.wait(LONG));
    worker.request({{evals::tower(5, 10)}}, 3);
    ASSERT_TRUE(worker.wait(LONG));
    int ended = 0;
    for (const auto &event : worker.take())
        if (event.kind == Event::Kind::ended) {
            ++ended;
            EXPECT_EQ(event.job, 3u);
            EXPECT_EQ(event.evaluated, 0u);
        }
    EXPECT_EQ(ended, 1);
    EXPECT_EQ(worker.shown()->revision, 3u);

    worker.request({{evals::tower(5, 10)}}, 4); // nothing about a shape is different
    EXPECT_FALSE(worker.busy());
    EXPECT_TRUE(worker.take().empty());
}

TEST(eval_worker, forgets_for_another_document) {
    evals::Gate gate;
    evals::Probed probe([&](const Step &step) -> std::optional<kernel::Failure> {
        gate.pass(step.values.at("height"));
        return {};
    });
    Cache cache;
    Worker worker(cache, evals::types());
    worker.request({{evals::tower(1, 10)}}, 1);
    ASSERT_TRUE(gate.came(10));
    worker.clear(); // at once, with the step still at the gate
    EXPECT_FALSE(worker.busy());
    EXPECT_TRUE(worker.take().empty());
    worker.request({{evals::tower(1, 10)}}, 1); // the same plan, but of another document
    EXPECT_TRUE(worker.busy());
    gate.open();
    ASSERT_TRUE(worker.wait(LONG));
    EXPECT_EQ(worker.take().back().job, 2u);
}

TEST(eval_worker, tells_whoever_listens) {
    std::atomic<int> told{0};
    Cache cache;
    Worker worker(cache, evals::types());
    worker.set_listener([&] { ++told; });
    worker.request({{evals::tower(2, 10)}}, 1);
    ASSERT_TRUE(worker.wait(LONG));
    worker.set_listener(nullptr); // from here on nobody is told, not even by the thread that is about to
    const int until_now = told;
    EXPECT_GE(until_now, 3) << "the start and two steps";
    worker.request({{evals::tower(2, 11)}}, 2);
    ASSERT_TRUE(worker.wait(LONG));
    EXPECT_EQ(told, until_now);
}

// R-HIST-002 TC-2
TEST(hc_rebuild, events_carry_the_job_and_the_revision) {
    const auto context = three_blocks(201);
    for (const double distance : {11, 12, 13}) // up to revision 7
        ASSERT_TRUE(run(context, commands::distance("extrude-2", distance)));
    ASSERT_EQ(hc_wait_rebuild(context.get(), LONG_MS), HC_OK);
    const auto before = poll(context);
    ASSERT_FALSE(before.empty());
    ASSERT_TRUE(before.back().ends_with(" 7")) << before.back();
    const auto words = before.back().substr(6);
    const auto job = std::to_string(std::stoi(words.substr(0, words.find(' '))) + 1);

    ASSERT_TRUE(run(context, commands::distance("extrude-1", 14)));
    ASSERT_EQ(hc_wait_rebuild(context.get(), LONG_MS), HC_OK);
    const auto mark = " " + job + " 8";
    EXPECT_EQ(poll(context), (std::vector<std::string>{"started" + mark, "step" + mark + " extrude-1 built", "step" + mark + " extrude-2 built",
                                                       "step" + mark + " extrude-3 built", "ended" + mark}));
}

// R-HIST-002 C5 and C6, A-API-1 K5: while a rebuild runs, everything else goes on with the model as it was.
TEST(hc_rebuild, nothing_waits_for_it) {
    Temporary folder;
    const auto context = three_blocks(202);
    evals::Gate gate;
    evals::Probed probe([&](const Step &step) -> std::optional<kernel::Failure> {
        gate.pass(distance_of(step));
        return {};
    });
    ASSERT_TRUE(run(context, commands::distance("extrude-1", 25)));
    ASSERT_TRUE(gate.came(25));
    EXPECT_EQ(height(context), 10);
    EXPECT_EQ(hc_wait_rebuild(context.get(), 0), HC_BUSY);
    EXPECT_STRNE(hc_last_error(), "");

    // Commands that need no bodies, saving and views.
    ASSERT_TRUE(run(context, commands::part("Lid")));
    const auto path = folder.path("during.hackcad");
    EXPECT_EQ(hc_save(context.get(), path.c_str()), HC_OK) << hc_last_error();
    const char *view = "";
    ASSERT_EQ(hc_query(context.get(), "rebuild", "{}", &view), HC_OK) << hc_last_error();
    EXPECT_NE(std::string(view).find(R"("running":true)"), std::string::npos) << view;

    // Those about a face say that it is too early, and change nothing.
    const auto project = commands::make("project_edges", R"({"feature":"sketch-1","edges":[{"feature":"extrude-1","path":"extrude-1/line-1/side+extrude-1/region(line-1,line-2,line-3,line-4)/end"}]})");
    const auto onto = commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}}})");
    for (const auto &command : {project, onto}) {
        EXPECT_EQ(hc_execute(context.get(), command.c_str(), nullptr), HC_BUSY) << command;
        EXPECT_NE(std::string(hc_last_error()).find("rebuilt"), std::string::npos);
    }

    // The file has the document as it is, not as the rebuild has it.
    const Context other(hc_create());
    ASSERT_EQ(hc_open(other.get(), path.c_str()), HC_OK);
    EXPECT_EQ(height(other), 0) << "nothing is built of it yet";
    EXPECT_EQ(hc_undo(context.get(), nullptr), HC_OK); // the part
    EXPECT_EQ(hc_undo(context.get(), nullptr), HC_OK); // the distance: back to what is on the screen

    gate.open();
    ASSERT_EQ(hc_wait_rebuild(other.get(), LONG_MS), HC_OK);
    EXPECT_EQ(height(other), 25);
    ASSERT_EQ(hc_wait_rebuild(context.get(), LONG_MS), HC_OK);
    EXPECT_EQ(height(context), 10);
    EXPECT_EQ(hc_execute(context.get(), onto.c_str(), nullptr), HC_OK) << hc_last_error();
}

// Shapes change when the caller takes them over, never between two of its calls.
TEST(hc_rebuild, shapes_change_only_when_the_caller_asks) {
    const auto context = three_blocks(203);
    ASSERT_TRUE(run(context, commands::distance("extrude-1", 26)));
    ASSERT_TRUE(context->worker.wait(LONG)); // it has ended, and nobody has asked
    EXPECT_EQ(height(context), 10);
    poll(context);
    EXPECT_EQ(height(context), 26);
}

// A path names a face of the body that the caller sees. When a newer one has been made that it has not taken over, the two
// must not be mixed, although no rebuild runs any more.
TEST(hc_rebuild, a_face_of_a_replaced_body_is_refused) {
    const auto context = three_blocks(206);
    const auto onto = [](const std::string &body) {
        return commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":{"face":{"feature":")" + body +
                                                R"(","path":")" + body + R"(/region(line-1,line-2,line-3,line-4)/end"}}})");
    };
    const auto face = [&](const std::string &body) {
        const char *view = "";
        const auto args = R"({"body":")" + body + R"(","face":1,"at":[0,0,0],"viewer":[0,0,1]})";
        return hc_query(context.get(), "sketch_face", args.c_str(), &view);
    };
    ASSERT_EQ(face("extrude-1"), HC_OK) << hc_last_error();
    ASSERT_TRUE(run(context, commands::distance("extrude-1", 29)));
    ASSERT_TRUE(context->worker.wait(LONG));
    EXPECT_EQ(hc_execute(context.get(), onto("extrude-1").c_str(), nullptr), HC_BUSY);
    EXPECT_EQ(face("extrude-1"), HC_BUSY);
    EXPECT_EQ(face("extrude-2"), HC_OK) << "that body is as it was: " << hc_last_error();
    EXPECT_EQ(hc_execute(context.get(), onto("extrude-2").c_str(), nullptr), HC_OK) << hc_last_error();

    ASSERT_EQ(hc_wait_rebuild(context.get(), LONG_MS), HC_OK);
    EXPECT_EQ(face("extrude-1"), HC_OK) << hc_last_error();
    EXPECT_EQ(hc_execute(context.get(), onto("extrude-1").c_str(), nullptr), HC_OK) << hc_last_error();
}

// R-HIST-003 C2, C6 and C7 as a window reads them.
TEST(hc_rebuild, a_failure_is_told_with_the_last_good_shape) {
    const auto context = three_blocks(204);
    {
        evals::Probed probe([](const Step &step) -> std::optional<kernel::Failure> {
            if (distance_of(step) == 27)
                return kernel::Failure{kernel::Error::kernel_failure, "The kernel gave up."};
            return {};
        });
        ASSERT_TRUE(run(context, commands::distance("extrude-2", 27)));
        ASSERT_EQ(hc_wait_rebuild(context.get(), LONG_MS), HC_OK);
    }
    EXPECT_EQ(height(context, "extrude-2"), 10);
    const char *text = "";
    ASSERT_EQ(hc_query(context.get(), "rebuild", "{}", &text), HC_OK);
    const auto view = json::parse(text);
    const auto &bodies = *view->member("bodies")->as<json::Array>();
    ASSERT_EQ(bodies.size(), 3u);
    EXPECT_FALSE(bodies[0].member("failed"));
    EXPECT_EQ(*bodies[1].member("failed")->as<std::string>(), "Extrude 2");
    EXPECT_FALSE(*bodies[1].member("upToDate")->as<bool>());
    EXPECT_TRUE(*bodies[1].member("shown")->as<bool>());
    const auto &step = (*bodies[1].member("steps")->as<json::Array>())[0];
    EXPECT_EQ(*step.member("state")->as<std::string>(), "failed");
    EXPECT_EQ(*step.member("reason")->as<std::string>(), "The kernel gave up.");
    EXPECT_NE(*step.member("advice")->as<std::string>(), "");
    EXPECT_FALSE(schema::check(*view, *schema::definition("view:rebuild")));

    ASSERT_EQ(hc_undo(context.get(), nullptr), HC_OK);
    ASSERT_EQ(hc_wait_rebuild(context.get(), LONG_MS), HC_OK);
    ASSERT_EQ(hc_query(context.get(), "rebuild", "{}", &text), HC_OK);
    EXPECT_EQ(std::string(text).find("failed"), std::string::npos) << text;
    EXPECT_EQ(hc_query(context.get(), "rebuild", R"({"x":1})", &text), HC_BAD_ARGUMENT);
}

// Closing in the middle of a step: the project at once, the context when the kernel comes back.
TEST(hc_rebuild, closing_during_it_is_clean) {
    auto context = three_blocks(205);
    evals::Gate gate;
    evals::Probed probe([&](const Step &step) -> std::optional<kernel::Failure> {
        gate.pass(distance_of(step));
        return {};
    });
    ASSERT_TRUE(run(context, commands::distance("extrude-1", 28)));
    ASSERT_TRUE(gate.came(28));
    ASSERT_EQ(hc_new(context.get()), HC_OK); // does not wait, or this test would never end
    EXPECT_EQ(height(context), 0);
    EXPECT_TRUE(poll(context).empty());
    ASSERT_EQ(hc_close(context.get()), HC_OK);
    std::thread closes([&] { context.reset(); });
    gate.open();
    closes.join();
    EXPECT_EQ(gate.visits(28), 1);
}
