// Values from outside: the printer, the stock of a part, and the settings of library parts (R-PRM-010). No profile and no
// stock exists in HackCAD yet, so the tests supply them.
#include "core/params/names.h"
#include "params_fixtures.h"

#include <string>

#include <gtest/gtest.h>

using namespace params_fixtures;
namespace params = core::params;

namespace {

std::string printer(const std::string &name, const std::string &values) {
    return commands::make("set_printer", R"({"printer":{"id":")" + name + R"(","name":")" + name + R"(","values":)" + values + "}}");
}

std::string stock(const std::string &part, const std::string &name, double inches) {
    return commands::make("set_stock", R"({"part":")" + part + R"(","stock":{"id":"ply","name":")" + name + R"(","values":{"thickness":)" +
                                           json::write(json::Value{inches * 25.4}) + "}}}");
}

const std::string P1 = printer("P1", R"({"slip":0.2,"nozzle":0.4})"), P2 = printer("P2", R"({"slip":0.25})");

std::string reason(const core::Parameter &parameter) {
    const auto *problem = std::get_if<params::Problem>(&parameter.value);
    return problem ? problem->reason : "";
}

} // namespace

// R-PRM-010 TC-1
TEST(params_sources, the_printer_supplies_values) {
    core::Document document;
    run(document, P1);
    run(document, add("fit_w", "20 + printer.slip", "length"));
    EXPECT_DOUBLE_EQ(value(document, "fit_w"), 20.2);
    run(document, P2);
    EXPECT_DOUBLE_EQ(value(document, "fit_w"), 20.25);
    const auto before = core::write(*document.snapshot());
    for (const auto &command : {edit("printer.slip", "0.3"), params_fixtures::rename("printer.slip", "slip"), params_fixtures::remove("printer.slip"),
                                commands::make("move_parameter", R"({"parameter":"printer.slip"})")})
        EXPECT_EQ(refusal(document, command), "printer.slip is set in the printer profile P2");
    EXPECT_EQ(core::write(*document.snapshot()), before);
    EXPECT_FALSE(refusal(document, add("printer.slip", "1")).empty()) << "nor can one be added by that name";
    ASSERT_TRUE(document.undo());
    EXPECT_DOUBLE_EQ(value(document, "fit_w"), 20.2);
    // What the profile does not have is said.
    run(document, P2);
    EXPECT_EQ(refusal(document, add("hole", "printer.nozzle")), "P2 has no value called nozzle");
}

// R-PRM-010 TC-2
TEST(params_sources, each_part_has_its_own_stock) {
    core::Document document;
    run(document, commands::part("Side"));
    run(document, commands::part("Back"));
    run(document, stock("part-1", "3/4 in plywood", 0.71));
    run(document, stock("part-2", "1/4 in plywood", 0.2));
    run(document, extrude("part-1", "stock.thickness", "20", "5"));
    run(document, extrude("part-2", "stock.thickness", "20", "5"));
    EXPECT_NEAR(setting(document, "extrude-1", "width"), 0.71 * 25.4, 1e-9);
    EXPECT_NEAR(setting(document, "extrude-2", "width"), 0.2 * 25.4, 1e-9);
    run(document, stock("part-1", "3/4 in birch", 0.75));
    EXPECT_NEAR(setting(document, "extrude-1", "width"), 0.75 * 25.4, 1e-9);
    EXPECT_NEAR(setting(document, "extrude-2", "width"), 0.2 * 25.4, 1e-9);
    EXPECT_EQ(refusal(document, add("t", "stock.thickness")), "No project stock is chosen");
    EXPECT_EQ(refusal(document, edit("part-1.stock.thickness", "1")), "stock.thickness is set in the stock 3/4 in birch of the part Side");
    EXPECT_FALSE(refusal(document, edit("stock.thickness", "1")).empty());
}

// R-PRM-010 TC-3
TEST(params_sources, settings_of_a_library_part_can_be_set_and_read) {
    core::Document document;
    run(document, commands::part("rail"));
    run(document, add_to("part-1", "length", "300 mm", true));
    run(document, extrude("part-1", "20", "20", "length"));
    run(document, add("travel", "500", "length"));
    run(document, add("rail_len", "travel + 100", "length"));
    run(document, edit(in_part(document, "part-1", "length").id, "rail_len"));
    run(document, add("half", "rail.length / 2", "length"));
    EXPECT_EQ(worth(in_part(document, "part-1", "length")), 600);
    EXPECT_EQ(value(document, "half"), 300);
    EXPECT_EQ(setting(document, "extrude-1", "distance"), 600);
    run(document, edit(id_of(document, "travel"), "1000"));
    EXPECT_EQ(worth(in_part(document, "part-1", "length")), 1100);
    EXPECT_EQ(value(document, "half"), 550);
    EXPECT_EQ(setting(document, "extrude-1", "distance"), 1100);
    // Nobody could tell the settings of two parts of the same name apart, nor write a name with a space.
    run(document, commands::part("rail"));
    EXPECT_EQ(refusal(document, add_to("part-2", "length", "1 mm", true)), "Another part called rail has a setting called length");
    run(document, commands::part("My shelf"));
    EXPECT_NE(refusal(document, add_to("part-3", "depth", "1 mm", true)).find("not My shelf"), std::string::npos);
}

// R-PRM-010 TC-4
TEST(params_sources, without_a_source_the_last_value_stays) {
    core::Session session;
    const auto &document = session.document();
    run(session, P1);
    run(session, add("fit_w", "20 + printer.slip", "length"));
    run(session, add("twice", "fit_w * 2", "length"));
    run(session, commands::part("Side"));
    run(session, stock("part-1", "3/4 in plywood", 0.71));
    run(session, add_to("part-1", "dado", "stock.thickness"));
    run(session, extrude("part-1", "fit_w", "20", "dado"));
    run(session, commands::make("set_printer", "{}"));
    run(session, commands::make("set_stock", R"({"part":"part-1"})"));
    EXPECT_EQ(reason(named(document, "fit_w")), "No printer is chosen");
    ASSERT_TRUE(named(document, "fit_w").last);
    EXPECT_DOUBLE_EQ(named(document, "fit_w").last->value, 20.2);
    ASSERT_TRUE(named(document, "twice").last);
    EXPECT_EQ(reason(in_part(document, "part-1", "dado")), "This part has no stock");
    EXPECT_DOUBLE_EQ(in_part(document, "part-1", "dado").last->value, 0.71 * 25.4);
    EXPECT_DOUBLE_EQ(setting(document, "extrude-1", "width"), 20.2);

    const auto rows = *view(session, "parameters").member("parameters")->as<json::Array>();
    EXPECT_EQ(text(rows[0], "last"), "20.2 mm");
    EXPECT_EQ(text(*rows[0].member("result"), "reason"), "No printer is chosen");

    // A file keeps it, and choosing a printer again gives a value.
    auto again = core::read(core::write(*document.snapshot()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(again));
    auto &model = std::get<core::Model>(again);
    params::settle_all(model);
    ASSERT_TRUE(params::named(model, "fit_w")->last);
    EXPECT_DOUBLE_EQ(params::named(model, "fit_w")->last->value, 20.2);
    run(session, P2);
    EXPECT_DOUBLE_EQ(value(document, "twice"), 40.5);
}

// R-PRM-009 C7, C8 and R-PRM-010 C7: what a list of the parameters needs.
TEST(params_sources, the_view_says_where_each_value_comes_from) {
    core::Session session;
    run(session, commands::part("Back"));
    run(session, P1);
    run(session, stock("part-1", "Ply", 0.5));
    run(session, add("boss_h", "10", "length"));
    run(session, add_to("part-1", "boss_h", "8 mm"));
    run(session, add_to("part-1", "deep", "boss_h + printer.slip"));
    const auto all = view(session, "parameters");
    const auto &rows = *all.member("parameters")->as<json::Array>();
    ASSERT_EQ(rows.size(), 3u);
    EXPECT_EQ(text(rows[0], "scope"), "document");
    EXPECT_EQ(text(rows[0], "hides"), "");
    EXPECT_EQ(text(rows[1], "scope"), "part-1");
    EXPECT_EQ(text(rows[1], "hides"), "10 mm");
    EXPECT_EQ(rows[0].member("uses")->as<json::Array>()->size(), 0u);
    ASSERT_EQ(rows[1].member("uses")->as<json::Array>()->size(), 1u);
    EXPECT_EQ(text(rows[1].member("uses")->as<json::Array>()->front(), "part"), "part-1");
    const auto &outside = *all.member("outside")->as<json::Array>();
    ASSERT_EQ(outside.size(), 4u);
    EXPECT_EQ(text(outside[1], "name"), "printer.slip");
    EXPECT_EQ(text(outside[1], "part"), "");
    EXPECT_EQ(text(*outside[1].member("source"), "name"), "P1");
    EXPECT_EQ(outside[1].member("uses")->as<json::Array>()->size(), 1u);
    EXPECT_EQ(text(outside[2], "id"), "part-1.stock.name"); // R-WOOD-002 C2
    EXPECT_EQ(text(outside[3], "id"), "part-1.stock.thickness");
    EXPECT_EQ(text(outside[3], "part"), "part-1");

    // A formula is read with the names that count where it goes.
    const auto shown = [&](const std::string &where) {
        return text(view(session, "expression", *json::parse(R"({"formula":"boss_h","kind":"length")" + where + "}")), "shown");
    };
    EXPECT_EQ(shown(""), "10 mm");
    EXPECT_EQ(shown(R"(,"owner":"part-1")"), "8 mm");
    EXPECT_EQ(shown(R"(,"parameter":")" + text(rows[2], "id") + "\""), "8 mm");
}
