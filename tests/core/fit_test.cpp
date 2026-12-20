// Named fits, sockets and test pieces (R-FEAT-023 to R-FEAT-025), through the commands that a member's clicks become.
#include "core/eval/evaluator.h"
#include "core/features/fit_commands.h"
#include "core/features/fits.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"
#include "core/model.h"
#include "core/session.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "params_fixtures.h"
#include "pattern_work.h"

namespace {

using pattern_work::number;
using pattern_work::Work;

const std::string TOP = Work::face("extrude-1", "end");

// A sketch on the top plane at a height with these entities; gives its ID.
std::string sketch(Work &work, double offset, const std::string &entities) {
    work.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":)" + number(offset) +
                                               R"(},"entities":[)" + entities + R"(],"constraints":[]})"));
    return "sketch-" + std::to_string(++work.sketches);
}

std::string circle(double x, double y, double radius, int n = 1) {
    return R"({"id":"circle-)" + std::to_string(n) + R"(","kind":"circle","center":[)" + number(x) + "," + number(y) +
           R"(],"radius":)" + number(radius) + "}";
}

std::string rectangle(double x, double y, double width, double depth) {
    const auto corner = [](double u, double v) { return "[" + number(u) + "," + number(v) + "]"; };
    const auto line = [&](int n, double u0, double v0, double u1, double v1) {
        return R"({"id":"line-)" + std::to_string(n) + R"(","kind":"line","start":)" + corner(u0, v0) + R"(,"end":)" + corner(u1, v1) + "}";
    };
    return line(1, x, y, x + width, y) + "," + line(2, x + width, y, x + width, y + depth) + "," +
           line(3, x + width, y + depth, x, y + depth) + "," + line(4, x, y + depth, x, y);
}

constexpr const char *SQUARE = "line-1+line-2+line-3+line-4";

// An extrude of a region of a sketch as a body of its own; gives its ID.
std::string extrude(Work &work, const std::string &sketch_id, const std::string &region, double height) {
    work.good(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch_id + R"(","regions":[")" + region +
                                                R"("],"distance":)" + number(height) + "}"));
    return "extrude-" + std::to_string(++work.extrudes);
}

// A round part such as a bearing or a pin: a cylinder standing on the top plane.
std::string cylinder(Work &work, double x, double y, double diameter, double height) {
    return extrude(work, sketch(work, 0, circle(x, y, diameter / 2)), "circle-1", height);
}

// A hole with a fit for a part, at a place on the top of the first block.
std::string fitted_hole(Work &work, const std::string &fit, const std::string &holds, const std::string &positions) {
    return work.command("add_hole", R"({"part":"part-1","face":)" + TOP + R"(,"kind":"simple","size":"custom","through":true,"fit":")" + fit +
                                        R"(","holds":")" + holds + R"(","positions":)" + positions + "}");
}

// The diameter of the bore of a hole at a position, or 0.
double bore(const Work &work, const std::string &hole, int point = 1) {
    const auto body = work.body("extrude-1");
    if (!body.solid)
        return 0;
    const auto name = hole + "/point-" + std::to_string(point) + "/bore";
    for (std::size_t i = 0; i < body.solid->faces.size(); ++i)
        for (const auto &one : body.solid->faces[i])
            if (one == name) {
                const auto size = kernel::size_of(body.solid->shape, kernel::Part::face, static_cast<std::uint32_t>(i + 1));
                return size && size->radius ? 2 * *size->radius : 0;
            }
    ADD_FAILURE() << "no face " << name;
    return 0;
}

// The radii of the round faces of a body.
std::vector<double> radii(const Work &work, const std::string &id) {
    std::vector<double> found;
    const auto body = work.body(id);
    if (!body.solid)
        return found;
    const auto count = kernel::measure(body.solid->shape);
    for (int face = 1; count && face <= count->faces; ++face)
        if (const auto size = kernel::size_of(body.solid->shape, kernel::Part::face, static_cast<std::uint32_t>(face));
            size && size->radius && size->form == kernel::Form::cylinder)
            found.push_back(*size->radius);
    return found;
}

// How far along a line from a point it first meets the body; -1 when it meets none ahead.
double first(const Work &work, const std::string &id, const kernel::Vec3 &from, const kernel::Vec3 &direction) {
    double nearest = -1;
    for (const double at : work.along(id, from, direction)) // the whole line: those behind the point are below 0
        if (at > 1e-9 && (nearest < 0 || at < nearest))
            nearest = at;
    return nearest;
}

// A number in a view; -1 when it is missing.
double number_in(const json::Value &view, const char *name) {
    const auto *member = view.member(name);
    const auto *found = member ? member->as<double>() : nullptr;
    return found ? *found : -1;
}

// A block of 80 x 40 x 10 with a bearing of Ø22 and a pin of Ø8 beside it.
void bearing_and_pin(Work &work) {
    work.block(0, 0, 80, 40, "10");
    cylinder(work, 200, 0, 22, 7); // extrude-2
    cylinder(work, 300, 0, 8, 20); // extrude-3
}

// R-FEAT-023 TC-1: the built-in gaps give the sizes of the openings.
TEST(fit, named_fits_give_the_opening_of_each_part) {
    Work work;
    bearing_and_pin(work);
    ASSERT_EQ(fitted_hole(work, "press", "extrude-2", R"([{"x":15,"y":20}])"), "ok");
    ASSERT_EQ(fitted_hole(work, "clearance", "extrude-3", R"([{"x":40,"y":20}])"), "ok");
    ASSERT_EQ(fitted_hole(work, "running", "extrude-3", R"([{"x":55,"y":20}])"), "ok");
    ASSERT_EQ(fitted_hole(work, "slip", "extrude-3", R"([{"x":70,"y":20}])"), "ok");
    EXPECT_NEAR(bore(work, "hole-1"), 21.95, 1e-6);
    EXPECT_NEAR(bore(work, "hole-2"), 8.5, 1e-6);
    EXPECT_NEAR(bore(work, "hole-3"), 8.44, 1e-6);
    EXPECT_NEAR(bore(work, "hole-4"), 8.4, 1e-6);
}

// R-FEAT-023 TC-2: a bigger bearing and a wider slip gap change every use; the file keeps the name, never the number.
TEST(fit, uses_follow_the_part_and_the_printer) {
    Work work;
    ASSERT_EQ(work.command("set_printer", R"({"printer":{"id":"P1","name":"MK4","values":{"slip":0.2}}})"), "ok");
    bearing_and_pin(work);
    ASSERT_EQ(fitted_hole(work, "press", "extrude-2", R"([{"x":15,"y":20}])"), "ok");
    ASSERT_EQ(fitted_hole(work, "slip", "extrude-3", R"([{"x":40,"y":20},{"x":55,"y":20},{"x":70,"y":20}])"), "ok");
    EXPECT_NEAR(bore(work, "hole-1"), 21.95, 1e-6);
    const auto bigger = sketch(work, 0, circle(200, 0, 13));
    ASSERT_EQ(work.command("edit_extrude", R"({"feature":"extrude-2","sketch":")" + bigger + R"(","regions":["circle-1"]})"), "ok");
    EXPECT_NEAR(bore(work, "hole-1"), 25.95, 1e-6);
    for (int point = 1; point <= 3; ++point)
        EXPECT_NEAR(bore(work, "hole-2", point), 8.4, 1e-6) << point;
    ASSERT_EQ(work.command("set_printer", R"({"printer":{"id":"P1","name":"MK4","values":{"slip":0.25}}})"), "ok");
    for (int point = 1; point <= 3; ++point)
        EXPECT_NEAR(bore(work, "hole-2", point), 8.5, 1e-6) << point;
    const auto file = core::write(work.model());
    EXPECT_EQ(file.find("25.95"), std::string::npos);
    EXPECT_EQ(file.find("21.95"), std::string::npos);
    EXPECT_NE(file.find("\"press\""), std::string::npos);
}

// R-FEAT-023 TC-3: a part made on a machine takes the machine's gap; the material's own gap comes first.
TEST(fit, a_part_on_a_machine_takes_its_gap) {
    Work work;
    ASSERT_EQ(work.command("set_type", R"({"type":"machining","basedOn":"machining","toolSets":[]})"), "ok");
    ASSERT_EQ(work.command("set_machine", R"({"machine":{"id":"M1","name":"Router","values":{"slip":0.05,"tool":3.175}}})"), "ok");
    ASSERT_EQ(work.command("set_stock", R"({"part":"part-1","stock":{"id":"al","name":"Aluminium 6061","values":{"thickness":10}}})"), "ok");
    work.block(0, 0, 80, 40, "10");
    cylinder(work, 200, 0, 10, 20); // extrude-2
    ASSERT_EQ(fitted_hole(work, "slip", "extrude-2", R"([{"x":20,"y":20}])"), "ok");
    EXPECT_NEAR(bore(work, "hole-1"), 10.1, 1e-6);
    ASSERT_EQ(work.command("set_stock", R"({"part":"part-1","stock":{"id":"al","name":"Aluminium 6061","values":{"slip":0.03}}})"), "ok");
    EXPECT_NEAR(bore(work, "hole-1"), 10.06, 1e-6);
    const auto gap = features::gap_of(work.model(), work.model().parts.front().get(), features::Fit::slip);
    EXPECT_EQ(gap.from, "stock");
    EXPECT_EQ(gap.source, "Aluminium 6061 · stock.slip");
}

// R-FEAT-023 TC-3 and C8: without a printer the panel says where the gap comes from and how the opening is worked out.
TEST(fit, without_a_printer_the_built_in_gap_is_told) {
    core::Session session;
    params_fixtures::run(session, commands::part("Box"));
    params_fixtures::run(session, commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" +
                                                                   circle(0, 0, 5) + R"(],"constraints":[]})"));
    params_fixtures::run(session, commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":20})"));
    const auto view = core::fit_commands::read_fit(session, *json::parse(R"({"holds":"extrude-1","fit":"slip","part":"part-1"})"));
    EXPECT_EQ(params_fixtures::text(view, "problem"), "");
    EXPECT_EQ(params_fixtures::text(view, "source"), "Built-in default · Choose a printer");
    EXPECT_EQ(params_fixtures::text(view, "sum"), "Ø10 + 0.2 per side = Ø10.4");
    EXPECT_EQ(params_fixtures::text(view, "part"), "Ø10");
    EXPECT_NEAR(number_in(view, "result"), 10.4, 1e-9);
    const auto *fits = view.member("fits");
    ASSERT_TRUE(fits && fits->as<json::Array>());
    EXPECT_EQ(fits->as<json::Array>()->size(), 4u);
    EXPECT_EQ(features::sum_text(22, features::Fit::press, 0.05, true), "Ø22 − 0.05 = Ø21.95");
}

// A block of 80 x 60 x 20, extrude-1, and a rail of 20 x 40 with a hole along its middle, extrude-2, that ends 10 inside it.
void block_and_rail(Work &work) {
    work.block(0, 0, 80, 60, "20");
    extrude(work, sketch(work, 10, rectangle(30, 10, 20, 40) + "," + circle(40, 30, 2.1, 5)), SQUARE, 100);
}

std::string socket(Work &work, const std::string &holds, const std::string &more = "") {
    return work.command("add_socket", R"({"part":"part-1","face":)" + TOP + R"(,"holds":")" + holds + R"(","depth":10,"fit":"slip")" + more + "}");
}

// R-FEAT-024 TC-1: the pocket is the rail grown by the slip gap all round, 10 deep, without a core.
TEST(socket, pocket_is_the_part_grown_by_the_gap) {
    Work work;
    ASSERT_EQ(work.command("set_printer", R"({"printer":{"id":"P1","name":"MK4","values":{"slip":0.2}}})"), "ok");
    block_and_rail(work);
    ASSERT_EQ(socket(work, "extrude-2"), "ok");
    ASSERT_EQ(work.error("extrude-1", "socket-1"), "");
    int points = 0;
    for (int k = 0; k < 25; ++k) {
        const double y = 10 + (k + 0.5) * 40 / 25, x = 30 + (k + 0.5) * 20 / 25;
        EXPECT_NEAR(first(work, "extrude-1", {40, y, 15}, {1, 0, 0}) - 10, 0.2, 0.005) << y;
        EXPECT_NEAR(first(work, "extrude-1", {40, y, 15}, {-1, 0, 0}) - 10, 0.2, 0.005) << y;
        EXPECT_NEAR(first(work, "extrude-1", {x, 30, 15}, {0, 1, 0}) - 20, 0.2, 0.005) << x;
        EXPECT_NEAR(first(work, "extrude-1", {x, 30, 15}, {0, -1, 0}) - 20, 0.2, 0.005) << x;
        points += 4;
    }
    EXPECT_EQ(points, 100);
    EXPECT_NEAR(first(work, "extrude-1", {35, 15, 100}, {0, 0, -1}), 90, 1e-6); // 10 deep
    EXPECT_NEAR(first(work, "extrude-1", {40, 30, 100}, {0, 0, -1}), 90, 1e-6); // no core in the rail's hole
    EXPECT_TRUE(radii(work, "extrude-1").empty());                               // printed: sharp corners
}

// R-FEAT-024 C2: the holes of the part are kept when asked for, a gap smaller.
TEST(socket, holes_of_the_part_are_kept_when_asked) {
    Work work;
    block_and_rail(work);
    ASSERT_EQ(socket(work, "extrude-2", R"(,"keepHoles":true)"), "ok");
    ASSERT_EQ(work.error("extrude-1", "socket-1"), "");
    EXPECT_NEAR(first(work, "extrude-1", {40, 30, 100}, {0, 0, -1}), 80, 1e-6); // the core stands up to the face
    EXPECT_NEAR(first(work, "extrude-1", {40, 30, 15}, {1, 0, 0}), 1.9, 0.005);  // 2.1 less the gap of 0.2
}

// R-FEAT-024 TC-2: the rail becomes a 2020 and moves 5 mm: the pocket follows.
TEST(socket, pocket_follows_the_part) {
    Work work;
    block_and_rail(work);
    ASSERT_EQ(socket(work, "extrude-2"), "ok");
    const auto other = sketch(work, 10, rectangle(35, 10, 20, 20));
    ASSERT_EQ(work.command("edit_extrude", R"({"feature":"extrude-2","sketch":")" + other + R"(","regions":[")" + SQUARE + R"("]})"), "ok");
    ASSERT_EQ(work.error("extrude-1", "socket-1"), "");
    EXPECT_NEAR(first(work, "extrude-1", {45, 20, 15}, {1, 0, 0}), 10.2, 0.005);
    EXPECT_NEAR(first(work, "extrude-1", {45, 20, 15}, {-1, 0, 0}), 10.2, 0.005);
    EXPECT_NEAR(first(work, "extrude-1", {45, 20, 15}, {0, 1, 0}), 10.2, 0.005);
    EXPECT_NEAR(first(work, "extrude-1", {32, 40, 100}, {0, 0, -1}), 80, 1e-6); // where the rail was is solid again
}

// R-FEAT-024 TC-3: milled corners have the radius of the tool and clear a square bar; a thin wall and a part that stops
// short are refused.
TEST(socket, milled_corners_and_what_is_refused) {
    Work work;
    ASSERT_EQ(work.command("set_type", R"({"type":"machining","basedOn":"machining","toolSets":[]})"), "ok");
    ASSERT_EQ(work.command("set_machine", R"({"machine":{"id":"M1","name":"Router","values":{"slip":0.05,"tool":3.175}}})"), "ok");
    work.block(0, 0, 80, 60, "20");
    extrude(work, sketch(work, 10, rectangle(35, 25, 10, 10)), SQUARE, 50); // extrude-2
    ASSERT_EQ(socket(work, "extrude-2"), "ok");
    ASSERT_EQ(work.error("extrude-1", "socket-1"), "");
    const auto round = radii(work, "extrude-1");
    ASSERT_EQ(round.size(), 4u);
    for (const double radius : round)
        EXPECT_NEAR(radius, 1.5875, 1e-6);
    // The corner of the pocket is at 34.95, 24.95; the tool reaches it from inside and cuts a little beyond the side, where a
    // sharp pocket has material.
    const double relief = 34.95 - 0.3, across = 24.95 + 1.5875 / std::sqrt(2.0);
    EXPECT_NEAR(first(work, "extrude-1", {relief, across, 100}, {0, 0, -1}), 90, 1e-6);

    extrude(work, sketch(work, 10, rectangle(69.75, 25, 10, 10)), SQUARE, 50); // extrude-3: 0.2 from the side
    ASSERT_EQ(socket(work, "extrude-3"), "ok");
    const auto thin = work.step("extrude-1", "socket-2");
    ASSERT_TRUE(thin.failure);
    EXPECT_NE(thin.failure->reason.find("0.2 mm"), std::string::npos) << thin.failure->reason;
    EXPECT_NE(thin.failure->reason.find("(79.8"), std::string::npos) << thin.failure->reason;

    ASSERT_EQ(work.command("delete_feature", R"({"feature":"socket-2"})"), "ok"); // the steps after a failed one wait for it
    extrude(work, sketch(work, 30, rectangle(10, 10, 10, 10)), SQUARE, 20);              // extrude-4: above the block
    ASSERT_EQ(socket(work, "extrude-4"), "ok");
    const auto short_of = work.step("extrude-1", "socket-3");
    ASSERT_TRUE(short_of.failure);
    EXPECT_EQ(short_of.failure->reason, "The part does not reach this face.");
}

// R-FEAT-025 TC-2: five test pieces in a part of their own, the gap from 0.10 below to 0.10 above, each engraved.
TEST(fit_test_pieces, five_bores_around_the_press_gap) {
    Work work;
    bearing_and_pin(work);
    ASSERT_EQ(fitted_hole(work, "press", "extrude-2", R"([{"x":15,"y":20}])"), "ok");
    const auto features_of = [](const core::Model &model) {
        return json::write(*core::to_json(model).member("parts")->as<json::Array>()->front().member("features"));
    };
    const auto before = features_of(work.model());
    ASSERT_EQ(work.command("add_fit_test", R"({"holds":"extrude-2","fit":"press","part":"part-1"})"), "ok");
    const auto &model = work.model();
    ASSERT_EQ(model.parts.size(), 2u);
    EXPECT_EQ(model.parts[1]->name, "Test fit · Press");
    EXPECT_EQ(features_of(model), before);
    ASSERT_EQ(model.parts[1]->features.size(), 5u);
    const double wanted[] = {21.85, 21.9, 21.95, 22, 22.05};
    const auto results = work.all();
    for (std::size_t i = 0; i < 5; ++i) {
        const auto &id = model.parts[1]->features[i]->id;
        const auto *piece = results.body(id);
        ASSERT_TRUE(piece && piece->solid) << id;
        std::optional<double> bore_of;
        bool engraved = false;
        for (std::size_t f = 0; f < piece->solid->faces.size(); ++f)
            for (const auto &name : piece->solid->faces[f]) {
                if (name == id + "/bore")
                    if (const auto size = kernel::size_of(piece->solid->shape, kernel::Part::face, static_cast<std::uint32_t>(f + 1));
                        size && size->radius)
                        bore_of = 2 * *size->radius;
                if (name.rfind(id + "/label", 0) == 0)
                    engraved = true;
            }
        ASSERT_TRUE(bore_of) << id;
        EXPECT_NEAR(*bore_of, wanted[i], 1e-6) << id;
        EXPECT_TRUE(engraved) << id;
        const auto measured = kernel::measure(piece->solid->shape);
        ASSERT_TRUE(measured);
        EXPECT_NEAR(measured->high.z - measured->low.z, 5, 1e-6);
    }
    EXPECT_NEAR(bore(work, "hole-1"), 21.95, 1e-6); // the project's parts are unchanged
}

// R-FEAT-025 C4, C6: the picked gap is saved to the printer marked as a test fit, and every use follows.
TEST(fit_test_pieces, saving_the_gap_updates_every_use) {
    core::Session session;
    params_fixtures::run(session, commands::make("set_printer", R"({"printer":{"id":"P1","name":"MK4","values":{"slip":0.2}}})"));
    params_fixtures::run(session, commands::part("Box"));
    params_fixtures::run(session, commands::extrude("part-1", 80, 40, 10));
    params_fixtures::run(session, commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" +
                                                                   circle(200, 0, 4) + R"(],"constraints":[]})"));
    params_fixtures::run(session, commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":20})"));
    params_fixtures::run(session, commands::make("add_hole", R"({"part":"part-1","face":)" + TOP +
                                                                 R"(,"kind":"simple","size":"custom","through":true,"fit":"slip","holds":"extrude-2",)"
                                                                 R"("positions":[{"x":10,"y":10},{"x":20,"y":10},{"x":30,"y":10},)"
                                                                 R"({"x":10,"y":30},{"x":20,"y":30},{"x":30,"y":30}]})"));
    const auto args = *json::parse(R"({"holds":"extrude-2","fit":"slip","part":"part-1"})");
    EXPECT_EQ(number_in(core::fit_commands::read_fit(session, args), "uses"), 6);
    params_fixtures::run(session, commands::make("save_fit", R"({"fit":"slip","gap":0.25,"date":"2026-12-20","scope":"printer"})"));
    const auto &printer = *session.document().snapshot()->printer;
    EXPECT_EQ(printer.values.at("slip"), 0.25);
    EXPECT_EQ(printer.name, "MK4");
    const auto view = core::fit_commands::read_fit(session, args);
    EXPECT_EQ(params_fixtures::text(view, "source"), "MK4 · Test fit 2026-12-20");
    EXPECT_EQ(params_fixtures::text(view, "tested"), "2026-12-20");
    EXPECT_NEAR(number_in(view, "result"), 8.5, 1e-9);
    EXPECT_NE(core::write(*session.document().snapshot()).find("testFit"), std::string::npos);
}

} // namespace
