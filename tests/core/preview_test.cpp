// Previews of a step beside the rebuild, through the C interface (R-FEAT-008).
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/eval/cache.h"
#include "core/eval/steps.h"
#include "core/json.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <system_error>
#include <thread>

#include <gtest/gtest.h>

#include "commands.h"
#include "eval_fixtures.h"
#include "preview_work.h"

using preview_work::join;
using preview_work::preview_of;
using preview_work::ready;
using preview_work::tower_of;

// R-FEAT-008 TC-1
TEST(preview, computes_only_the_new_step_and_keeps_nothing) {
    hc_context *context = tower_of(20);
    const auto &document = context->session->document();
    const auto revision = document.revision();
    const auto undo = document.next_step(true);
    ASSERT_TRUE(undo);
    const auto kept = eval::shared_cache().count();

    std::mutex lock;
    std::multiset<std::string> computed;
    const evals::Probed probe([&](const eval::Step &step) -> std::optional<kernel::Failure> {
        const std::scoped_lock guard(lock);
        computed.insert(step.id);
        return {};
    });
    for (int i = 1; i <= 30; ++i) {
        const auto ghost = preview_of(context, join(1.0 + i * 0.5));
        ASSERT_TRUE(ghost) << i;
        EXPECT_EQ(*ghost->member("state")->as<std::string>(), "built") << i;
        EXPECT_EQ(*ghost->member("evaluated")->as<double>(), 1.0) << i;
    }
    {
        const std::scoped_lock guard(lock);
        EXPECT_EQ(computed.size(), 30u);
        EXPECT_EQ(computed.count("extrude-21"), 30u) << "only the step that is being set is computed";
    }
    EXPECT_EQ(document.revision(), revision);
    const auto still = document.next_step(true);
    ASSERT_TRUE(still);
    EXPECT_EQ(still->name, undo->name);
    EXPECT_EQ(still->made, undo->made);
    EXPECT_EQ(eval::shared_cache().count(), kept) << "no preview is kept";
    hc_destroy(context);
}

// R-FEAT-008 TC-3: the step is padded to take 80 ms; the preview is asked for every 10 ms while the value is dragged.
TEST(preview, gives_the_newest_and_drops_the_rest) {
    hc_context *context = tower_of(3);
    const evals::Probed probe([&](const eval::Step &step) -> std::optional<kernel::Failure> {
        if (step.id == "extrude-4")
            std::this_thread::sleep_for(std::chrono::milliseconds(80));
        return {};
    });
    std::uint64_t last = 0, newest = 0;
    std::size_t delivered = 0;
    const auto count = [&] {
        for (const auto number : ready(context)) {
            ++delivered;
            newest = number;
        }
    };
    for (int i = 1; i <= 20; ++i) {
        ASSERT_EQ(hc_request_preview(context, join(2.0 + i * 0.1).c_str(), &last), HC_OK) << hc_last_error();
        count();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    for (int wait = 0; newest != last && wait < 1000; ++wait) {
        count();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_EQ(newest, last) << "the last request is delivered";
    EXPECT_LE(delivered, 3u);
    const char *result = nullptr;
    const hc_mesh *ghost = nullptr;
    ASSERT_EQ(hc_take_preview(context, &result, &ghost), HC_OK) << hc_last_error();
    ASSERT_NE(ghost, nullptr);
    const auto coarse = ghost->triangle_count;
    hc_free_mesh(ghost);

    // Committed, the step is built again by the rebuild, with the triangles of the screen.
    ASSERT_EQ(hc_execute(context, join(4.0).c_str(), nullptr), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_wait_rebuild(context, 60000), HC_OK) << hc_last_error();
    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(hc_fetch_mesh(context, "extrude-1", 0.05, 12, &mesh), HC_OK) << hc_last_error();
    EXPECT_GE(mesh->triangle_count, coarse);
    hc_free_mesh(mesh);
    hc_destroy(context);
}

// R-FEAT-008 C1, C5; R-FEAT-009 C2
TEST(preview, shows_what_a_cut_takes_away_and_why_a_step_fails) {
    hc_context *context = tower_of(1);
    preview_work::Size size{};
    const auto cut = preview_of(context, join(3, "cut", true), &size);
    ASSERT_TRUE(cut);
    const auto about = [](double a, double b) { return std::abs(a - b) < 0.01; };
    std::sort(size.begin(), size.end());
    EXPECT_TRUE(about(size[0], 3) && about(size[1], 5) && about(size[2], 10)) << size[0] << " " << size[1] << " " << size[2]
                                                                            << ": the piece that is taken away";
    EXPECT_EQ(*cut->member("state")->as<std::string>(), "built") << json::write(*cut);
    EXPECT_TRUE(*cut->member("removes")->as<bool>());
    const auto added = preview_of(context, join(3));
    ASSERT_TRUE(added);
    EXPECT_FALSE(*added->member("removes")->as<bool>());
    const auto nothing = preview_of(context, join(3, "cut")); // away from the block
    ASSERT_TRUE(nothing);
    EXPECT_EQ(*nothing->member("state")->as<std::string>(), "failed");
    EXPECT_FALSE(nothing->member("reason")->as<std::string>()->empty());
    hc_destroy(context);
}

// R-FEAT-009 C2: a cut through the whole top of the block shows the slab it takes off, not only the new top.
TEST(preview, a_cut_across_the_whole_top_shows_the_slab) {
    hc_context *context = tower_of(1);
    const std::string top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    ASSERT_EQ(hc_execute(context,
                         commands::make("add_sketch", R"({"part":"part-1","attachment":{"face":)" + top +
                                                          R"(},"entities":[{"id":"line-1","kind":"line","start":[-90,-90],"end":[90,-90]},)"
                                                          R"({"id":"line-2","kind":"line","start":[90,-90],"end":[90,90]},)"
                                                          R"({"id":"line-3","kind":"line","start":[90,90],"end":[-90,90]},)"
                                                          R"({"id":"line-4","kind":"line","start":[-90,90],"end":[-90,-90]}],"constraints":[]})")
                             .c_str(),
                         nullptr),
              HC_OK)
        << hc_last_error();
    ASSERT_EQ(hc_wait_rebuild(context, 60000), HC_OK) << hc_last_error();
    preview_work::Size size{};
    const auto cut = preview_of(context,
                                commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":["line-1+line-2+line-3+line-4"],)"
                                                              R"("distance":4,"operation":"cut","body":"extrude-1","reverse":true})"),
                                &size);
    ASSERT_TRUE(cut);
    EXPECT_EQ(*cut->member("state")->as<std::string>(), "built") << json::write(*cut);
    EXPECT_TRUE(*cut->member("removes")->as<bool>());
    std::sort(size.begin(), size.end());
    EXPECT_NEAR(size[0], 4, 0.01) << "as thick as the slab";
    EXPECT_NEAR(size[1], 20, 0.01);
    EXPECT_NEAR(size[2], 40, 0.01);
    hc_destroy(context);
}

TEST(preview, refuses_what_is_no_step_and_forgets_what_is_cancelled) {
    hc_context *context = tower_of(1);
    EXPECT_EQ(hc_request_preview(context, commands::part("Other").c_str(), nullptr), HC_NOTHING_TO_DO);
    EXPECT_EQ(hc_request_preview(context, "{", nullptr), HC_BAD_COMMAND);
    ASSERT_EQ(hc_request_preview(context, join(3).c_str(), nullptr), HC_OK);
    EXPECT_EQ(hc_cancel_preview(context), HC_OK);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    EXPECT_TRUE(ready(context).empty());
    const char *result = nullptr;
    const hc_mesh *mesh = nullptr;
    EXPECT_EQ(hc_take_preview(context, &result, &mesh), HC_NOT_FOUND);
    EXPECT_EQ(hc_take_preview(nullptr, &result, &mesh), HC_BAD_ARGUMENT);
    hc_destroy(context);
}

namespace {
/** A previewer whose thread cannot start. */
class NoThreadPreviewer : public eval::Previewer {
  protected:
    void start_thread() override { throw std::system_error(std::make_error_code(std::errc::resource_unavailable_try_again)); }
};
} // namespace

TEST(preview, a_thread_that_cannot_start_is_announced_with_its_failure) {
    NoThreadPreviewer previewer;
    int told = 0;
    previewer.set_listener([&] { ++told; });
    eval::PreviewPlan plan;
    plan.body = "body-1";
    plan.step = "extrude-1";
    const auto number = previewer.request(std::move(plan));
    EXPECT_EQ(told, 1);
    const auto ghost = previewer.take();
    ASSERT_TRUE(ghost);
    EXPECT_EQ(ghost->number, number);
    ASSERT_TRUE(ghost->failure);
    EXPECT_FALSE(previewer.take());
}

// SCR-MODEL-07 S2: a wall that does not fit names the face of the thinnest place, so that the tool can mark it.
TEST(preview, a_wall_too_thick_names_the_thinnest_place) {
    hc_context *context = tower_of(1);
    const auto ghost = preview_of(context, commands::make("add_shell", R"({"part":"part-1","body":"extrude-1","wall":6})"));
    ASSERT_TRUE(ghost);
    EXPECT_EQ(*ghost->member("state")->as<std::string>(), "failed") << json::write(*ghost);
    ASSERT_NE(ghost->member("element"), nullptr) << json::write(*ghost);
    EXPECT_GE(*ghost->member("element")->as<double>(), 1.0);
    const auto fits = preview_of(context, commands::make("add_shell", R"({"part":"part-1","body":"extrude-1","wall":2})"));
    ASSERT_TRUE(fits);
    EXPECT_EQ(fits->member("element"), nullptr);
    hc_destroy(context);
}
