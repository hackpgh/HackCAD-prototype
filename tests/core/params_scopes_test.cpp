// Parameters of the project and of its parts (R-PRM-009).
#include "core/params/names.h"
#include "params_fixtures.h"

#include <string>
#include <variant>

#include <gtest/gtest.h>

using namespace params_fixtures;
namespace params = core::params;

namespace {

std::string move_to(const std::string &id, const std::string &part = "") {
    json::Object args{{"parameter", {id}}};
    if (!part.empty())
        args["part"] = json::Value{part};
    return commands::make("move_parameter", json::write(json::Value{std::move(args)}));
}

const std::string BACK = "part-1", FRONT = "part-2", LID = "part-3";

void three_parts(core::Document &document) {
    for (const auto *name : {"Back", "Front", "Lid"})
        run(document, commands::part(name));
}

} // namespace

// R-PRM-009 TC-1
TEST(params_scopes, a_part_uses_its_own_before_the_projects) {
    core::Document document;
    three_parts(document);
    run(document, add("boss_h", "10", "length"));
    run(document, add_to(BACK, "boss_h", "8 mm"));
    run(document, add_to(FRONT, "boss_h", "12 mm"));
    for (const auto &part : {BACK, FRONT, LID})
        run(document, extrude(part, "20", "20", "boss_h + 1"));
    EXPECT_EQ(setting(document, "extrude-1", "distance"), 9);
    EXPECT_EQ(setting(document, "extrude-2", "distance"), 13);
    EXPECT_EQ(setting(document, "extrude-3", "distance"), 11);

    // Each follows its own, also with the other names that hide one.
    run(document, edit(id_of(document, "boss_h"), "20"));
    EXPECT_EQ(setting(document, "extrude-1", "distance"), 9);
    EXPECT_EQ(setting(document, "extrude-3", "distance"), 21);
    run(document, edit(in_part(document, BACK, "boss_h").id, "5"));
    EXPECT_EQ(setting(document, "extrude-1", "distance"), 6);
    EXPECT_EQ(setting(document, "extrude-2", "distance"), 13);
    // The same name twice in one scope is refused, also in other capitals.
    EXPECT_FALSE(refusal(document, add_to(BACK, "Boss_h", "1")).empty());
}

// R-PRM-009 TC-2
TEST(params_scopes, the_name_of_another_part_is_refused) {
    core::Document document;
    three_parts(document);
    run(document, add_to(BACK, "rib_t", "2 mm"));
    const std::string reason = "rib_t belongs to the part Back. Move it to the project to use it here.";
    EXPECT_NE(refusal(document, extrude(FRONT, "20", "20", "rib_t")).find(reason), std::string::npos);
    EXPECT_EQ(refusal(document, add("twice", "rib_t * 2")), reason);
    EXPECT_EQ(refusal(document, add_to(FRONT, "twice", "rib_t * 2")), reason);
    run(document, extrude(BACK, "20", "20", "rib_t"));
    EXPECT_EQ(setting(document, "extrude-1", "distance"), 2);
}

// R-PRM-009 TC-3
TEST(params_scopes, moving_keeps_every_value_or_is_refused) {
    core::Document document;
    three_parts(document);
    run(document, add("wall", "2", "length"));
    EXPECT_EQ(named(document, "wall").scope, "document") << "a new one is in the project";
    run(document, extrude(BACK, "20", "20", "wall"));
    run(document, extrude(FRONT, "20", "20", "wall"));
    run(document, add_to(BACK, "rib_t", "wall * 2"));
    run(document, extrude(BACK, "20", "20", "rib_t"));
    const auto before = core::write(*document.snapshot());

    EXPECT_EQ(refusal(document, move_to(id_of(document, "wall"), BACK)),
              "wall is used in Front (Extrude 2: distance), which would lose its value. It can be moved when it is used only in the part "
              "Back.");
    EXPECT_EQ(core::write(*document.snapshot()), before);

    const auto rib = in_part(document, BACK, "rib_t").id;
    run(document, move_to(rib));
    EXPECT_EQ(id_of(document, "rib_t"), rib);
    EXPECT_EQ(value(document, "rib_t"), 4);
    EXPECT_EQ(setting(document, "extrude-3", "distance"), 4);
    run(document, extrude(LID, "20", "20", "rib_t"));
    ASSERT_TRUE(document.undo());
    ASSERT_TRUE(document.undo());
    EXPECT_EQ(core::write(*document.snapshot()), before);
    EXPECT_FALSE(refusal(document, move_to(rib, BACK)).empty()) << "it is there already";
}

// R-PRM-009 C6: a move never makes a formula mean another parameter, whichever way round.
TEST(params_scopes, moving_never_changes_what_a_formula_means) {
    core::Document document;
    three_parts(document);
    run(document, add("gap", "1", "length"));
    run(document, add_to(BACK, "gap", "3 mm"));
    run(document, add_to(BACK, "slot", "gap * 2"));
    run(document, add("lid_t", "gap + 1 mm"));
    EXPECT_FALSE(refusal(document, move_to(in_part(document, BACK, "gap").id)).empty()) << "the name is taken";
    // slot would take the gap of the project.
    EXPECT_EQ(refusal(document, move_to(in_part(document, BACK, "slot").id)), "slot uses gap of the part Back. Move that to the project first.");
    // lid_t would take the gap of Back.
    EXPECT_EQ(refusal(document, move_to(id_of(document, "lid_t"), BACK)), "lid_t uses gap, which is something else in the part Back");
    run(document, move_to(id_of(document, "lid_t"), FRONT));
    EXPECT_EQ(worth(in_part(document, FRONT, "lid_t")), 2);
}

// R-PRM-009 C3 with R-PRM-004: renaming and deleting look at scopes too.
TEST(params_scopes, renaming_and_deleting_stay_in_their_scope) {
    core::Document document;
    three_parts(document);
    run(document, add("wall", "2", "length"));
    run(document, add_to(BACK, "wall", "3 mm"));
    run(document, extrude(BACK, "20", "20", "wall"));
    run(document, extrude(FRONT, "20", "20", "wall"));
    const auto own = in_part(document, BACK, "wall").id;
    run(document, rename(own, "shell_t"));
    EXPECT_EQ(formula(document, "extrude-1", "distance"), "shell_t");
    EXPECT_EQ(formula(document, "extrude-2", "distance"), "wall");
    // A name that would take over the formulas of another is refused.
    EXPECT_EQ(refusal(document, rename(id_of(document, "wall"), "shell_t")), "") << "nothing in Back uses the project's";
    EXPECT_EQ(formula(document, "extrude-2", "distance"), "shell_t");
    EXPECT_EQ(setting(document, "extrude-1", "distance"), 3);
    EXPECT_EQ(setting(document, "extrude-2", "distance"), 2);
    run(document, add_to(BACK, "other", "1 mm"));
    run(document, add("outer", "7", "length"));
    run(document, extrude(BACK, "20", "20", "outer"));
    EXPECT_FALSE(refusal(document, rename(in_part(document, BACK, "other").id, "outer")).empty());

    // Deleting the one that is used asks for what takes its place, which may be the project's of the same name.
    EXPECT_EQ(refusal(document, remove(own)), "shell_t is used in 1 place");
    run(document, remove(own, R"({"parameter":")" + id_of(document, "shell_t") + "\"}"));
    EXPECT_EQ(setting(document, "extrude-1", "distance"), 2);
    EXPECT_EQ(setting(document, "extrude-2", "distance"), 2);
}

// Loops are found across scopes, and the same name in two scopes is none.
TEST(params_scopes, loops_cross_scopes) {
    core::Document document;
    three_parts(document);
    run(document, add("a", "1", "length"));
    run(document, add_to(BACK, "length", "a * 2", true));
    EXPECT_EQ(refusal(document, add("b", "length")), "length is a setting of the part Back. Write Back.length to use it here.");
    run(document, add("b", "Back.length + 1 mm"));
    EXPECT_EQ(value(document, "b"), 3);
    const auto before = core::write(*document.snapshot());
    EXPECT_NE(refusal(document, edit(id_of(document, "a"), "b")).find("→"), std::string::npos);
    EXPECT_EQ(core::write(*document.snapshot()), before);
    // A part's own a that uses the project's b, which uses the project's a, is no loop.
    run(document, add_to(BACK, "a", "b + 1 mm"));
    EXPECT_EQ(worth(in_part(document, BACK, "a")), 4);
    // Its own name means itself there.
    EXPECT_FALSE(refusal(document, edit(in_part(document, BACK, "a").id, "a + 1 mm")).empty());
}

// The parameters of a part go with it, but not while the project uses one of its settings.
TEST(params_scopes, a_part_takes_its_parameters_along) {
    core::Document document;
    three_parts(document);
    run(document, add_to(BACK, "rib_t", "2 mm"));
    run(document, add_to(BACK, "length", "50 mm", true));
    run(document, add("half", "Back.length / 2"));
    EXPECT_NE(refusal(document, commands::make("delete_part", R"({"part":"part-1"})")).find("half"), std::string::npos);
    run(document, commands::make("rename_part", R"({"part":"part-1","name":"rail"})"));
    EXPECT_EQ(named(document, "half").formula, "rail.length / 2");
    EXPECT_FALSE(refusal(document, commands::make("rename_part", R"({"part":"part-1","name":"My rail"})")).empty());
    run(document, edit(id_of(document, "half"), "25 mm"));
    run(document, commands::make("delete_part", R"({"part":"part-1"})"));
    EXPECT_EQ(document.snapshot()->parameters.size(), 1u);
    ASSERT_TRUE(document.undo());
    EXPECT_EQ(document.snapshot()->parameters.size(), 3u);
}

// Scopes, settings and the printer come back from a file as they were.
TEST(params_scopes, a_file_keeps_them) {
    core::Document document;
    three_parts(document);
    run(document, add("wall", "2", "length"));
    run(document, add_to(BACK, "wall", "3 mm"));
    run(document, add_to(BACK, "length", "wall * 10", true));
    run(document, extrude(BACK, "20", "20", "wall"));
    run(document, commands::make("set_printer", R"({"printer":{"id":"P1","name":"P1","values":{"slip":0.2}}})"));
    run(document, commands::make("set_stock", R"({"part":"part-1","stock":{"id":"ply","name":"Ply","values":{"thickness":18}}})"));
    run(document, add_to(BACK, "dado", "stock.thickness + printer.slip"));
    const auto text = core::write(*document.snapshot());
    auto again = core::read(text);
    ASSERT_TRUE(std::holds_alternative<core::Model>(again));
    auto &model = std::get<core::Model>(again);
    EXPECT_EQ(core::write(model), text);
    params::settle_all(model);
    EXPECT_EQ(worth(*params::named(model, "wall", false, BACK)), 3);
    EXPECT_EQ(worth(*params::named(model, "length", false, BACK)), 20) << "a setting reads the project's names";
    EXPECT_DOUBLE_EQ(worth(*params::named(model, "dado", false, BACK)), 18.2);
}
