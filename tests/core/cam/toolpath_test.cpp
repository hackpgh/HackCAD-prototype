// The paths of the operations of a job: read off the body as it is now, with the bit of the job, and refused where they would do harm.
#include "core/cam/toolpath.h"
#include "core/cam/cam.h"
#include "core/cam/choice.h"
#include "core/kernel/history.h"
#include "core/kernel/splits.h"
#include "table_job.h"

#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <functional>
#include <thread>

using namespace cam_work;

namespace {

/** A bit in mm that cuts at its middle and knows its feed in softwood. */
cam::Bit flat(double diameter, double reach = 25) {
    auto result = feeder();
    result.diameter = result.shank = diameter;
    result.cutting_length = result.reach = reach;
    result.centre_cutting = true;
    return result;
}

json::Object with_bit(const std::string &operation, const cam::Bit &bit, json::Object settings) {
    return {{"operation", text(operation)}, {"tool", text("feeder")}, {"bit", cam::library_json(bit)}, {"settings", {std::move(settings)}}};
}

json::Object cutting(json::Object more = {}) {
    more.merge(json::Object{{"feed", num(1200)}, {"plungeFeed", num(300)}, {"depthPerPass", num(3)}});
    return more;
}

json::Value tabs(double count, double width, double height) { return {json::Object{{"count", num(count)}, {"width", num(width)}, {"height", num(height)}}}; }

/** A sheet, or a disc of it, with one operation. */
struct OneCut : Mill {
    std::string operation;

    std::string start(const std::string &body, const std::string &type, json::Value geometry, const cam::Bit &bit, json::Object settings = cutting()) {
        EXPECT_EQ(add_job(body), "");
        good("add_operation", {{"setup", text("setup-1")}, {"type", text(type)}, {"geometry", {json::Array{std::move(geometry)}}}});
        operation = job().setups[0].operations.back().id;
        return refused("change_operation", with_bit(operation, bit, std::move(settings)));
    }
    json::Value path() const {
        const auto read_now = read("toolpaths", {json::Object{}});
        return cam_work::list(cam_work::list(cam_work::list(read_now, "jobs").at(0), "setups").at(0), "operations").at(0);
    }
    std::string set(const char *name, json::Value value) { return refused("change_operation", {{"operation", text(operation)}, {"settings", {json::Object{{name, std::move(value)}}}}}); }
};

/** Makes the first slot of the table a rectangle that keeps its shape when it gets another width, as one that a member draws. */
void hold_slot(RouterTable &table) {
    const auto rule = [&](const std::string &type, const std::string &items) {
        params_fixtures::run(table, commands::make("add_rule", R"({"feature":"sketch-2","type":")" + type + R"(","items":[)" + items + "]}"));
    };
    for (int i = 1; i <= 4; ++i) {
        const auto line = "line-" + std::to_string(i);
        rule("coincident", drawings::ref(line, "end") + "," + drawings::ref("line-" + std::to_string(i % 4 + 1), "start"));
        rule(i % 2 ? "horizontal" : "vertical", drawings::ref(line));
    }
}

/** Whether a point is in one of the pieces of a section. */
bool is_inside(const std::vector<kernel::Loop> &loops, double x, double y) {
    bool inside = false;
    for (const auto &loop : loops)
        for (std::size_t i = 0; i < loop.points.size(); ++i) {
            const auto &a = loop.points[i], &b = loop.points[(i + 1) % loop.points.size()];
            if ((a.y > y) != (b.y > y) && x < a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y))
                inside = !inside;
        }
    return inside;
}

/** The points of the lines that cut in an operation of the view. */
void each_point(const json::Value &operation, const std::function<void(double, double, double)> &see) {
    for (const auto &line : list(operation, "cuts")) {
        const auto &numbers = *line.as<json::Array>();
        for (std::size_t i = 0; i + 2 < numbers.size(); i += 3)
            see(*numbers[i].as<double>(), *numbers[i + 1].as<double>(), *numbers[i + 2].as<double>());
    }
}

} // namespace

// trace: R-CAM-010.C1, R-CAM-011.C1, A-CAM-1.K3
TEST(toolpaths, in_the_router_table_no_point_of_a_path_is_nearer_to_the_part_than_the_bit_is_wide) {
    RouterTable table;
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), from_model()), "");
    table.good("add_operation", {{"setup", text("setup-1")}, {"type", text("contour")}, {"geometry", {json::Array{side_of("extrude-1", 1), side_of("extrude-1", 2), side_of("extrude-1", 3), side_of("extrude-1", 4)}}}});
    const auto shape = core::attach::bodies_of(*table.document().snapshot())("extrude-1")->shape();
    // The body is the same at all heights below the recess and the slots, and at all above them.
    constexpr std::array HEIGHTS{4.0, 14.0};
    const std::array sections{*kernel::section(shape, {{0, 0, HEIGHTS[0]}, {1, 0, 0}, {0, 0, 1}}), *kernel::section(shape, {{0, 0, HEIGHTS[1]}, {1, 0, 0}, {0, 0, 1}})};
    const auto bit = flat(6.35);
    std::size_t points = 0;
    for (const auto &one : table.job().setups[0].operations)
        if (cam::has_toolpath(one.type))
            table.good("change_operation", with_bit(one.id, bit, cutting()));
    const auto shown = table.paths();
    for (const auto &one : list(shown, "operations")) {
        if (word(one, "state") == "needs_bit" || word(one, "state") == "not_built")
            continue;
        ASSERT_EQ(word(one, "problem"), "");
        EXPECT_FALSE(list(one, "cuts").empty());
        each_point(one, [&](double x, double y, double z) {
            for (std::size_t half = z < 9.525 - 1e-3 ? 0 : 1; half < 2; ++half) {
                ++points;
                ASSERT_FALSE(is_inside(sections.at(half), x, y)) << word(one, "id") << " at " << x << ", " << y << ", " << z;
                // To the shape itself: the lines of a section cut the corners of a round wall short. No floor is this close to the two heights.
                ASSERT_GT(*kernel::distance_to(shape, {x, y, HEIGHTS.at(half)}), bit.diameter / 2 - 0.01) << word(one, "id") << " at " << x << ", " << y << ", " << z;
            }
        });
    }
    EXPECT_GT(points, 1000U);
}

// trace: R-CAM-010.TC-5, C2, C3
TEST(toolpaths, settings_that_no_bit_takes_are_refused_with_what_is_allowed) {
    RouterTable table;
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), from_model()), "");
    const auto pocket = table.id_of("pocket");
    table.good("change_operation", with_bit(pocket, flat(6.35, 10), cutting()));
    for (const double stepover : {0.0, 120.0})
        EXPECT_EQ(table.refused("change_operation", {{"operation", text(pocket)}, {"settings", {json::Object{{"stepover", num(stepover)}}}}}),
                  "The stepover must be from 5 % to 90 % of the width of the bit.");
    const auto deep = table.refused("change_operation", {{"operation", text(pocket)}, {"settings", {json::Object{{"depthPerPass", num(12)}}}}});
    EXPECT_NE(deep, "");
    EXPECT_NE(deep.find("in"), std::string::npos) << deep;
    RecordProperty("too_deep", deep);
    EXPECT_FALSE(table.job().setups[0].operations[0].settings.contains("stepover"));
}

// trace: R-CAM-011.TC-2, C4, C5
TEST(toolpaths, a_part_without_tabs_is_warned_of_and_stays_so) {
    OneCut mill;
    ASSERT_EQ(mill.start(mill.board("Top", {0, 0, 0}, {20, 14, 0.75}), "contour", side_of("extrude-1", 1), flat(6.35)), "");
    EXPECT_EQ(*mill.path().member("tabs")->as<double>(), 4);
    EXPECT_TRUE(list(mill.path(), "warnings").empty());
    ASSERT_EQ(mill.set("tabs", tabs(0, 6, 2)), "");
    const auto path = mill.path();
    ASSERT_EQ(list(path, "warnings").size(), 1U);
    EXPECT_EQ(*list(path, "warnings")[0].as<std::string>(), "Without tabs the part comes loose at the end of the cut. The bit can catch it and throw it.");
    EXPECT_EQ(word(path, "state"), "ready");
}

// trace: R-CAM-011.TC-3, C6
TEST(toolpaths, tabs_that_cannot_be_there_are_refused) {
    OneCut mill;
    params_fixtures::run(mill, commands::make("set_units", R"({"units":"mm"})"));
    params_fixtures::run(mill, commands::part("Coin"));
    params_fixtures::run(mill, commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" + drawings::circle("circle-1", 0, 0, 20) + R"(],"constraints":[]})"));
    params_fixtures::run(mill, commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":3})"));
    const json::Value wall{json::Object{{"face", {json::Object{{"feature", text("extrude-1")}, {"path", text("extrude-1/circle-1/side")}}}}}};
    ASSERT_EQ(mill.start("extrude-1", "contour", wall, flat(6)), "");
    EXPECT_EQ(mill.set("tabs", tabs(4, 6, 4)), "The tabs are as high as the blank, 3 mm. Make them lower.");
    EXPECT_EQ(mill.set("tabs", tabs(12, 15, 1)), "12 tabs of 15 mm do not fit along this outline. Use fewer or narrower ones.");
    EXPECT_EQ(mill.set("tabs", tabs(3, 5, 1)), "");
    EXPECT_EQ(*mill.path().member("tabs")->as<double>(), 3);
}

// trace: R-CAM-010.C7, R-CAM-010.C8
TEST(toolpaths, a_step_along_the_edge_that_is_narrower_than_the_bit_is_cut_from_beside_the_part) {
    OneCut mill;
    const auto board = mill.board("Top", {0, 0, 0}, {20, 14, 0.75});
    std::string lines;
    const std::array<std::array<double, 2>, 4> corners{{{-5, -5}, {3, -5}, {3, 400}, {-5, 400}}};
    for (std::size_t i = 0; i < 4; ++i)
        lines += (i ? "," : "") + std::string(R"({"id":"line-)") + std::to_string(i + 1) + R"(","kind":"line","start":)" + drawings::at(corners[i][0], corners[i][1]) + R"(,"end":)" +
                 drawings::at(corners[(i + 1) % 4][0], corners[(i + 1) % 4][1]) + "}";
    params_fixtures::run(mill, commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":19.05},"entities":[)" + lines + R"(],"constraints":[]})"));
    params_fixtures::run(mill, commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":["line-1+line-2+line-3+line-4"],"distance":5,"operation":"cut","reverse":true,"body":")" + board + "\"}"));
    const json::Value floor{json::Object{{"face", {json::Object{{"feature", text(board)}, {"path", text("extrude-2/region(line-1,line-2,line-3,line-4)/end")}}}}}};
    ASSERT_EQ(mill.start(board, "pocket", floor, flat(6.35)), "");
    const auto path = mill.path();
    EXPECT_EQ(word(path, "problem"), "");
    EXPECT_EQ(word(path, "cannotReach"), "");
    double right = -1e9;
    each_point(path, [&](double x, double y, double) { right = y > 0 && y < 14 * INCH ? std::max(right, x) : right; });
    EXPECT_NEAR(right, 3 - 3.175, 0.021);
}

// trace: R-CAM-012.TC-1, TC-2, TC-4, C1, C2, C6, C7
TEST(toolpaths, only_what_changed_is_worked_out_again_and_soon) {
    RouterTable table;
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), from_model()), "");
    hold_slot(table);
    for (const auto &id : {table.id_of("pocket"), table.id_of("contour")})
        table.good("change_operation", with_bit(id, flat(6.35), cutting()));
    const auto store = [] { return cam::paths().made(); };
    const auto state = [&](std::size_t place) { return word(list(table.paths(), "operations").at(place), "state"); };
    ASSERT_EQ(state(0), "ready");
    const int made = store();
    table.paths();
    EXPECT_EQ(store(), made) << "nothing changed";

    params_fixtures::run(table, commands::make("change_rule", R"({"feature":"sketch-2","rule":"slot","value":20.05})"));
    const auto start = std::chrono::steady_clock::now();
    ASSERT_EQ(state(0), "ready");
    const auto took = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    RecordProperty("milliseconds", static_cast<int>(took * 1000));
    EXPECT_LT(took, 2);
    EXPECT_EQ(store(), made + 1) << "the other slot and the opening are as they were";

    // A slot narrower than the bit has no path, and the earlier one is not shown in its place.
    params_fixtures::run(table, commands::make("change_rule", R"({"feature":"sketch-2","rule":"slot","value":5})"));
    const auto shown = table.paths();
    const auto &pocket = list(shown, "operations").at(0);
    EXPECT_EQ(word(pocket, "state"), "problem");
    EXPECT_EQ(word(pocket, "problem"), "No safe path. The widest place here is 0.197 in and this bit is 1/4 in. Use a smaller bit.");
    EXPECT_TRUE(list(pocket, "cuts").empty());
    EXPECT_TRUE(list(pocket, "above").empty());
    const auto all = table.read("toolpaths", {json::Object{}});
    EXPECT_NE(word(list(all, "jobs").at(0), "refusal").find("Pocket"), std::string::npos);
}

// trace: R-CAM-012.TC-3, C3, C4, V1
TEST(toolpaths, only_the_path_of_the_last_change_comes_out_when_an_earlier_calculation_is_held_up) {
    RouterTable table;
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), from_model()), "");
    const auto pocket = table.id_of("pocket");
    const auto type_depth = [&](double depth) { table.good("change_operation", with_bit(pocket, flat(6.35), cutting({{"depth", num(depth)}}))); };
    type_depth(4);
    const auto before = table.document().snapshot();
    std::atomic<bool> begun = false, given_up = false;
    json::Value first;
    std::thread slow([&] {
        first = cam::toolpaths(*before, {json::Object{}}, [&] {
            if (!begun.exchange(true))
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            return given_up.load();
        });
    });
    while (!begun)
        std::this_thread::yield();
    type_depth(6);
    given_up = true; // what the window does with a calculation when something changes
    const auto second = table.paths();
    slow.join();
    EXPECT_TRUE(first.member("stopped"));
    EXPECT_FALSE(first.member("jobs")) << "nothing of a calculation that was given up is there to be shown";
    EXPECT_NEAR(*list(second, "operations").at(0).member("depth")->as<double>(), 6, 1e-9);
}

// trace: R-CAM-006.C1, SCR-CAM-02.E2, SCR-CAM-02.E7
TEST(toolpaths, a_cut_that_is_not_added_yet_is_measured_as_well) {
    RouterTable table;
    ASSERT_EQ(table.add_job("extrude-1", shapeoko()), "");
    const auto measured = [&](const char *type, json::Value geometry) {
        const auto choice = table.read("bit_choice", {json::Object{{"setup", text("setup-1")}, {"type", text(type)}, {"geometry", {json::Array{std::move(geometry)}}}}});
        const auto *found = choice.member("measured");
        return found ? *found : json::Value{};
    };
    const auto number = [](const json::Value &value, const char *name) { return *value.member(name)->as<double>(); };
    const json::Value slot{json::Object{{"face", {json::Object{{"feature", text("extrude-1")}, {"path", text("extrude-2/region(line-1,line-2,line-3,line-4)/end")}}}}}};
    const auto pocket = measured("pocket", slot);
    EXPECT_EQ(word(pocket, "problem"), "");
    EXPECT_NEAR(number(pocket, "narrowest"), 19.05, 0.01);
    EXPECT_NEAR(number(pocket, "depth"), 9.525, 0.001);
    EXPECT_FALSE(pocket.member("side"));
    const auto outline = measured("contour", side_of("extrude-1", 1));
    EXPECT_EQ(word(outline, "side"), "outside");
    EXPECT_EQ(number(*outline.member("tabs"), "count"), 4);
    EXPECT_EQ(word(measured("pocket", side_of("extrude-1", 1)), "problem"), "A pocket needs a flat floor that lies level on the machine.");
}
