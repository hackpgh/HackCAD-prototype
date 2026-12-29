// Drawing through the commands of a document: R-SKT-008 TC-5 and TC-6, R-SKT-011 TC-3 without the screen, and what the shell
// reads before and after a shape.
#include "core/commands.h"
#include "core/document.h"
#include "core/queries.h"
#include "core/schema.h"
#include "core/session.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "timing.h"

namespace {

// A document with one empty sketch, given its messages as the shell gives them.
struct Bench {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};

    Bench() {
        EXPECT_EQ(run(commands::part("Plate")), "");
        EXPECT_EQ(run(commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})")), "");
    }
    // The refusal; empty when the command was carried out.
    std::string run(const std::string &command) {
        return hc_execute(context.get(), command.c_str(), nullptr) == HC_OK ? "" : hc_last_error();
    }
    std::string draw(const std::string &shape, const std::string &points, const std::string &more = "") {
        return run(commands::make("draw_shape", arguments(shape, points, more)));
    }
    static std::string arguments(const std::string &shape, const std::string &points, const std::string &more = "") {
        return R"({"feature":"sketch-1","shape":")" + shape + R"(","points":)" + points + more + "}";
    }
    json::Value read(const std::string &view, const std::string &args) {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context.get(), view.c_str(), args.c_str(), &text), HC_OK) << hc_last_error();
        auto value = json::parse(text).value();
        const auto wrong = schema::check(value, *schema::definition("view:" + view));
        EXPECT_FALSE(wrong) << *wrong;
        return value;
    }
    json::Value sketch() { return read("sketch", R"({"sketch":"sketch-1"})"); }
    std::size_t count(const char *list) { return sketch().member(list)->as<json::Array>()->size(); }
};

} // namespace

// R-SKT-008 TC-5, R-SKT-008.C10
TEST(sketch_commands, construction_lines_divide_nothing) {
    Bench bench;
    ASSERT_EQ(bench.draw("rectangle", "[[0,0],[40,20]]"), "");
    EXPECT_EQ(bench.count("regions"), 1u);
    ASSERT_EQ(bench.draw("line", "[[15,0],[15,20]]", R"(,"reach":0.5)"), "");
    EXPECT_EQ(bench.count("regions"), 2u);
    const auto turn = [&](const char *into) {
        return bench.run(commands::make("set_construction", R"({"feature":"sketch-1","entities":["line-5"],"construction":)" +
                                                                std::string(into) + "}"));
    };
    ASSERT_EQ(turn("true"), "");
    EXPECT_EQ(bench.count("regions"), 1u);
    ASSERT_EQ(turn("false"), "");
    EXPECT_EQ(bench.count("regions"), 2u);
    EXPECT_NE(bench.run(commands::make("set_construction",
                                       R"({"feature":"sketch-1","entities":["line-9"],"construction":true})")),
              "");
}

// R-SKT-008 TC-6, R-SKT-008.C11
TEST(sketch_commands, a_shape_is_one_undo_step) {
    Bench bench;
    ASSERT_EQ(bench.draw("rectangle", "[[0,0],[40,20]]", R"(,"values":[42,null])"), "");
    EXPECT_EQ(bench.count("entities"), 4u);
    EXPECT_GT(bench.count("constraints"), 8u);
    ASSERT_EQ(hc_undo(bench.context.get(), nullptr), HC_OK) << hc_last_error();
    EXPECT_EQ(bench.count("entities"), 0u);
    EXPECT_EQ(bench.count("constraints"), 0u);
}

// R-SKT-010.C5: what is shown while drawing is what is added.
TEST(sketch_commands, the_preview_is_what_is_added) {
    Bench bench;
    const std::string points = "[[5,5],[45,5.5]]";
    const auto shown = bench.read("sketch_shape", Bench::arguments("line", points));
    EXPECT_EQ(bench.count("entities"), 0u) << "reading changes nothing";
    ASSERT_TRUE(shown.member("rules"));
    ASSERT_EQ(shown.member("rules")->as<json::Array>()->size(), 1u);
    EXPECT_EQ(*shown.member("rules")->as<json::Array>()->at(0).member("type")->as<std::string>(), "horizontal");
    EXPECT_EQ(*shown.member("end")->member("at")->as<std::string>(), "end");
    ASSERT_EQ(bench.draw("line", points), "");
    EXPECT_EQ(json::write(*bench.sketch().member("entities")), json::write(*shown.member("entities")));
    EXPECT_EQ(bench.count("constraints"), 1u);
}

// R-SKT-008.C9, R-SKT-009.C6: the reason is the one the preview gives.
TEST(sketch_commands, refuses_with_the_reason_of_the_preview) {
    Bench bench;
    const std::string why = "A polygon needs 3 to 64 sides";
    EXPECT_EQ(bench.draw("polygon", "[[0,0],[10,0]]", R"(,"sides":2)"), why);
    const auto shown = bench.read("sketch_shape", Bench::arguments("polygon", "[[0,0],[10,0]]", R"(,"sides":2)"));
    EXPECT_EQ(*shown.member("problem")->as<std::string>(), why);
    EXPECT_FALSE(shown.member("entities"));
    EXPECT_EQ(bench.count("entities"), 0u);
}

// R-SKT-011.C5: an outline that crosses itself is told about, with the place and the two lines.
TEST(sketch_commands, reads_where_an_outline_crosses_itself) {
    Bench bench;
    const char *corners[] = {"[0,0]", "[40,30]", "[40,0]", "[0,30]"};
    for (std::size_t i = 0; i < 4; ++i)
        ASSERT_EQ(bench.draw("line", std::string("[") + corners[i] + "," + corners[(i + 1) % 4] + "]", R"(,"reach":0.5)"), "");
    const auto now = bench.sketch();
    EXPECT_EQ(now.member("regions")->as<json::Array>()->size(), 0u);
    ASSERT_EQ(now.member("crossings")->as<json::Array>()->size(), 1u);
    EXPECT_EQ(*bench.read("sketch_state", R"({"sketch":"sketch-1"})").member("state")->as<std::string>(), "free");
}

// R-SKT-011.C4: a sketch of 200 lines is read, with its regions, fast enough to do at every step of a drag.
TEST(sketch_commands, reads_a_large_sketch_at_every_step) {
    Bench bench;
    for (int i = 0; i < 50; ++i) {
        const auto x = std::to_string(i % 10 * 50), y = std::to_string(i / 10 * 50);
        const auto far_x = std::to_string(i % 10 * 50 + 40), far_y = std::to_string(i / 10 * 50 + 30);
        ASSERT_EQ(bench.draw("rectangle", "[[" + x + "," + y + "],[" + far_x + "," + far_y + "]]"), "");
    }
    EXPECT_EQ(bench.count("regions"), 50u);
    const double median = timing::best_within(16, [&] {
        std::vector<double> times;
        for (int i = 0; i < 30; ++i) {
            const auto before = std::chrono::steady_clock::now();
            const char *text = nullptr;
            EXPECT_EQ(hc_query(bench.context.get(), "sketch", R"({"sketch":"sketch-1"})", &text), HC_OK);
            times.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - before).count());
        }
        std::sort(times.begin(), times.end());
        return times[times.size() / 2];
    });
    std::printf("reading a sketch of 200 lines: median %.3f ms\n", median);
    if (timing::SLOW_BUILD.empty() && !timing::SIMULATOR) {
        EXPECT_LE(median, 16);
    }
}

// A-DOC-1.K5: an ID that was given once never comes back for something else, whatever happens in between.
TEST(sketch_commands, a_deleted_id_never_comes_back) {
    Bench bench;
    ASSERT_EQ(bench.draw("spline", "[[0,0],[10,8],[20,0],[30,8]]"), "");
    const auto has = [&](const std::string &id) {
        const auto now = bench.sketch();
        for (const auto &entity : *now.member("entities")->as<json::Array>())
            if (*entity.member("id")->as<std::string>() == id)
                return true;
        return false;
    };
    ASSERT_TRUE(has("point-1") && has("spline-5"));
    ASSERT_EQ(bench.run(commands::make("edit_sketch", R"({"feature":"sketch-1","tool":"add_point","entities":["spline-5"],"points":[[15,5]]})")), "");
    ASSERT_TRUE(has("point-6"));
    ASSERT_EQ(bench.run(commands::make("edit_sketch", R"({"feature":"sketch-1","tool":"remove_point","entities":["point-6"]})")), "");
    ASSERT_FALSE(has("point-6"));
    // Undo and redo go over the deletion, and then something new is drawn.
    ASSERT_EQ(hc_undo(bench.context.get(), nullptr), HC_OK);
    EXPECT_TRUE(has("point-6"));
    ASSERT_EQ(hc_redo(bench.context.get(), nullptr), HC_OK);
    ASSERT_EQ(bench.draw("line", "[[0,40],[10,40]]"), "");
    EXPECT_TRUE(has("line-7"));
    EXPECT_FALSE(has("line-6"));
}

// R-SKT-012.C5: what is shown before a fillet is what it makes.
TEST(sketch_commands, the_preview_of_a_fillet_is_the_fillet) {
    Bench bench;
    ASSERT_EQ(bench.draw("rectangle", "[[0,0],[40,20]]"), "");
    const auto ask = [](const char *size) {
        return R"({"feature":"sketch-1","tool":"fillet","points":[[40,20]],"reach":0.5,"size":)" + std::string(size) + "}";
    };
    const auto tight = bench.read("sketch_edit", ask("25"));
    EXPECT_EQ(*tight.member("problem")->as<std::string>(), "Largest that fits: 20");
    EXPECT_NEAR(*tight.member("largest")->as<double>(), 20, 1e-9);
    const auto before = json::write(bench.sketch());
    EXPECT_EQ(bench.run(commands::make("edit_sketch", ask("25"))), "Largest that fits: 20");
    EXPECT_EQ(json::write(bench.sketch()), before);
    const auto shown = bench.read("sketch_edit", ask("5"));
    ASSERT_EQ(bench.run(commands::make("edit_sketch", ask("5"))), "");
    const auto now = json::write(*bench.sketch().member("entities"));
    for (const auto &entity : *shown.member("entities")->as<json::Array>())
        EXPECT_NE(now.find(json::write(entity)), std::string::npos) << json::write(entity);
    ASSERT_EQ(hc_undo(bench.context.get(), nullptr), HC_OK);
    EXPECT_EQ(json::write(bench.sketch()), before);
}
