// The corners that the Corners panel set keep their names while a parameter changes the size of the outline, so that a body made
// from it follows: R-SKT-034 TC-6 to TC-8 (#455).
#include "core/bodies.h"
#include "core/files.h"
#include "core/kernel/kernel.h"
#include "core/model.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <numbers>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "params_fixtures.h"
#include "sketch_fixtures.h"

using namespace core;
using fixtures::rule;
using fixtures::start;
using fixtures::whole;
using sketch::Sketch;

namespace {

constexpr double ROUNDS = 4 - std::numbers::pi; // what rounds of 1 mm at four corners take of an area

// A rectangle of w x h mm, drawn with a corner at the origin, its corners set, and 10 mm extruded from it.
struct Plate : commands::Work {
    explicit Plate(const std::vector<std::string> &corners) {
        good(commands::part("Plate"));
        good(params_fixtures::add("w", "100"));
        good(params_fixtures::add("h", "60"));
        auto drawn = fixtures::rectangle(0, 0, 100, 60);
        fixtures::hold(drawn, start("line-1")); // c-9
        rule(drawn, "length", {whole("line-1")}, 100);
        rule(drawn, "length", {whole("line-2")}, 60);
        const json::Value shapes{sketch::to_json(drawn)};
        good(commands::make("add_sketch", R"({"part":"part-1","entities":)" + json::write(*shapes.member("entities")) + R"(,"constraints":)" +
                                              json::write(*shapes.member("constraints")) + "}"));
        good(commands::make("change_rule", R"({"feature":"sketch-1","rule":"c-10","value":"=w"})"));
        good(commands::make("change_rule", R"({"feature":"sketch-1","rule":"c-11","value":"=h"})"));
        for (const auto &more : corners)
            set(more);
        good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":[")" + sketch::regions(sketch()).list.at(0).name +
                                               R"("],"distance":10})"));
    }
    void set(const std::string &more) { good(commands::make("set_corners", R"({"feature":"sketch-1","entity":"line-1",)" + more + "}")); }
    // Gives a parameter, the first or the second, another size.
    void size(const char *parameter, const std::string &formula) { good(params_fixtures::edit(parameter, formula)); }
    Sketch sketch() const { return std::get<Sketch>(sketch::from_json(model().parts[0]->features[0]->params)); }
    std::string region() const { return sketch::regions(sketch()).list.at(0).name; }
    // The piece and the construction arc of every corner, in the order of the panel, by the point of the corner.
    std::vector<std::string> pieces() const {
        std::vector<std::string> out;
        const auto now = sketch();
        for (const auto &corner : now.corners.at(0).corners)
            out.push_back(corner.point + " " + corner.piece + " " + corner.help);
        return out;
    }
    std::string why() const {
        const auto made = core::shape(model(), "extrude-1");
        return !made ? "no body" : *made ? "" : made->failure().reason;
    }
    void expect_volume(double area) const {
        ASSERT_EQ(why(), "");
        EXPECT_NEAR(kernel::volume_and_box(**core::shape(model(), "extrude-1"))->volume, area * 10, 1e-3);
    }
};

// The same as another width and height are set by the parameters, undone, done again, and saved and opened.
void follows(Plate &plate, double cut) {
    const auto names = plate.pieces();
    const auto region = plate.region();
    const auto stands = [&](double width, double height, const char *when) {
        SCOPED_TRACE(when);
        EXPECT_EQ(plate.pieces(), names);
        EXPECT_EQ(plate.region(), region);
        plate.expect_volume(width * height - cut);
    };
    stands(100, 60, "as drawn");
    plate.size("parameter-1", "140");
    stands(140, 60, "wider");
    plate.size("parameter-2", "45");
    stands(140, 45, "lower");
    EXPECT_TRUE(plate.document.undo());
    EXPECT_TRUE(plate.document.undo());
    stands(100, 60, "undone");
    EXPECT_TRUE(plate.document.redo());
    EXPECT_TRUE(plate.document.redo());
    stands(140, 45, "done again");

    const auto opened = core::read(core::write(plate.model()));
    ASSERT_TRUE(std::holds_alternative<Model>(opened));
    core::Document again{std::get<Model>(opened), core::builtin_commands()};
    params_fixtures::run(again, params_fixtures::edit("parameter-1", "80"));
    const auto now = std::get<Sketch>(sketch::from_json(again.snapshot()->parts[0]->features[0]->params));
    EXPECT_EQ(sketch::regions(now).list.at(0).name, region);
    const auto made = core::shape(*again.snapshot(), "extrude-1");
    ASSERT_TRUE(made && *made) << (made ? made->failure().reason : "no body");
    EXPECT_NEAR(kernel::volume_and_box(**made)->volume, (80 * 45 - cut) * 10, 1e-3);
}

} // namespace

// R-SKT-034 TC-6
TEST(sketch_corners_kept, a_body_with_rounded_corners_follows_a_parameter) {
    Plate plate({R"("preset":"all","value":8)"});
    follows(plate, ROUNDS * 64);
}

TEST(sketch_corners_kept, a_body_with_chamfered_corners_follows_a_parameter) {
    Plate plate({R"("preset":"all","value":8)", R"("group":"A","finish":"chamfer")"});
    follows(plate, 2 * 64);
}

// The pieces get numbers of one and of two digits, and each corner has to keep its own.
TEST(sketch_corners_kept, every_corner_keeps_its_own) {
    Plate plate({R"("preset":"all","value":5)", R"("group":"A","finish":"chamfer")", R"("preset":"top_bottom")", R"("group":"A","finish":"round")",
                 R"("group":"B","value":"=w/20")"});
    const auto names = plate.pieces();
    plate.size("parameter-1", "120"); // the chamfers grow from 5 to 6 as well
    EXPECT_EQ(plate.pieces(), names);
    plate.expect_volume(120 * 60 - ROUNDS * 25 / 2 - 36);
    plate.set(R"("group":"A","value":9)"); // the panel itself leaves them their names too
    EXPECT_EQ(plate.pieces(), names);
    plate.expect_volume(120 * 60 - ROUNDS * 81 / 2 - 36);
    for (const auto *width : {"60", "150", "20"}) {
        plate.size("parameter-1", width);
        EXPECT_EQ(plate.pieces(), names) << width;
        EXPECT_EQ(plate.why(), "") << width;
    }
}

// R-SKT-034 TC-7, R-SKT-036 C5
TEST(sketch_corners_kept, a_body_comes_back_when_the_corners_fit_again) {
    for (const auto *finish : {"round", "chamfer"}) {
        SCOPED_TRACE(finish);
        Plate plate({R"("preset":"all","value":20)", std::string(R"("group":"A","finish":")") + finish + "\""});
        const double cut = finish == std::string("round") ? ROUNDS * 400 : 800;
        const auto names = plate.pieces();
        plate.expect_volume(6000 - cut);
        plate.size("parameter-2", "30"); // the left and right sides have no room for two times 20 mm
        EXPECT_EQ(plate.pieces(), names);
        EXPECT_EQ(plate.sketch().corners.at(0).groups.at(0).largest.value_or(0), 15);
        // Two sides are wholly taken, so the outline is another one, and the body says what to do.
        EXPECT_NE(plate.why().find("Its corners are larger than fits: make them smaller, or the sketch larger."), std::string::npos) << plate.why();
        plate.size("parameter-2", "60");
        EXPECT_EQ(plate.pieces(), names);
        plate.expect_volume(6000 - cut);
        EXPECT_TRUE(plate.document.undo());
        EXPECT_TRUE(plate.document.undo());
        plate.expect_volume(6000 - cut);
    }
}

// The dimensions stay, and the outline follows them whichever size comes after which.
TEST(sketch_corners_kept, the_outline_follows_any_size) {
    for (const auto *finish : {"round", "chamfer"}) {
        SCOPED_TRACE(finish);
        Plate plate({R"("preset":"all","value":8)", std::string(R"("group":"A","finish":")") + finish + "\""});
        const double cut = finish == std::string("round") ? ROUNDS * 64 : 128;
        const auto names = plate.pieces();
        const auto rules = plate.sketch().constraints.size();
        for (const int width : {300, 17, 1000, 20, 101, 100, 99, 40}) {
            SCOPED_TRACE(width);
            plate.size("parameter-1", std::to_string(width));
            EXPECT_EQ(plate.pieces(), names);
            EXPECT_EQ(plate.sketch().constraints.size(), rules);
            plate.expect_volume(width * 60 - cut);
        }
    }
}

// A hole on the centre of a rounded corner stays there, as the rule that holds it still finds the arc.
TEST(sketch_corners_kept, a_hole_on_a_rounded_corner_stays_on_it) {
    Plate plate({R"("preset":"all","value":8)"});
    const auto arc = plate.sketch().corners.at(0).corners.at(0).piece;
    plate.good(commands::make("draw_shape", R"({"feature":"sketch-1","automatic":false,"shape":"circle","points":[[20,20],[22,20]]})"));
    const auto hole = plate.sketch().entities.back().id;
    plate.good(commands::make("add_rule", R"({"feature":"sketch-1","type":"concentric","items":[{"entity":")" + hole + R"("},{"entity":")" + arc + R"("}]})"));
    const auto rules = plate.sketch().constraints.size();
    for (const auto *width : {"140", "60", "100"}) {
        SCOPED_TRACE(width);
        plate.size("parameter-1", width);
        const auto now = plate.sketch();
        EXPECT_EQ(now.constraints.size(), rules);
        const auto *round = now.find(arc);
        const auto *drilled = now.find(hole);
        ASSERT_TRUE(round && drilled);
        EXPECT_NEAR(round->numbers[0], drilled->numbers[0], 1e-6);
        EXPECT_NEAR(round->numbers[1], drilled->numbers[1], 1e-6);
    }
}
