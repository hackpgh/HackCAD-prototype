// Patterns in a sketch: R-SKT-014 TC-2 to TC-5 (C2 to C8).
#include "core/schema.h"
#include "core/sketch/pattern.h"
#include "core/sketch/regions.h"
#include "hackcad/hc_api.h"
#include "sketch_tools.h"

#include "commands.h"
#include "temporary.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace {

using namespace fixtures;

constexpr double nearby = 1e-6;

// A document with one sketch, given its messages as the shell gives them.
struct Bench {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};

    explicit Bench(const std::string &entities = "", const std::string &constraints = "") {
        EXPECT_EQ(run("create_part", R"({"name":"Plate"})"), "");
        EXPECT_EQ(run("add_sketch", R"({"part":"part-1","entities":[)" + entities + R"(],"constraints":[)" + constraints + "]}"), "");
    }
    // The refusal; empty when the command was carried out.
    std::string run(const char *name, const std::string &args) {
        return hc_execute(context.get(), commands::make(name, args).c_str(), nullptr) == HC_OK ? "" : hc_last_error();
    }
    // The same for the sketch; `args` without braces.
    std::string change(const char *name, const std::string &args) { return run(name, R"({"feature":"sketch-1",)" + args + "}"); }
    bool undo() { return hc_undo(context.get(), nullptr) == HC_OK; }
    bool redo() { return hc_redo(context.get(), nullptr) == HC_OK; }

    json::Value sketch() {
        const char *text = nullptr;
        if (hc_query(context.get(), "sketch", R"({"sketch":"sketch-1"})", &text) != HC_OK) {
            ADD_FAILURE() << hc_last_error();
            return json::Value{json::Object{}};
        }
        auto value = json::parse(text).value();
        const auto wrong = schema::check(value, *schema::definition("view:sketch"));
        EXPECT_FALSE(wrong) << *wrong;
        return value;
    }
    json::Value state() {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context.get(), "sketch_rules", R"({"sketch":"sketch-1"})", &text), HC_OK) << hc_last_error();
        return json::parse(text).value();
    }
    // The first pattern as the view has it.
    json::Value pattern() {
        const auto view = sketch();
        const auto *all = view.member("patterns");
        if (!all) {
            ADD_FAILURE() << "no pattern";
            return json::Value{json::Object{}};
        }
        return all->as<json::Array>()->front();
    }
    std::string label() { return *pattern().member("label")->as<std::string>(); }
    // The circles as {x, y, diameter}, in order.
    std::vector<std::array<double, 3>> circles() {
        std::vector<std::array<double, 3>> all;
        const auto view = sketch();
        for (const auto &entity : *view.member("entities")->as<json::Array>())
            if (*entity.member("kind")->as<std::string>() == "circle") {
                const auto &center = *entity.member("center")->as<json::Array>();
                const auto round = [](double value) { return std::round(value * 1e6) / 1e6 + 0.0; };
                all.push_back({round(*center[0].as<double>()), round(*center[1].as<double>()), round(2 * *entity.member("radius")->as<double>())});
            }
        std::sort(all.begin(), all.end());
        return all;
    }
    // The circle there; empty when there is none.
    std::string circle_at(double x, double y) {
        const auto view = sketch();
        for (const auto &entity : *view.member("entities")->as<json::Array>())
            if (*entity.member("kind")->as<std::string>() == "circle") {
                const auto &center = *entity.member("center")->as<json::Array>();
                if (std::hypot(*center[0].as<double>() - x, *center[1].as<double>() - y) < 1e-5)
                    return *entity.member("id")->as<std::string>();
            }
        return {};
    }
};

using Circles = std::vector<std::array<double, 3>>;

std::string round_at(const std::string &id, double x, double y, double radius) {
    return R"({"id":")" + id + R"(","kind":"circle","center":[)" + std::to_string(x) + "," + std::to_string(y) + R"(],"radius":)" + std::to_string(radius) + "}";
}
const std::string DIAMETER = R"({"id":"rule-1","type":"diameter","refs":[{"entity":"circle-1"}],"value":3.4})";
const std::string GRID = R"("entities":["circle-1"],"count":2,"spacing":31,"count2":2,"spacing2":31)";

/** Adds a pattern to a sketch that has none. */
Sketch patterned(const Sketch &s, std::vector<std::string> ids, sketch::Steps first, sketch::Steps second = {{}, 90, 1, 10}) {
    sketch::Pattern pattern;
    pattern.originals = std::move(ids);
    pattern.first = std::move(first);
    pattern.second = std::move(second);
    auto made = sketch::add_pattern(s, pattern);
    if (const auto *why = std::get_if<std::string>(&made)) {
        ADD_FAILURE() << *why;
        return s;
    }
    return std::get<Sketch>(std::move(made));
}

double seconds(const std::function<void()> &work) {
    const auto from = std::chrono::steady_clock::now();
    work();
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count();
}

} // namespace

// R-SKT-014 TC-2, R-SKT-014.C2, R-SKT-014.C5
TEST(sketch_pattern, a_grid_follows_its_original) {
    Bench bench(round_at("circle-1", 0, 0, 1.7), DIAMETER);
    ASSERT_EQ(bench.change("add_sketch_pattern", GRID), "");
    EXPECT_EQ(bench.circles(), (Circles{{0, 0, 3.4}, {0, 31, 3.4}, {31, 0, 3.4}, {31, 31, 3.4}}));
    EXPECT_EQ(bench.sketch().member("regions")->as<json::Array>()->size(), 4u);
    EXPECT_EQ(bench.label(), "× 4");
    ASSERT_EQ(bench.change("change_rule", R"("rule":"rule-1","value":4.5)"), "");
    EXPECT_EQ(bench.circles(), (Circles{{0, 0, 4.5}, {0, 31, 4.5}, {31, 0, 4.5}, {31, 31, 4.5}}));
    ASSERT_TRUE(bench.undo());
    EXPECT_EQ(bench.circles()[3][2], 3.4);
    ASSERT_TRUE(bench.undo());
    EXPECT_EQ(bench.circles().size(), 1u);
    ASSERT_TRUE(bench.redo());
    EXPECT_EQ(bench.circles().size(), 4u);
}

// R-SKT-014 TC-3, R-SKT-014.C3, R-SKT-014.C4
TEST(sketch_pattern, around_a_centre) {
    Bench bench(round_at("circle-1", 20, 0, 2));
    const auto angles = [&] {
        std::vector<double> all;
        for (const auto &[x, y, d] : bench.circles()) {
            EXPECT_NEAR(std::hypot(x, y), 20, 1e-5);
            const double angle = std::atan2(y, x) * 180 / std::numbers::pi;
            all.push_back(std::round((angle < -1e-3 ? angle + 360 : angle) * 1e3) / 1e3 + 0.0);
        }
        std::sort(all.begin(), all.end());
        return all;
    };
    const std::string around = R"("entities":["circle-1"],"circular":true,"about":[0,0],"count":)";
    EXPECT_EQ(bench.change("add_sketch_pattern", around + "0"), "The count must be a whole number from 1 to 1000");
    EXPECT_NE(bench.change("add_sketch_pattern", around + "1001"), "");
    EXPECT_NE(bench.change("add_sketch_pattern", around + "2.5"), "");
    EXPECT_EQ(bench.circles().size(), 1u);
    ASSERT_EQ(bench.change("add_sketch_pattern", around + "6"), "");
    EXPECT_EQ(angles(), (std::vector<double>{0, 60, 120, 180, 240, 300}));
    ASSERT_EQ(bench.change("change_sketch_pattern", R"("pattern":"pattern-1","total":180)"), "");
    EXPECT_EQ(angles(), (std::vector<double>{0, 36, 72, 108, 144, 180}));
    EXPECT_NE(bench.change("change_sketch_pattern", R"("pattern":"pattern-1","count":0)"), "");
    EXPECT_EQ(angles().size(), 6u);
}

// R-SKT-014 TC-5, R-SKT-014.C8, R-SKT-014.C6
TEST(sketch_pattern, a_copy_is_broken_out) {
    Bench bench(round_at("circle-1", 0, 0, 1.7), DIAMETER);
    ASSERT_EQ(bench.change("add_rule", R"("type":"lock","items":[{"entity":"circle-1","at":"center"}])"), "");
    ASSERT_EQ(bench.change("add_sketch_pattern", GRID), "");
    const auto corner = bench.circle_at(31, 31);
    const auto free_ones = [&] {
        std::vector<std::string> all;
        const auto rules = bench.state();
        for (const auto &one : *rules.member("entities")->as<json::Array>())
            if (*one.member("state")->as<std::string>() == "free")
                all.push_back(*one.member("id")->as<std::string>());
        return all;
    };
    EXPECT_EQ(free_ones(), std::vector<std::string>{}) << "copies of what is defined are not free";
    ASSERT_EQ(bench.change("break_pattern_link", R"("entity":")" + corner + "\""), "");
    ASSERT_EQ(bench.change("change_rule", R"("rule":"rule-1","value":6)"), "");
    EXPECT_EQ(bench.circles(), (Circles{{0, 0, 6}, {0, 31, 6}, {31, 0, 6}, {31, 31, 3.4}}));
    EXPECT_EQ(free_ones(), std::vector<std::string>{corner});
    EXPECT_EQ(bench.label(), "× 3");
    // Another size of the grid does not bring a second circle to that place, and the freed one stays.
    ASSERT_EQ(bench.change("change_sketch_pattern", R"("pattern":"pattern-1","count":3)"), "");
    EXPECT_EQ(bench.circles().size(), 6u);
    ASSERT_EQ(bench.change("break_pattern_link", R"("pattern":"pattern-1")"), "");
    EXPECT_FALSE(bench.sketch().member("patterns"));
    EXPECT_EQ(bench.circles().size(), 6u);
    EXPECT_EQ(free_ones().size(), 5u);
}

// R-SKT-014.C7: what a member types is a parameter; a value that cannot be a count keeps the last one and is named.
TEST(sketch_pattern, count_and_spacing_are_parameters_and_are_saved) {
    const Temporary files;
    const auto path = files.path("vents.hackcad");
    const auto field = [](Bench &bench, const char *name, const char *what) {
        const auto pattern = bench.pattern();
        const auto *found = pattern.member("fields")->member(name)->member(what);
        return found ? *found->as<std::string>() : std::string();
    };
    const auto set = [](Bench &bench, const char *parameter, const std::string &value) {
        return bench.run("edit_parameter", std::string(R"({"parameter":")") + parameter + R"(","formula":")" + value + "\"}");
    };
    Circles before;
    {
        Bench bench(round_at("circle-1", 0, 0, 1.7), DIAMETER);
        ASSERT_EQ(bench.change("add_sketch_pattern", R"("entities":["circle-1"],"count":"vents","spacing":"pitch * 2",)"
                                                     R"("create":[{"name":"vents","formula":"5"},{"name":"pitch","formula":"10 mm"}])"), "");
        EXPECT_EQ(bench.label(), "× 5");
        EXPECT_EQ(bench.circles().back()[0], 80);
        EXPECT_EQ(field(bench, "count", "written"), "vents");
        ASSERT_EQ(set(bench, "parameter-1", "7"), "");
        ASSERT_EQ(set(bench, "parameter-2", "15 mm"), "");
        EXPECT_EQ(bench.label(), "× 7");
        EXPECT_EQ(bench.circles().back()[0], 180);
        ASSERT_EQ(set(bench, "parameter-1", "0"), "");
        EXPECT_EQ(bench.label(), "× 7") << "the last count that could be";
        EXPECT_EQ(field(bench, "count", "problem"), "The count must be a whole number from 1 to 1000");
        ASSERT_EQ(set(bench, "parameter-1", "3"), "");
        EXPECT_EQ(field(bench, "count", "problem"), "");
        before = bench.circles();
        EXPECT_EQ(before.size(), 3u);
        ASSERT_EQ(hc_save(bench.context.get(), path.c_str()), HC_OK) << hc_last_error();
    }
    Bench opened;
    ASSERT_EQ(hc_open(opened.context.get(), path.c_str()), HC_OK) << hc_last_error();
    EXPECT_EQ(opened.circles(), before);
    EXPECT_EQ(field(opened, "count", "written"), "vents");
    ASSERT_EQ(set(opened, "parameter-1", "4"), "");
    EXPECT_EQ(opened.circles().size(), 4u);
    ASSERT_EQ(opened.change("change_rule", R"("rule":"rule-1","value":5)"), "");
    EXPECT_EQ(opened.circles().back(), (std::array<double, 3>{90, 0, 5}));
    // A plain number takes the place of the formula.
    ASSERT_EQ(opened.change("change_sketch_pattern", R"("pattern":"pattern-1","count":2)"), "");
    ASSERT_EQ(set(opened, "parameter-1", "9"), "");
    EXPECT_EQ(opened.circles().size(), 2u);
}

// A tolerance on the spacing stays through every change of the sketch, and goes with its pattern (R-MACH-002 C1).
TEST(sketch_pattern, the_spacing_can_have_a_tolerance) {
    Bench bench(round_at("circle-1", 0, 0, 1.7), DIAMETER);
    const auto allowed = [&] {
        const char *text = nullptr;
        if (hc_query(bench.context.get(), "tolerance", R"({"feature":"sketch-1","field":"pattern-1.spacing"})", &text) != HC_OK)
            return std::string(hc_last_error());
        const auto view = json::parse(text).value();
        return view.member("now") ? json::write(*view.member("now")) : std::string("none");
    };
    ASSERT_EQ(bench.change("add_sketch_pattern", R"("entities":["circle-1"],"count":3,"spacing":20)"), "");
    const auto before = allowed();
    ASSERT_EQ(bench.change("set_tolerance", R"("field":"pattern-1.spacing","type":"plusMinus","upper":"0.05")"), "");
    const auto set = allowed();
    EXPECT_NE(set, before);
    ASSERT_EQ(bench.change("change_rule", R"("rule":"rule-1","value":5)"), "");
    EXPECT_EQ(allowed(), set);
    ASSERT_EQ(bench.change("change_sketch_pattern", R"("pattern":"pattern-1","count":4)"), "");
    EXPECT_EQ(allowed(), set);
    EXPECT_NE(bench.change("set_tolerance", R"("field":"pattern-1.count","type":"plusMinus","upper":"0.05")"), "");
}

// A copy keeps its name while there is one in its place, so that rules and features on it stay; those on a copy that is no more go.
TEST(sketch_pattern, another_count_keeps_the_copies_that_remain) {
    Bench bench(round_at("circle-1", 0, 0, 1.7) + "," + round_at("circle-2", 40, 30, 3), DIAMETER);
    ASSERT_EQ(bench.change("add_sketch_pattern", R"("entities":["circle-1"],"count":4,"spacing":20)"), "");
    const auto second = bench.circle_at(20, 0), last = bench.circle_at(60, 0);
    ASSERT_EQ(bench.change("add_rule", R"("type":"equal","items":[{"entity":")" + last + R"("},{"entity":"circle-2"}])"), "");
    ASSERT_EQ(bench.change("add_rule", R"("type":"vertical_distance","items":[{"entity":")" + second + R"(","at":"center"},{"entity":"circle-2","at":"center"}],"value":25)"), "");
    ASSERT_EQ(bench.change("change_sketch_pattern", R"("pattern":"pattern-1","count":6)"), "");
    EXPECT_EQ(bench.circle_at(20, 0), second);
    EXPECT_EQ(bench.circle_at(60, 0), last);
    ASSERT_EQ(bench.change("change_sketch_pattern", R"("pattern":"pattern-1","count":2)"), "");
    EXPECT_EQ(bench.circle_at(20, 0), second);
    const auto view = bench.sketch();
    std::vector<std::string> types;
    for (const auto &rule : *view.member("constraints")->as<json::Array>())
        types.push_back(*rule.member("type")->as<std::string>());
    EXPECT_EQ(types, (std::vector<std::string>{"diameter", "vertical_distance"}));
}

// What a rule ties to a copy follows it, and never pulls it.
TEST(sketch_pattern, a_copy_pushes_what_hangs_on_it) {
    Bench bench(round_at("circle-1", 0, 0, 1.7) + "," + round_at("circle-2", 21, 1, 5), DIAMETER);
    ASSERT_EQ(bench.change("add_sketch_pattern", R"("entities":["circle-1"],"count":2,"spacing":20)"), "");
    const auto copy = bench.circle_at(20, 0);
    ASSERT_EQ(bench.change("add_rule", R"("type":"concentric","items":[{"entity":")" + copy + R"("},{"entity":"circle-2"}])"), "");
    EXPECT_EQ(bench.circle_at(0, 0), "circle-1");
    EXPECT_EQ(bench.circles(), (Circles{{0, 0, 3.4}, {20, 0, 3.4}, {20, 0, 10}}));
    ASSERT_EQ(bench.change("change_sketch_pattern", R"("pattern":"pattern-1","spacing":35)"), "");
    EXPECT_EQ(bench.circles(), (Circles{{0, 0, 3.4}, {35, 0, 3.4}, {35, 0, 10}}));
    EXPECT_NE(bench.change("add_rule", R"("type":"horizontal_distance","items":[{"entity":"circle-1","at":"center"},{"entity":")" + copy + R"(","at":"center"}],"value":50)"), "");
}

// Deleting an original takes its copies; without any original there is no pattern. A copy that is deleted stays away.
TEST(sketch_pattern, originals_and_copies_are_taken_away) {
    Bench bench(round_at("circle-1", 0, 0, 2) + "," + round_at("circle-2", 0, 10, 3));
    ASSERT_EQ(bench.change("add_sketch_pattern", R"("entities":["circle-1","circle-2"],"count":3,"spacing":20)"), "");
    EXPECT_EQ(bench.circles().size(), 6u);
    const auto trim = [&](const std::string &id, const std::string &at) {
        return bench.change("edit_sketch", R"("tool":"trim","entities":[")" + id + R"("],"points":[)" + at + R"(],"reach":1)");
    };
    ASSERT_EQ(trim(bench.circle_at(20, 0), "[22,0]"), "");
    EXPECT_EQ(bench.circles().size(), 4u) << "both copies in that place are out";
    ASSERT_EQ(bench.change("change_sketch_pattern", R"("pattern":"pattern-1","spacing":25)"), "");
    EXPECT_EQ(bench.circles().size(), 4u);
    ASSERT_EQ(trim("circle-2", "[3,10]"), "");
    EXPECT_EQ(bench.circles(), (Circles{{0, 0, 4}, {50, 0, 4}}));
    ASSERT_EQ(trim("circle-1", "[2,0]"), "");
    EXPECT_TRUE(bench.circles().empty());
    EXPECT_FALSE(bench.sketch().member("patterns"));
    ASSERT_TRUE(bench.undo());
    ASSERT_TRUE(bench.undo());
    EXPECT_EQ(bench.circles().size(), 4u);
    ASSERT_EQ(bench.change("delete_sketch_pattern", R"("pattern":"pattern-1")"), "");
    EXPECT_EQ(bench.circles().size(), 2u);
}

// A line gives the direction, and its turn turns the copies.
TEST(sketch_pattern, along_a_line_and_around_a_point_of_the_sketch) {
    Sketch s;
    s.entities = {circle("circle-1", 0, 0, 2), line("line-2", 0, -20, 30, 20)};
    hold(s, start("line-2"));
    auto made = patterned(s, {"circle-1"}, {"line-2", 0, 3, 10});
    const auto copies = [](const Sketch &all) {
        std::vector<const Entity *> list;
        for (const auto &one : all.entities)
            if (one.copied)
                list.push_back(&one);
        return list;
    };
    ASSERT_EQ(copies(made).size(), 2u);
    EXPECT_NEAR(copies(made)[1]->numbers[0], 12, nearby);
    EXPECT_NEAR(copies(made)[1]->numbers[1], 16, nearby);
    auto level = made;
    rule(level, "horizontal", {whole("line-2")});
    const auto now = sketch::solve(level);
    ASSERT_EQ(now.status, sketch::Status::solved);
    EXPECT_NEAR(copies(now.sketch)[1]->numbers[0], 20, nearby);
    EXPECT_NEAR(copies(now.sketch)[1]->numbers[1], 0, nearby);
}

// Every kind of shape can be repeated, and the freedom of a sketch stays that of its originals.
TEST(sketch_pattern, every_kind_of_shape) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 10, 0), circle("circle-2", 0, 20, 4), arc("arc-3", 0, 40, 5, 0.3, 2), ellipse("ellipse-4", 0, 60, 4, 61, 3), point("point-5", 0, 80)};
    s.entities.push_back(point("point-6", 0, 100));
    s.entities.push_back(point("point-7", 5, 105));
    s.entities.push_back(point("point-8", 10, 100));
    s.entities.push_back({.id = "spline-9", .kind = sketch::Kind::spline, .numbers = {}, .through = {"point-6", "point-7", "point-8"}});
    const auto before = sketch::analyse(s);
    const auto made = patterned(s, {"line-1", "circle-2", "arc-3", "ellipse-4", "point-5", "spline-9"}, {{}, 0, 3, 30});
    EXPECT_EQ(std::count_if(made.entities.begin(), made.entities.end(), [](const auto &one) { return one.copied.has_value(); }), 18) << "a spline brings its points";
    EXPECT_EQ(sketch::analyse(made).freedoms, before.freedoms);
    EXPECT_LE(worst_miss(made), nearby);
}

// Dragging an original takes the copies along at every step.
TEST(sketch_pattern, copies_follow_while_dragging) {
    Sketch s;
    s.entities = {circle("circle-1", 0, 0, 2)};
    const auto made = patterned(s, {"circle-1"}, {{}, 0, 4, 10});
    sketch::Drag drag(made, center("circle-1"));
    ASSERT_EQ(drag.to(5, 7).status, sketch::Status::solved);
    const auto &last = drag.sketch().entities.back();
    EXPECT_NEAR(last.numbers[0], 35, 1e-5);
    EXPECT_NEAR(last.numbers[1], 7, 1e-5);
}

// #177: a sketch that is all but defined stays quick with many copies. The limits are far above what is measured (printed), for a busy computer.
TEST(sketch_pattern, a_thousand_copies_stay_quick) {
    Sketch s = rectangle(0, 0, 4, 3);
    hold(s, start("line-1"));
    s = sketch::solve(s).sketch;
    Sketch made;
    const double adding = seconds([&] { made = patterned(s, {"line-1", "line-2", "line-3", "line-4"}, {{}, 0, 40, 6}, {{}, 90, 25, 5}); });
    ASSERT_EQ(made.entities.size(), 4000u);
    const double solving = seconds([&] { EXPECT_EQ(sketch::solve(made).status, sketch::Status::solved); });
    const double analysing = seconds([&] { EXPECT_EQ(sketch::analyse(made).freedoms, sketch::analyse(s).freedoms); });
    double step = 0;
    {
        sketch::Drag drag(made, start("line-3"));
        step = seconds([&] {
            for (int i = 1; i <= 10; ++i)
                drag.to(4 + i * 0.05, 3 + i * 0.05);
        }) / 10;
    }
    const double areas = seconds([&] { EXPECT_EQ(sketch::regions(made).list.size(), 1000u); });
    std::printf("1000 copies of 4 lines: add %.3f s, solve %.3f s, analyse %.3f s, drag step %.4f s, regions %.3f s\n", adding, solving, analysing, step, areas);
    EXPECT_LT(adding, 5);
    EXPECT_LT(solving, 2);
    EXPECT_LT(analysing, 2);
    EXPECT_LT(step, 0.5);
    EXPECT_LT(areas, 5);
}
