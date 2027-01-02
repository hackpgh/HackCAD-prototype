// The operations that come from the shapes of a part, and their order (R-CAM-009).
#include "table_job.h"

#include "core/carving/depths.h"

#include <chrono>

using namespace cam_work;

// trace: R-CAM-009.TC-1, C1, C2, C4, C5, V1
TEST(operations, the_router_table_gives_five_and_names_what_the_other_side_has) {
    RouterTable table;
    const auto start = std::chrono::steady_clock::now();
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), from_model()), "");
    RecordProperty("milliseconds", static_cast<int>(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count()));
    EXPECT_EQ(table.order(), "pocket; contour; drill; countersink; engrave; ");
    EXPECT_EQ(*table.job().setups[0].operations[1].settings.at("side").as<std::string>(), "inside");
    EXPECT_EQ(table.job().setups[0].operations[0].geometry.size(), 2U);
    const auto shown = table.paths();
    ASSERT_EQ(list(shown, "otherSide").size(), 1U);
    EXPECT_EQ(*list(shown, "otherSide")[0].as<std::string>(), "Extrude 4");
    EXPECT_EQ(*shown.member("missing")->as<double>(), 0);
    EXPECT_EQ(table.refused("add_model_operations", {{"setup", text("setup-1")}}), "Every shape that this side reaches has its operation already.");
}

// trace: R-CAM-009.C2, C4
TEST(operations, the_outline_waits_for_the_side_that_is_cut_last) {
    RouterTable table;
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), from_model()), "");
    table.good("add_setup", {{"job", text("job-1")}, {"flip", text("x")}});
    EXPECT_EQ(*table.paths(1).member("missing")->as<double>(), 2);
    table.good("add_model_operations", {{"setup", text("setup-2")}});
    EXPECT_EQ(table.order(1), "pocket; contour; ");
    EXPECT_EQ(*table.job().setups[1].operations[1].settings.at("side").as<std::string>(), "outside");
    EXPECT_EQ(table.order(), "pocket; contour; drill; countersink; engrave; ");
}

// trace: R-CAM-009.C1, C2
TEST(operations, a_board_that_is_cut_from_one_side_gets_its_outline_at_once) {
    Mill mill;
    ASSERT_EQ(mill.add_job(mill.board("Top", {0, 0, 0}, {20, 14, 0.75}), shapeoko(), from_model()), "");
    ASSERT_EQ(mill.job().setups[0].operations.size(), 1U);
    EXPECT_EQ(mill.job().setups[0].operations[0].type, "contour");
    EXPECT_EQ(mill.job().setups[0].operations[0].geometry.size(), 4U);
}

// trace: R-CAM-009.TC-2, C3
TEST(operations, an_order_that_frees_the_part_too_early_is_refused) {
    RouterTable table;
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), from_model()), "");
    table.good("add_operation", {{"setup", text("setup-1")}, {"type", text("contour")}, {"geometry", {json::Array{side_of("extrude-1", 1)}}}});
    table.good("add_operation", {{"setup", text("setup-1")}, {"type", text("pin_holes")}});
    const std::string order = "pin_holes; pocket; contour; drill; countersink; engrave; contour; ";
    ASSERT_EQ(table.order(), order);
    const auto outline = table.job().setups[0].operations.back().id;
    EXPECT_EQ(table.refused("move_operation", {{"operation", text(outline)}, {"to", num(1)}}),
              "The outline is cut last, while the blank still holds the part.");
    EXPECT_EQ(table.refused("move_operation", {{"operation", text(table.id_of("pocket"))}, {"to", num(0)}}),
              "Nothing can be cut before the pin holes. They hold the blank in place.");
    EXPECT_EQ(table.order(), order);
}

// trace: R-CAM-009.TC-3, C6, C7, C9
TEST(operations, they_follow_the_model_and_keep_their_bit_when_the_shape_is_gone) {
    RouterTable table;
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), from_model()), "");
    const auto pocket = table.id_of("pocket"), opening = table.id_of("contour");
    for (const auto &id : {pocket, opening})
        table.good("change_operation", {{"operation", text(id)}, {"tool", text("feeder")}, {"bit", cam::library_json(feeder())}, {"settings", {json::Object{{"feed", num(1200)}, {"depthPerPass", num(3)}}}}});
    const auto depth = [&](std::size_t place) { return *list(table.paths(), "operations").at(place).member("depth")->as<double>(); };
    EXPECT_NEAR(depth(0), 9.525, 1e-6);
    EXPECT_NEAR(depth(1), 19.55, 1e-6) << "with the 0.5 mm that the bit goes out below the blank";
    // The through cut ends 0.5 mm below the blank, which lies on the bed at the height of the bottom of the part.
    const auto shown_first = table.paths();
    double lowest = 1e9;
    for (const auto &line : list(list(shown_first, "operations").at(1), "cuts"))
        for (std::size_t i = 2; i < line.as<json::Array>()->size(); i += 3)
            lowest = std::min(lowest, *(*line.as<json::Array>())[i].as<double>());
    EXPECT_NEAR(lowest, -0.5, 1e-6);
    // One of the two slots of 3/8 in is made 6 mm deep: both belong to one step.
    params_fixtures::run(table, commands::make("edit_extrude", R"({"feature":"extrude-2","distance":6})"));
    EXPECT_NEAR(depth(0), 6, 1e-6);
    params_fixtures::run(table, commands::make("delete_feature", R"({"feature":"extrude-2"})"));
    const auto shown = table.paths();
    EXPECT_EQ(word(list(shown, "operations").at(0), "state"), "problem");
    EXPECT_NE(word(list(shown, "operations").at(0), "problem"), "");
    EXPECT_EQ(table.job().setups[0].operations[0].tool, "feeder");
    EXPECT_DOUBLE_EQ(*table.job().setups[0].operations[0].settings.at("feed").as<double>(), 1200);
    EXPECT_EQ(word(list(shown, "operations").at(1), "state"), "ready");
}

// trace: R-CAM-031.TC-6, C13
TEST(operations, a_relief_that_no_operation_cuts_is_named) {
    Mill mill;
    core::carving::Depths slope{.columns = 4, .rows = 4, .samples = {}, .across = 4, .down = 4};
    for (std::size_t i = 0; i < 16; ++i)
        slope.samples.push_back(static_cast<std::uint16_t>(i % 4 * 20'000));
    mill.board("Top", {0, 0, 0}, {20, 14, 0.75});
    mill.good("add_carved_relief", {{"depths", text(core::carving::kept_text(slope))}, {"width", num(60)}, {"depth", num(5)}, {"base", num(10)}});
    ASSERT_EQ(mill.add_job("carved_relief-1", shapeoko(), from_model()), "");
    for (const auto &one : mill.job().setups[0].operations)
        EXPECT_EQ(one.type, "contour") << "only the outline";
    const std::string said = "Relief 1 stays uncut: HackCAD has no cuts for reliefs yet.";
    const auto notes = cam_work::list(cam_work::list(mill.shown({shapeoko()}), "setups").at(0), "notes");
    ASSERT_EQ(notes.size(), 1U);
    EXPECT_EQ(*notes[0].as<std::string>(), said);

    Mill plain;
    ASSERT_EQ(plain.add_job(plain.board("Top", {0, 0, 0}, {20, 14, 0.75}), shapeoko(), from_model()), "");
    EXPECT_TRUE(cam_work::list(cam_work::list(plain.shown({shapeoko()}), "setups").at(0), "notes").empty());
}
