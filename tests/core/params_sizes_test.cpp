// Names and formulas in the sizes of a sketch: new names in one step with the size that asked for them (R-PRM-006), one
// parameter for sizes that exist (R-PRM-007), every use with words for its place (R-PRM-008), and the order and groups of
// the panel (R-PRM-005).
#include "core/document.h"
#include "core/params/sizes.h"
#include "core/profiles.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/sketch/views.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <string>
#include <variant>
#include <vector>

#include "params_fixtures.h"
#include "timing.h"

using namespace params_fixtures;

namespace {

// A document with one part and an empty sketch in it.
struct Bench {
    core::Session session;
    const core::Document &document = session.document();

    Bench() {
        run(session, commands::part("Plate"));
        run(session, commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    }
    std::string draw(const std::string &shape, const std::string &points, const std::string &values, const std::string &create = "", const std::string &more = "") {
        return refusal(session, commands::make("draw_shape", R"({"feature":"sketch-1","shape":")" + shape + R"(","points":)" + points + R"(,"values":)" +
                                                                  values + (create.empty() ? "" : R"(,"create":)" + create) + more + "}"));
    }
    std::string resize(const std::string &rule, const std::string &value, const std::string &create = "") {
        return refusal(session, commands::make("change_rule", R"({"feature":"sketch-1","rule":")" + rule + R"(","value":)" + value +
                                                                   (create.empty() ? "" : R"(,"create":)" + create) + "}"));
    }
    std::string use(const std::vector<std::string> &rules, const std::string &what, const std::string &more = "") {
        std::string places = more;
        for (const auto &rule : rules)
            places += (places.empty() ? "" : ",") + std::string(R"({"feature":"sketch-1","field":")") + rule + "\"}";
        return refusal(session, commands::make("use_parameter", R"({"places":[)" + places + "]," + what + "}"));
    }
    // The line of the list for a dimension; no value when there is none with this label.
    json::Value row(const std::string &label, std::size_t which = 0) {
        const auto view = core::sketch_views::read_rules(session, json::parse(R"({"sketch":"sketch-1"})").value());
        EXPECT_EQ(schema::check(view, *schema::definition("view:sketch_rules")).value_or(""), "");
        for (const auto &one : *view.member("rows")->as<json::Array>())
            if (text(one, "label") == label && which-- == 0)
                return one;
        ADD_FAILURE() << "no dimension " << label;
        return {};
    }
    std::string rule(const std::string &label, std::size_t which = 0) {
        const auto found = row(label, which);
        return found.member("rules") ? *found.member("rules")->as<json::Array>()->front().as<std::string>() : std::string();
    }
    double size(const std::string &label, std::size_t which = 0) {
        const auto found = row(label, which);
        return found.member("value") ? *found.member("value")->as<double>() : 0;
    }
    std::string by(const std::string &label, std::size_t which = 0) { return text(row(label, which), "formula"); }
    std::string state() {
        return text(core::sketch_views::read_rules(session, json::parse(R"({"sketch":"sketch-1"})").value()), "state");
    }
    bool has(const std::string &name) const { return core::params::named(*document.snapshot(), name) != nullptr; }
};

const std::string GRID = R"([{"name":"grid","formula":"42","kind":"length"}])";

} // namespace

// R-PRM-006 TC-1, R-PRM-006.C5
TEST(params_sizes, a_new_name_and_the_size_it_gives_are_one_step) {
    Bench bench;
    ASSERT_EQ(bench.draw("rectangle", "[[0,0],[42,20]]", "[42,null]"), "");
    const auto width = bench.rule("width");
    ASSERT_EQ(bench.resize(width, R"("grid")", GRID), "");
    EXPECT_EQ(value(bench.document, "grid"), 42);
    EXPECT_EQ(bench.by("width"), "grid");
    run(bench.session, edit(id_of(bench.document, "grid"), "50"));
    EXPECT_NEAR(bench.size("width"), 50, 1e-9);
    ASSERT_TRUE(bench.session.undo());
    ASSERT_TRUE(bench.session.undo());
    EXPECT_FALSE(bench.has("grid"));
    EXPECT_EQ(bench.by("width"), "");
    EXPECT_NEAR(bench.size("width"), 42, 1e-9);
}

// R-PRM-006.C5, R-PRM-006.C7: nothing is left of a command that is refused.
TEST(params_sizes, a_refused_size_makes_no_parameter) {
    Bench bench;
    ASSERT_EQ(bench.draw("circle", "[[0,0],[5,0]]", "[10]"), "");
    const auto hole = bench.rule("diameter");
    EXPECT_NE(bench.resize(hole, R"("grid * lip")", GRID), "");
    EXPECT_FALSE(bench.has("grid"));
    EXPECT_EQ(bench.resize(hole, R"("grid")", R"([{"name":"2x","formula":"4"}])").empty(), false);
    EXPECT_EQ(bench.resize(hole, R"("0 * grid")", GRID), "This size must be more than 0");
    EXPECT_FALSE(bench.has("grid"));
    EXPECT_EQ(bench.size("diameter"), 10);
    ASSERT_EQ(bench.resize(hole, R"("base_h + lip_h")", R"([{"name":"base_h","formula":"8"},{"name":"lip_h","formula":"base_h / 2"}])"), "")
        << "two in one step, the second from the first";
    EXPECT_NEAR(bench.size("diameter"), 12, 1e-9);
    ASSERT_TRUE(bench.session.undo());
    EXPECT_FALSE(bench.has("base_h"));
    EXPECT_FALSE(bench.has("lip_h"));
}

// R-PRM-006.C1, R-PRM-006.C3: what is shown before is what comes.
TEST(params_sizes, a_shape_is_drawn_with_names) {
    Bench bench;
    run(bench.session, add("wall", "2", "length"));
    const auto shown = core::sketch_views::read_shape(
        bench.session, json::parse(R"({"feature":"sketch-1","shape":"rectangle","points":[[0,0],[9,9]],"values":["wall * 20","d"],"create":[{"name":"d","formula":"7"}]})").value());
    ASSERT_TRUE(shown.member("sizes")) << json::write(shown);
    EXPECT_EQ(json::write(*shown.member("sizes")), "[40,7]");
    ASSERT_EQ(bench.draw("rectangle", "[[0,0],[9,9]]", R"(["wall * 20","wall"])"), "");
    EXPECT_EQ(bench.by("width"), "wall * 20");
    EXPECT_EQ(bench.by("height"), "wall");
    ASSERT_EQ(bench.draw("circle", "[[60,0],[65,0]]", R"(["wall * 2"])"), "");
    EXPECT_EQ(bench.by("diameter"), "wall * 2");
    ASSERT_EQ(bench.draw("slot", "[[80,0],[90,0],[80,3]]", R"([null,"wall * 3"])"), "");
    run(bench.session, edit(id_of(bench.document, "wall"), "3"));
    EXPECT_NEAR(bench.size("width"), 60, 1e-9);
    EXPECT_NEAR(bench.size("height"), 3, 1e-9);
    EXPECT_NEAR(bench.size("diameter"), 6, 1e-9);
    EXPECT_EQ(bench.state(), "free");
}

// R-PRM-006.C1: a corner and an offset take a name too, and an angle counts in degrees.
TEST(params_sizes, corners_offsets_and_angles_take_names) {
    Bench bench;
    run(bench.session, add("r", "3", "length"));
    run(bench.session, add("lean", "60 deg", "angle"));
    ASSERT_EQ(bench.draw("rectangle", "[[0,0],[40,20]]", "[40,20]"), "");
    const auto edit_with = [&](const std::string &args) { return refusal(bench.session, commands::make("edit_sketch", args)); };
    ASSERT_EQ(edit_with(R"({"feature":"sketch-1","tool":"fillet","points":[[0,0]],"size":"r","reach":1})"), "");
    EXPECT_EQ(bench.by("corner radius"), "r");
    EXPECT_EQ(bench.size("corner radius"), 3);
    run(bench.session, edit(id_of(bench.document, "r"), "5"));
    EXPECT_NEAR(bench.size("corner radius"), 5, 1e-9);
    ASSERT_EQ(bench.draw("line", "[[100,0],[120,0]]", "[null]"), "");
    ASSERT_EQ(bench.draw("line", "[[100,50],[110,65]]", "[null]"), "");
    std::vector<std::string> lines;
    for (const auto &entity : *feature(bench.document, "sketch-1")->params.at("entities").as<json::Array>())
        if (text(entity, "kind") == "line")
            lines.push_back(text(entity, "id"));
    const auto items = R"("items":[{"entity":")" + lines[lines.size() - 2] + R"("},{"entity":")" + lines.back() + R"("}])";
    ASSERT_EQ(refusal(bench.session, commands::make("add_rule", R"({"feature":"sketch-1","type":"angle",)" + items + R"(,"value":"lean"})")), "");
    EXPECT_EQ(bench.by("angle"), "lean");
    EXPECT_NEAR(bench.size("angle"), 60, 1e-9);
    run(bench.session, edit(id_of(bench.document, "lean"), "45"));
    EXPECT_NEAR(bench.size("angle"), 45, 1e-9);
    EXPECT_NE(bench.resize(bench.rule("angle"), R"("r")"), "") << "a length is no angle";
}

// R-PRM-003, R-SKT-025: a drawing that cannot follow says so, keeps its shape, and follows again later.
TEST(params_sizes, a_drawing_that_cannot_follow_says_so) {
    Bench bench;
    run(bench.session, add("w", "40", "length"));
    ASSERT_EQ(bench.draw("line", "[[0,0],[40,0]]", R"(["w"])"), "");
    ASSERT_EQ(bench.draw("line", "[[40,0],[20,25]]", "[30]", "", R"(,"reach":1)"), "");
    const auto ends = json::write(*feature(bench.document, "sketch-1")->params.at("entities").as<json::Array>()->back().member("end"));
    ASSERT_EQ(bench.draw("line", "[[0,0]," + ends + "]", "[null]"), "") << "a triangle";
    ASSERT_EQ(refusal(bench.session, commands::make("add_rule", R"({"feature":"sketch-1","type":"length","items":[{"entity":"line-3"}],"value":30})")), "");
    const auto shape = json::write(feature(bench.document, "sketch-1")->params.at("entities"));
    run(bench.session, edit(id_of(bench.document, "w"), "100"));
    EXPECT_EQ(bench.state(), "conflict");
    EXPECT_EQ(json::write(feature(bench.document, "sketch-1")->params.at("entities")), shape);
    EXPECT_EQ(bench.by("length"), "w");
    EXPECT_EQ(bench.size("length"), 100);
    run(bench.session, edit(id_of(bench.document, "w"), "50"));
    EXPECT_NE(bench.state(), "conflict");
    EXPECT_NEAR(bench.size("length"), 50, 1e-9);
    // One that exists is not given to a size when the drawing can't have it.
    run(bench.session, add("long", "100", "length"));
    EXPECT_EQ(bench.use({bench.rule("length")}, R"("parameter":")" + id_of(bench.document, "long") + "\""), "Sketch 1 can't have the size that long gives");
}

// R-PRM-004, R-PRM-006: what takes a formula away, and that renaming and deleting reach sketches.
TEST(params_sizes, names_in_a_sketch_are_kept_like_all_others) {
    Bench bench;
    run(bench.session, add("w", "40", "length"));
    ASSERT_EQ(bench.draw("rectangle", "[[0,0],[40,20]]", R"(["w","w / 2"])"), "");
    run(bench.session, rename(id_of(bench.document, "w"), "box_w"));
    EXPECT_EQ(bench.by("width"), "box_w");
    EXPECT_EQ(bench.by("height"), "box_w / 2");
    EXPECT_EQ(refusal(bench.session, remove(id_of(bench.document, "box_w"))), "box_w is used in 2 places");

    const auto read = core::read(core::write(*bench.document.snapshot()));
    const auto *again = std::get_if<core::Model>(&read);
    ASSERT_TRUE(again);
    EXPECT_EQ(again->parts.front()->features.front()->formulas.size(), 2u) << "kept in the file";

    ASSERT_EQ(bench.resize(bench.rule("width"), "44"), "");
    EXPECT_EQ(bench.by("width"), "") << "a plain number takes the place of the formula";
    ASSERT_EQ(refusal(bench.session, commands::make("change_rule", R"({"feature":"sketch-1","rule":")" + bench.rule("height") + R"(","measure":true})")), "");
    EXPECT_EQ(bench.by("height"), "") << "what only measures has no formula";
    EXPECT_EQ(core::params::uses(*bench.document.snapshot(), id_of(bench.document, "box_w")).size(), 0u);
    run(bench.session, remove(id_of(bench.document, "box_w")));
    ASSERT_TRUE(bench.session.undo());
    ASSERT_TRUE(bench.session.undo());
    EXPECT_EQ(bench.by("height"), "box_w / 2");
    ASSERT_EQ(refusal(bench.session, commands::make("remove_rules", R"({"feature":"sketch-1","rules":[")" + bench.rule("height") + "\"]}")), "");
    EXPECT_EQ(core::params::uses(*bench.document.snapshot(), id_of(bench.document, "box_w")).size(), 0u);
}

// R-PRM-008 TC-1, R-PRM-008.C4: the kinds of uses that there are so far.
TEST(params_sizes, every_use_is_listed_with_words) {
    Bench bench;
    run(bench.session, add("wall", "2", "length"));
    run(bench.session, add("inner", "20 - 2 * wall", "length"));
    run(bench.session, extrude("part-1", "40", "20", "wall"));
    ASSERT_EQ(bench.draw("circle", "[[0,0],[5,0]]", R"(["wall * 2"])"), "");
    ASSERT_EQ(bench.draw("circle", "[[30,0],[35,0]]", "[10]"), "");
    const auto all = core::params::uses(*bench.document.snapshot(), id_of(bench.document, "wall"));
    ASSERT_EQ(all.size(), 3u);
    EXPECT_EQ(all[0].name, "inner");
    EXPECT_EQ(all[0].label, "");
    std::vector<std::string> said;
    for (const auto &use : all)
        said.push_back(use.name + " " + use.label);
    EXPECT_NE(std::find(said.begin(), said.end(), "Extrude 1 distance"), said.end());
    EXPECT_NE(std::find(said.begin(), said.end(), "Sketch 1 diameter of Circle 1"), said.end());
}

// R-PRM-007 TC-1 (the core), R-PRM-007.C3
TEST(params_sizes, a_size_becomes_a_parameter_and_nothing_moves) {
    Bench bench;
    ASSERT_EQ(bench.draw("rectangle", "[[0,0],[40,20]]", "[40,20]"), "");
    const auto before = bench.document.snapshot();
    ASSERT_EQ(bench.use({bench.rule("width")}, R"("name":"width")"), "");
    EXPECT_EQ(value(bench.document, "width"), 40);
    EXPECT_EQ(named(bench.document, "width").kind, core::params::Kind::length);
    EXPECT_EQ(bench.by("width"), "width");
    EXPECT_EQ(json::write(json::Value{before->parts.front()->features.front()->params}),
              json::write(json::Value{feature(bench.document, "sketch-1")->params}));
    ASSERT_TRUE(bench.session.undo());
    EXPECT_FALSE(bench.has("width"));
    EXPECT_EQ(bench.by("width"), "");
    EXPECT_NE(bench.use({bench.rule("width")}, R"("name":"2x")"), "");
    EXPECT_NE(bench.use({"c-99"}, R"("name":"x")"), "");
}

// R-PRM-007 TC-2
TEST(params_sizes, a_formula_moves_along) {
    Bench bench;
    run(bench.session, add("width", "40", "length"));
    ASSERT_EQ(bench.draw("circle", "[[0,0],[5,0]]", R"(["width / 2"])"), "");
    ASSERT_EQ(bench.use({bench.rule("diameter")}, R"("name":"half")"), "");
    EXPECT_EQ(named(bench.document, "half").formula, "width / 2");
    EXPECT_EQ(bench.by("diameter"), "half");
    run(bench.session, edit(id_of(bench.document, "width"), "60"));
    EXPECT_NEAR(bench.size("diameter"), 30, 1e-9);
}

// R-PRM-007 TC-3 and TC-4 (the core)
TEST(params_sizes, one_parameter_for_equal_sizes) {
    Bench bench;
    for (const char *at : {"[[0,0],[2,0]]", "[[20,0],[22,0]]", "[[40,0],[42,0]]"})
        ASSERT_EQ(bench.draw("circle", at, "[3.4]"), "");
    ASSERT_EQ(bench.draw("circle", "[[60,0],[65,0]]", "[8]"), "");
    const std::vector<std::string> three{bench.rule("diameter", 0), bench.rule("diameter", 1), bench.rule("diameter", 2)};
    EXPECT_EQ(bench.use({three[0], bench.rule("diameter", 3)}, R"("name":"d")"), "These sizes aren't equal: 3.4 and 8");
    const auto asked = [&](const std::string &one, const std::string &other) { // what a menu says before
        const auto place = [](const std::string &rule) { return R"({"feature":"sketch-1","field":")" + rule + "\"}"; };
        const auto places = R"({"places":[)" + place(one) + "," + place(other) + "]}";
        return text(view(bench.session, "shared_size", json::parse(places).value()), "problem");
    };
    EXPECT_EQ(asked(three[0], bench.rule("diameter", 3)), "These sizes aren't equal: 3.4 and 8");
    EXPECT_EQ(asked(three[0], three[1]), "");
    EXPECT_EQ(text(bench.row("diameter"), "written"), "3.4"); // for a field, without the sign
    const auto revision = bench.document.revision();
    ASSERT_EQ(bench.use(three, R"("name":"screw_d")"), "");
    EXPECT_EQ(bench.document.revision(), revision + 1);
    run(bench.session, edit(id_of(bench.document, "screw_d"), "4.5"));
    for (std::size_t i = 0; i < 3; ++i)
        EXPECT_NEAR(bench.size("diameter", i), 4.5, 1e-9);
    // One that exists, in a setting of a feature and a size of a sketch together.
    run(bench.session, commands::extrude("part-1", 8, 20, 10));
    ASSERT_EQ(bench.use({bench.rule("diameter", 3)}, R"("parameter":")" + id_of(bench.document, "screw_d") + "\"",
                        R"({"feature":"extrude-1","field":"width"})"),
              "");
    EXPECT_EQ(setting(bench.document, "extrude-1", "width"), 4.5);
    EXPECT_NEAR(bench.size("diameter", 3), 4.5, 1e-9);
}

// R-PRM-007, R-PRM-004: a formula with a name of the part gives a parameter of the part.
TEST(params_sizes, a_parameter_goes_where_its_names_count) {
    Bench bench;
    run(bench.session, add_to("part-1", "lip", "4"));
    ASSERT_EQ(bench.draw("circle", "[[0,0],[5,0]]", R"(["lip * 2"])"), "");
    ASSERT_EQ(bench.use({bench.rule("diameter")}, R"("name":"hole")"), "");
    EXPECT_EQ(worth(in_part(bench.document, "part-1", "hole")), 8);
    EXPECT_EQ(bench.by("diameter"), "hole");
}

// R-PRM-007: a size in inches is taken over in inches.
TEST(params_sizes, a_size_in_inches_keeps_its_length) {
    Bench bench;
    run(bench.session, commands::make("set_units", R"({"units":"in_fractions"})"));
    ASSERT_EQ(bench.draw("circle", "[[0,0],[5,0]]", R"(["3/4"])"), "");
    EXPECT_NEAR(bench.size("diameter"), 19.05, 1e-9);
    ASSERT_EQ(bench.use({bench.rule("diameter")}, R"("name":"hole")"), "");
    EXPECT_NEAR(value(bench.document, "hole"), 19.05, 1e-9);
    run(bench.session, commands::make("set_units", R"({"units":"mm"})"));
    EXPECT_NEAR(bench.size("diameter"), 19.05, 1e-9);
}

// R-PRM-005.C5, R-PRM-005.C10
TEST(params_sizes, groups_and_order) {
    core::Document document;
    for (const char *name : {"a", "b", "c", "d"})
        run(document, add(name, "1", "length"));
    const auto arrange = [&](const std::string &ids, const std::string &more) {
        return refusal(document, commands::make("arrange_parameters", R"({"parameters":[)" + ids + "]," + more + "}"));
    };
    const auto names = [&] {
        std::string all;
        for (const auto &parameter : document.snapshot()->parameters)
            all += parameter->name;
        return all;
    };
    const auto id = [&](const char *name) { return "\"" + id_of(document, name) + "\""; };
    ASSERT_EQ(arrange(id("a") + "," + id("c"), R"("group":"System")"), "");
    EXPECT_EQ(named(document, "a").group, "System");
    EXPECT_EQ(named(document, "c").group, "System");
    EXPECT_EQ(names(), "abcd");
    ASSERT_EQ(arrange(id("d"), R"("before":)" + id("a")), "");
    EXPECT_EQ(names(), "dabc");
    ASSERT_EQ(arrange(id("a") + "," + id("b"), R"("before":"")"), "");
    EXPECT_EQ(names(), "dcab");
    ASSERT_EQ(arrange(id("a") + "," + id("c"), R"("group":"")"), "");
    EXPECT_EQ(named(document, "a").group, "") << "a group goes when nothing is in it any more; its parameters stay";
    EXPECT_NE(arrange(R"("parameter-99")", R"("group":"")"), "");
    EXPECT_NE(arrange(id("a"), R"("before":)" + id("a")), "");
}

// R-PRM-006.C4, R-PRM-006.C6: what a field has to ask for
TEST(params_sizes, names_that_stand_for_nothing) {
    core::Session session;
    run(session, add("wall", "2", "length"));
    const auto unknown = [&](const char *formula, const char *more = "") {
        const auto read = view(session, "expression", json::parse(std::string(R"({"formula":")") + formula + "\"" + more + "}").value());
        std::string all;
        if (const auto *names = read.member("unknown"))
            for (const auto &name : *names->as<json::Array>())
                all += *name.as<std::string>() + " ";
        return all;
    };
    EXPECT_EQ(unknown("wall * 2"), "");
    EXPECT_EQ(unknown("base_h + lip_h + base_h + wall"), "base_h lip_h ");
    EXPECT_EQ(unknown("base_h + lip_h", R"(,"create":[{"name":"base_h","formula":"8"}])"), "lip_h ");
    EXPECT_EQ(unknown("12 +"), "");
    EXPECT_EQ(unknown("yes"), "");
    EXPECT_EQ(unknown("rail.length"), "") << "only its part can have it";
}

// The limit for what people type with 200 named sizes (R-PRM-006.C3): everything that one key or one Enter asks of the core.
TEST(params_sizes, two_hundred_named_sizes) {
    Bench bench;
    run(bench.session, add("wall", "4", "length"));
    for (int i = 0; i < 200; ++i) {
        const auto x = std::to_string(i % 20 * 10), y = std::to_string(i / 20 * 10);
        ASSERT_EQ(bench.draw("circle", "[[" + x + "," + y + "],[" + x + "," + y + ".5]]", R"(["wall"])"), "");
    }
    const auto time = [](const auto &what) {
        const auto start = std::chrono::steady_clock::now();
        what();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    };
    const double read = timing::best_within(100, [&] { return time([&] { view(bench.session, "parameters"); }); });
    const double key = timing::best_within(16, [&] { return time([&] { view(bench.session, "expression", json::parse(R"({"formula":"wall * 2","kind":"length","owner":"sketch-1"})").value()); }); });
    const double rows = time([&] { EXPECT_EQ(bench.by("diameter", 199), "wall"); });
    int wall = 4;
    const double all = timing::best_within(1000, [&] { return time([&] { run(bench.session, edit(id_of(bench.document, "wall"), std::to_string(++wall))); }); });
    EXPECT_NEAR(bench.size("diameter", 120), wall, 1e-9);
    std::printf("200 named sizes: parameters %.1f ms, a key %.2f ms, rules %.1f ms, another value for all %.1f ms\n", read, key, rows, all);
    if (!timing::SIMULATOR && timing::SLOW_BUILD.empty()) {
        EXPECT_LT(read, 100);
        EXPECT_LT(key, 16);
        EXPECT_LT(all, 1000);
    }
}
