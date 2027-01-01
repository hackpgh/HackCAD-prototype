// A case around a board (R-ELEC-026) with openings for its ports (R-ELEC-027).
#include <cmath>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "core/electronics/enclosure.h"
#include "core/electronics/modules.h"
#include "../board_work.h"
#include "insert_work.h"
#include "plain_module.h"

namespace {

using namespace insert_work;
using board_work::list, board_work::number, board_work::text;
namespace electronics = core::electronics;

constexpr double NEAR = 1e-3;
const std::string BASE = "board_enclosure-1", LID = "board_enclosure_lid-1";
const std::string HOLES = R"("hole":"3.2 mm","across":"92 mm","along":"62 mm")";

std::string place_module(bool warm, double width, double length, double x, double y) {
    return R"({"file":)" + json::write(insert_work::text(recipes::plain_module(true, width, length, 2.2, 2, warm))) + "," + place(x, y, 0) + "}";
}

struct Cased : board_work::Boarded {
    std::string on = "reference_board-1";

    // A board of 100 x 70 x 1.6 in a place where its lower face is z = 0 and its middle x = y = 0.
    void board(const std::string &more = "," + HOLES, const std::string &size = R"("length":"100 mm","width":"70 mm")") {
        good(commands::make("add_reference_board", "{" + size + R"(,"above":"15 mm",)" + place(0, 0, 0) + more + "}"));
    }
    std::string enclose(const std::string &more = "") { return run(commands::make("add_board_enclosure", R"({"board":")" + on + "\"" + (more.empty() ? "" : "," + more) + "}")); }
    std::string change(const std::string &more) { return run(commands::make("edit_board_enclosure", R"({"feature":")" + BASE + "\"," + more + "}")); }
    electronics::Enclosure made() const {
        auto all = electronics::enclosure_of(model(), *core::attach::feature_of(model(), BASE));
        if (const auto *refusal = std::get_if<core::Refusal>(&all))
            throw std::runtime_error(refusal->reason);
        return std::get<electronics::Enclosure>(std::move(all));
    }
    // What the dialog is told, which must fit the schema.
    Value preview(const std::string &args) const {
        const auto asked = *json::parse(R"({"args":)" + args + "}");
        EXPECT_EQ(schema::check(asked, *schema::definition("query:board_enclosure_preview")).value_or(""), "") << args;
        for (const auto &[known, read] : core::apart_views())
            if (known == "board_enclosure_preview") {
                auto answer = read(model(), asked, [] { return false; });
                EXPECT_EQ(schema::check(answer, *schema::definition("view:board_enclosure_preview")).value_or(""), "") << json::write(answer);
                return answer;
            }
        throw std::runtime_error("no preview");
    }
    std::vector<double> size(const std::string &id) const {
        const auto box = measures(id);
        return {box.high.x - box.low.x, box.high.y - box.low.y, box.high.z - box.low.z};
    }
    // The height of the first material under the sky at a point; nothing when a line down meets none.
    std::optional<double> height(const std::string &id, double x, double y) const {
        const auto at = first_material(id, x, y, 200);
        return at ? std::optional(200 - *at) : std::nullopt;
    }
    // Where a line meets a body, as distances from its start.
    std::vector<double> through(const std::string &id, const kernel::Vec3 &from, const kernel::Vec3 &way) const {
        const auto met = kernel::crossings(shape(id), from, way);
        EXPECT_TRUE(met);
        return met ? *met : std::vector<double>{};
    }
    // Whether the wall is closed around a place in it, seen from outside.
    bool open(const std::string &id, const kernel::Vec3 &from, const kernel::Vec3 &way, double within) const {
        for (const double at : through(id, from, way))
            if (at > NEAR && at < within)
                return false;
        return true;
    }
};

std::string port(const std::string &name, const std::string &edge, double distance, double width, double height, double above = 1) {
    return R"({"name":")" + name + R"(","edge":")" + edge + R"(","distance":)" + std::to_string(distance) + R"(,"width":)" + std::to_string(width) + R"(,"height":)" +
           std::to_string(height) + R"(,"above":)" + std::to_string(above) + "}";
}

} // namespace

// R-ELEC-026 TC-1
TEST(enclosure, fits_the_board_with_its_clearance_and_wall) {
    Cased work;
    work.board();
    ASSERT_EQ(work.enclose(), "ok");
    const auto base = work.size(BASE);
    EXPECT_NEAR(base[0], 106, NEAR);
    EXPECT_NEAR(base[1], 76, NEAR);
    const auto all = work.made();
    EXPECT_NEAR(all.top() - all.floor(), 5 + 1.6 + 15 + 2, 1e-6);
    EXPECT_NEAR(*work.height(BASE, 0, 0), all.floor(), NEAR);               // the floor inside
    EXPECT_NEAR(*work.height(BASE, 52, 0), all.top(), NEAR);                // the wall
    EXPECT_NEAR(*work.height(LID, 0, 0), all.top() + 2, NEAR);
    EXPECT_NEAR(200 - work.through(LID, {0, 0, 200}, {0, 0, -1}).at(1), all.top(), NEAR);
    for (const double x : {-46.0, 46.0})
        for (const double y : {-31.0, 31.0}) {
            EXPECT_NEAR(*work.height(BASE, x + 2.8, y), 0, NEAR);            // a standoff under each hole
            EXPECT_LT(*work.height(BASE, x, y), -4);                         // open for the insert
            EXPECT_NEAR(*work.height(BASE, x + 1, y), *work.height(BASE, x - 1, y), NEAR);
        }
    for (const auto &id : {BASE, LID})
        EXPECT_EQ(eval::body_in(eval::plan_of(work.model()), id)->steps.front().references.at("process"), "print");
    EXPECT_EQ(work.step_name(), "Enclosure 1");
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(work.model().parts.size(), 1U);
}

TEST(enclosure, has_no_gap_around_a_mounting_plate) {
    Cased work;
    work.good(commands::make("insert_part", R"({"file":)" + json::write(insert_work::text(recipes::plain_module(true, 68, 60))) + "," + place(0, 0, 0) + "}"));
    work.good(commands::make("add_mounting_plate", R"({"modules":["library_part-1"]})"));
    const auto plate = work.size("mounting_plate-1");
    EXPECT_NEAR(plate[0], 74, NEAR);
    EXPECT_NEAR(plate[1], 66, NEAR);
    work.on = "mounting_plate-1";
    ASSERT_EQ(work.enclose(), "ok");
    EXPECT_NEAR(work.size(BASE)[0], 78, NEAR);
    EXPECT_NEAR(work.size(BASE)[1], 70, NEAR);
}

TEST(enclosure, rests_a_board_without_holes_on_its_corners) {
    Cased work;
    work.board("");
    ASSERT_EQ(work.enclose(), "ok");
    EXPECT_TRUE(work.made().corners());
    for (const double x : {-49.0, 49.0})
        for (const double y : {-34.0, 34.0})
            EXPECT_NEAR(*work.height(BASE, x, y), 0, NEAR);
    EXPECT_NEAR(*work.height(BASE, 40, 30), work.made().floor(), NEAR);
}

TEST(enclosure, raises_the_board_over_parts_below_it) {
    Cased work;
    work.board("," + HOLES + R"(,"below":"8 mm")");
    ASSERT_EQ(work.enclose(), "ok");
    EXPECT_NEAR(work.made().standoff, 8, 1e-6);
    EXPECT_NEAR(*work.height(BASE, 0, 0), -8, NEAR);
}

// R-ELEC-026 TC-2
TEST(enclosure, takes_the_gap_of_its_lid_from_the_printer) {
    Cased work;
    work.board();
    ASSERT_EQ(work.enclose(), "ok");
    const auto gap = [&] {
        const double z = work.made().top() - 1.7; // beside the lip, below its ridge
        const auto wall = work.through(BASE, {30, 60, z}, {0, -1, 0}), lip = work.through(LID, {30, 60, z}, {0, -1, 0});
        return lip.at(0) - wall.at(1);
    };
    EXPECT_NEAR(gap(), 0.2, NEAR);
    work.good(commands::make("set_printer", R"({"printer":{"id":"loose","name":"Loose","values":{"nozzle":0.4,"slip":0.3}}})"));
    EXPECT_NEAR(gap(), 0.3, NEAR);
}

TEST(enclosure, snaps_with_ridges_that_fit_their_grooves) {
    Cased work;
    work.board();
    ASSERT_EQ(work.enclose(), "ok");
    const double z = work.made().top() - electronics::LIP_DEEP / 2;
    const auto wall = work.through(BASE, {0, 60, z}, {0, -1, 0}), lip = work.through(LID, {0, 60, z}, {0, -1, 0});
    EXPECT_NEAR(60 - wall.at(0), 38, NEAR);  // the groove does not go through
    EXPECT_GT(60 - lip.at(0), 36.3);         // the ridge reaches into the wall, which begins at 36
    EXPECT_GT(60 - wall.at(1), 60 - lip.at(0)); // and does not touch it
    EXPECT_EQ(work.change(R"("lid":"screws")"), "ok");
    EXPECT_GT(work.size(BASE)[0], 106);    // posts for the screws stand outside the corners
    EXPECT_NEAR(work.size(LID)[0], work.size(BASE)[0], NEAR);
}

TEST(enclosure, has_a_grille_and_four_holes_for_a_fan) {
    Cased work;
    work.board();
    ASSERT_EQ(work.enclose(R"("fan":40)"), "ok");
    for (const double x : {-16.0, 16.0})
        for (const double y : {-16.0, 16.0}) {
            EXPECT_FALSE(work.height(LID, x, y));
            EXPECT_TRUE(work.height(LID, x + (x > 0 ? 3 : -3), y));
        }
    EXPECT_FALSE(work.height(LID, 0, 0));
    EXPECT_TRUE(work.height(LID, 0, 2)); // the bar beside the slot
    EXPECT_EQ(work.change(R"("fan":30)"), "ok");
    EXPECT_FALSE(work.height(LID, 12, 12));
    EXPECT_TRUE(work.height(LID, 16, 16));
}

TEST(enclosure, refuses_a_wall_that_the_printer_cannot_make) {
    Cased work;
    work.board();
    EXPECT_EQ(work.enclose(R"("wall":"0.6 mm")"), "Your printer needs at least 0.8 mm.");
    EXPECT_EQ(work.model().parts.size(), 1U);
    ASSERT_EQ(work.enclose(), "ok");
    EXPECT_EQ(work.change(R"("wall":"0.6 mm")"), "Your printer needs at least 0.8 mm.");
}

TEST(enclosure, refuses_screws_and_fans_that_do_not_fit) {
    Cased work;
    work.board(R"(,"hole":"2.2 mm","across":"40 mm","along":"20 mm")", R"("length":"50 mm","width":"30 mm")");
    EXPECT_NE(work.enclose(R"("size":"M3")").find("M3"), std::string::npos);
    EXPECT_EQ(work.enclose(R"("fan":40)"), "The lid is too small for a 40 mm fan.");
    EXPECT_EQ(work.enclose(R"("fan":30)"), "ok");
}

// R-ELEC-026 TC-3
TEST(enclosure, follows_a_board_that_changes) {
    Cased work;
    work.board();
    ASSERT_EQ(work.enclose(), "ok");
    work.good(commands::make("edit_reference_board", R"({"feature":"reference_board-1","length":"110 mm","across":"102 mm"})"));
    EXPECT_NEAR(work.size(BASE)[0], 116, NEAR);
    EXPECT_NEAR(work.size(LID)[0], 116, NEAR);
    EXPECT_LT(*work.height(BASE, 51, 31), -4);
    EXPECT_NEAR(*work.height(BASE, 51 - 2.8, 31), 0, NEAR);
}

TEST(enclosure, goes_around_a_board_that_is_drawn_here) {
    Cased work;
    work.good(commands::make("add_layout", R"({"type":"milled","width":80,"height":60})"));
    work.on = "board-1";
    ASSERT_EQ(work.enclose(), "ok");
    EXPECT_NEAR(work.size(BASE)[0], 86, NEAR);
    EXPECT_NEAR(work.size(BASE)[1], 66, NEAR);
}

TEST(enclosure, is_deleted_with_its_lid_in_one_step) {
    Cased work;
    work.board();
    ASSERT_EQ(work.enclose(), "ok");
    work.good(commands::make("delete_feature", R"({"feature":")" + BASE + "\"}"));
    EXPECT_EQ(core::attach::feature_of(work.model(), LID), nullptr);
}

TEST(enclosure, says_so_when_its_board_is_gone) {
    Cased work;
    work.board();
    ASSERT_EQ(work.enclose(), "ok");
    work.good(commands::make("delete_feature", R"({"feature":"reference_board-1"})"));
    EXPECT_FALSE(work.body(BASE).up_to_date);
    EXPECT_EQ(work.body(LID).steps.front().because, "Enclosure 1"); // said once, where its settings are
}

// R-ELEC-027 TC-1
TEST(enclosure, opens_its_wall_for_a_port) {
    Cased work;
    const auto with = [](double distance) { return "," + HOLES + R"(,"ports":[)" + port("USB-C", "left", distance, 9, 3.2) + "]"; };
    work.board(with(20));
    ASSERT_EQ(work.enclose(), "ok");
    const double up = 1.6 + 1 + 1.6;
    const auto opened = [&](double y, double z) { return work.open(BASE, {-60, y, z}, {1, 0, 0}, 12); };
    const auto size_is = [&](double y) {
        EXPECT_TRUE(opened(y, up));
        for (const double side : {-1.0, 1.0}) {
            EXPECT_TRUE(opened(y + side * 5.45, up));
            EXPECT_FALSE(opened(y + side * 5.55, up));
            EXPECT_TRUE(opened(y, up + side * 2.55));
            EXPECT_FALSE(opened(y, up + side * 2.65));
        }
    };
    size_is(-15);
    work.good(commands::make("edit_reference_board", R"({"feature":"reference_board-1","ports":[)" + port("USB-C", "left", 25, 9, 3.2) + "]}"));
    size_is(-10);
    const auto id = work.made().carrier.ports.front().id;
    EXPECT_EQ(work.change(R"("off":[")" + id + "\"]"), "ok");
    EXPECT_FALSE(opened(-10, up));
}

TEST(enclosure, lists_a_port_far_from_the_wall_without_an_opening) {
    Cased work;
    work.board("," + HOLES + R"(,"ports":[)" + port("USB-C", "left", 20, 9, 3.2) + "]");
    ASSERT_EQ(work.enclose(R"("clearance":"6 mm")"), "ok");
    EXPECT_FALSE(work.open(BASE, {-70, -15, 4.2}, {1, 0, 0}, 20));
    const auto shown = work.preview(R"({"feature":")" + BASE + "\"}");
    const auto row = list(shown, "ports").front();
    EXPECT_EQ(text(row, "state"), "far");
    EXPECT_NEAR(number(row, "gap"), 6, 1e-6);
}

// R-ELEC-027 TC-2
TEST(enclosure, cuts_a_finger_notch_for_a_card) {
    Cased work;
    work.board("," + HOLES + R"(,"ports":[)" + port("microSD", "left", 20, 11, 1.8) + "]");
    ASSERT_EQ(work.enclose(R"("notches":["reference_board-1/microSD"])"), "ok");
    const double y = -15, up = 1.6 + 1 + 0.9;
    const auto opened = [&](double along, double z) { return work.open(BASE, {-60, along, z}, {1, 0, 0}, 9.5); };
    EXPECT_TRUE(opened(y, up + 5.9));
    EXPECT_FALSE(opened(y, up + 6.1));
    for (const double side : {-1.0, 1.0}) {
        EXPECT_TRUE(opened(y + side * 4, up + 4.3));
        EXPECT_FALSE(opened(y + side * 4, up + 4.6));
        EXPECT_FALSE(opened(y + side * 6.6, up + 0.1));
    }
    EXPECT_FALSE(opened(y, up - 2.5)) << "only on the side away from the board";
    EXPECT_EQ(work.change(R"("notches":[])"), "ok");
    EXPECT_FALSE(opened(y, up + 4));
}

TEST(enclosure, knows_a_card_socket_of_the_library) {
    Cased work;
    work.good(commands::make("insert_part", R"({"file":)" + json::write(insert_work::text(builtin("fluidnc-4-axes").text)) + "," + place(0, 0, 0) + "}"));
    work.on = "library_part-1";
    ASSERT_EQ(work.enclose(), "ok");
    for (const auto &one : work.made().carrier.ports)
        EXPECT_EQ(one.card, one.name == "micro SD") << one.name;
}

TEST(enclosure, has_slots_over_the_warm_parts_only) {
    Cased work;
    work.good(commands::make("insert_part", place_module(true, 20, 15, -30, 0)));
    work.good(commands::make("insert_part", place_module(true, 20, 15, 30, 0)));
    work.good(commands::make("insert_part", place_module(false, 20, 15, 0, 0)));
    work.good(commands::make("add_mounting_plate", R"({"modules":["library_part-1","library_part-2","library_part-3"]})"));
    work.on = "mounting_plate-1";
    ASSERT_EQ(work.enclose(), "ok");
    const auto slots = [&](double x) {
        int found = 0;
        bool was = true;
        for (double at = x - 12; at <= x + 12; at += 0.25) {
            const bool solid = work.height(LID, at, 0).has_value();
            found += was && !solid;
            was = solid;
        }
        return found;
    };
    EXPECT_EQ(slots(-30), 5); // 20 mm with a slot of 2 mm every 4 mm
    EXPECT_EQ(slots(30), 5);
    EXPECT_EQ(slots(0), 0);
    EXPECT_FALSE(work.height(LID, -30, 6));
    EXPECT_TRUE(work.height(LID, -30, 8)) << "not beyond the part";
    const auto shown = work.preview(R"({"feature":")" + BASE + "\"}");
    ASSERT_EQ(list(shown, "warm").size(), 1U);
    EXPECT_EQ(number(list(shown, "warm").front(), "count"), 2);
    EXPECT_EQ(work.change(R"("vents":false)"), "ok");
    EXPECT_EQ(slots(-30) + slots(30), 0);
}

TEST(enclosure, tells_the_dialog_what_there_is_to_choose) {
    Cased work;
    work.board();
    EXPECT_EQ(list(work.preview("{}"), "boards").size(), 1U);
    const auto shown = work.preview(R"({"board":"reference_board-1","fan":40})");
    EXPECT_NEAR(number(shown, "inside"), 23.6, 1e-6);
    EXPECT_FALSE(list(shown, "lid").empty());
    EXPECT_EQ(work.model().parts.size(), 1U);
    EXPECT_EQ(text(work.preview(R"({"board":"reference_board-1","wall":"0.6 mm"})"), "problem"), "Your printer needs at least 0.8 mm.");
}
