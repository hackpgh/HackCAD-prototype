// Text, drawings and scales on faces through the commands a member's clicks become (R-FEAT-027 to R-FEAT-029).
#include "core/artwork/artwork.h"
#include "core/artwork/scale.h"
#include "core/artwork/text.h"
#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/files.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/face.h"
#include "core/kernel/measure.h"
#include "core/schema.h"
#include "core/session.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <map>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "core/pattern_work.h"
#include "core/slot_work.h"
#include "core/temporary.h"

namespace {

namespace art = core::artwork;
constexpr double INCH = 25.4;
constexpr double PI = std::numbers::pi;

std::string svg(const std::string &inside, const std::string &attributes = R"(viewBox="0 0 400 400")") {
    return "<svg xmlns=\"http://www.w3.org/2000/svg\" " + attributes + ">" + inside + "</svg>";
}
/** The outlines of a drawing as a command takes them. */
std::string kept(const std::string &name, const std::string &bytes) {
    const auto read = art::read_drawing(name, bytes);
    if (const auto *why = std::get_if<core::Refusal>(&read)) {
        ADD_FAILURE() << why->reason;
        return {};
    }
    return art::kept_text(std::get<art::Drawing>(read));
}

struct Reach {
    kernel::Vec3 low{1e9, 1e9, 1e9}, high{-1e9, -1e9, -1e9};
};

struct Bench : pattern_work::Work {
    std::string body = "extrude-1";

    std::string add(json::Object args, const std::string &face = pattern_work::Work::face("extrude-1")) {
        args.emplace("face", *json::parse(face));
        return command("add_artwork", json::write(json::Value{std::move(args)}));
    }
    std::string edit(json::Object args, const std::string &id = "artwork-1") {
        args.emplace("feature", json::Value{id});
        return command("edit_artwork", json::write(json::Value{std::move(args)}));
    }
    kernel::Measures box() const { return *kernel::bounding_box(this->pattern_work::Work::body(body).solid->shape); }
    double volume() const { return measures(body).volume; }
    /** How many faces have each name that a step gave. */
    std::map<std::string, int> names(const std::string &step = "artwork-1/") const {
        std::map<std::string, int> all;
        const auto made = pattern_work::Work::body(body);
        for (const auto &face : made.solid->faces)
            for (const auto &name : face)
                if (name.starts_with(step))
                    ++all[name];
        return all;
    }
    static bool called(const eval::BodyReport &made, std::uint32_t face, const std::string &name) {
        const auto &names = made.solid->faces[face - 1];
        return std::find(names.begin(), names.end(), name) != names.end();
    }
    /** The box of the faces with a name, such as the floors. */
    Reach box_of(const std::string &name) const {
        const auto made = pattern_work::Work::body(body);
        Reach all;
        const auto edges = kernel::anatomy(made.solid->shape);
        for (std::uint32_t i = 1; i <= made.solid->faces.size(); ++i) {
            if (!called(made, i, name))
                continue;
            for (const auto edge : edges->faces[i - 1]) {
                const auto at = kernel::size_of(made.solid->shape, kernel::Part::edge, edge)->at;
                all.low = {std::min(all.low.x, at.x), std::min(all.low.y, at.y), std::min(all.low.z, at.z)};
                all.high = {std::max(all.high.x, at.x), std::max(all.high.y, at.y), std::max(all.high.z, at.z)};
            }
        }
        return all;
    }
    json::Value view(const std::string &id = "artwork-1") const {
        const core::Session session(core::Project{model(), nullptr});
        const auto shown = art::views().front().read(session, json::Value{json::Object{{"feature", {id}}}});
        EXPECT_EQ(schema::check(shown, *schema::definition("view:artwork")).value_or(""), "") << json::write(shown);
        return shown;
    }
    std::string called(const std::string &id = "artwork-1") const { return core::attach::feature_of(model(), id)->name; }
    /** Why a step failed; empty when it did not. */
    std::string reason(const std::string &id = "artwork-1") const {
        const auto report = step("extrude-1", id);
        return report.failure ? report.failure->reason : "";
    }
    /** The same project from its file. */
    void reopen() {
        const Temporary folder;
        const auto path = folder.path("a.hackcad");
        ASSERT_FALSE(core::save(core::pack(model(), nullptr), path));
        auto opened = core::open(path);
        ASSERT_TRUE(std::holds_alternative<core::Project>(opened));
        document.~Document();
        new (&document) core::Document(std::move(std::get<core::Project>(opened).model), core::builtin_commands());
    }
};

json::Object text(const std::string &words, double height, double depth, bool raise = false) {
    return {{"source", {std::string("text")}}, {"words", {words}}, {"height", {height}}, {"depth", {depth}}, {"raise", {raise}}};
}
json::Object drawing(const std::string &name, const std::string &bytes, double depth) {
    return {{"source", {std::string("drawing")}}, {"file", {name}}, {"drawing", {kept(name, bytes)}}, {"depth", {depth}}};
}

/** Gives a step the settings of its panel, as OK does after the step was opened again. */
std::string replace(Bench &bench, json::Object settings, const std::string &id = "artwork-1") {
    settings.emplace("face", *json::parse(bench.face("extrude-1")));
    return bench.command("replace_step", json::write(json::Value{json::Object{{"feature", {id}}, {"type", {std::string("artwork")}}, {"settings", {std::move(settings)}}}}));
}

/** Letters of a font that only the test has: squares as wide as their code says. */
json::Value letters(const std::string &characters) {
    json::Array all;
    double wide = 0.5;
    for (const char c : characters) {
        const auto square = json::Array{{json::Array{{0.0}, {0.0}, {wide}, {0.0}}}, {json::Array{{wide}, {0.0}, {wide}, {1.0}}}, {json::Array{{wide}, {1.0}, {0.0}, {1.0}}}, {json::Array{{0.0}, {1.0}, {0.0}, {0.0}}}};
        all.push_back({json::Object{{"char", {std::string(1, c)}}, {"advance", {wide + 0.2}}, {"outlines", {json::Array{{square}}}}}});
        wide += 0.05;
    }
    return {std::move(all)};
}

/** R-FEAT-027 C1, C7 through the C interface, as the window reads a file on another thread. */
TEST(artwork, a_file_is_read_without_a_project) {
    const Temporary folder;
    const auto write = [&](const char *name, const std::string &text) {
        std::ofstream(disk::native(folder.path(name)), std::ios::binary) << text;
        return folder.path(name);
    };
    hc_drawing *drawing = nullptr;
    ASSERT_EQ(hc_read_drawing(write("star.svg", R"(<svg width="20mm" height="10mm" viewBox="0 0 20 10"><rect width="20" height="10"/></svg>)").c_str(), &drawing), HC_OK)
        << hc_last_error();
    const char *kept = nullptr, *report = nullptr;
    ASSERT_EQ(hc_get_drawing(drawing, &kept, &report), HC_OK);
    EXPECT_TRUE(core::artwork::drawing_from(kept));
    EXPECT_NEAR(*json::parse(report)->member("width")->as<double>(), 20, 1e-9);
    hc_free_drawing(drawing);
    EXPECT_EQ(hc_read_drawing(write("empty.svg", "<svg/>").c_str(), &drawing), HC_BAD_FILE);
    EXPECT_EQ(drawing, nullptr);
    EXPECT_STREQ(hc_last_error(), "This file has no outlines: it is empty, or has only pictures.");
    EXPECT_EQ(hc_read_drawing(folder.path("").c_str(), &drawing), HC_BAD_FILE);
}

} // namespace

// R-FEAT-027 TC-1, C1 to C3
TEST(artwork, a_drawing_has_the_typed_width_and_is_in_the_middle_of_the_panel) {
    Bench bench;
    bench.block(0, 0, 12 * INCH, 18 * INCH, "19.05");
    const auto compass = svg(R"(<path d="M200 0 L230 170 L400 200 L230 230 L200 400 L170 230 L0 200 L170 170z"/><circle cx="60" cy="60" r="20"/><circle cx="340" cy="60" r="20"/>)");
    ASSERT_EQ(bench.add(drawing("compass.svg", compass, 1)), "ok");
    EXPECT_EQ(bench.called(), "Drawing · compass");
    const auto measured = [&](double width) {
        const auto made = bench.pattern_work::Work::body("extrude-1");
        ASSERT_TRUE(made.up_to_date) << made.failed;
        // The four points of the star are corners of the floor.
        double low_x = 1e9, high_x = -1e9, low_y = 1e9, high_y = -1e9;
        int round = 0;
        const auto count = kernel::measure(made.solid->shape)->edges;
        for (std::uint32_t i = 1; i <= static_cast<std::uint32_t>(count); ++i) {
            const auto size = kernel::size_of(made.solid->shape, kernel::Part::edge, i);
            if (size->radius) {
                ++round;
                EXPECT_NEAR(*size->radius, 20.0 / 400 * width * INCH, 1e-6);
            }
        }
        for (std::uint32_t i = 1; const auto corner = kernel::size_of(made.solid->shape, kernel::Part::corner, i); ++i) {
            if (std::abs(corner->at.x) < 0.01 || std::abs(corner->at.y) < 0.01 || std::abs(corner->at.x - 12 * INCH) < 0.01 || std::abs(corner->at.y - 18 * INCH) < 0.01)
                continue;
            low_x = std::min(low_x, corner->at.x), high_x = std::max(high_x, corner->at.x);
            low_y = std::min(low_y, corner->at.y), high_y = std::max(high_y, corner->at.y);
        }
        EXPECT_EQ(round, 4);
        EXPECT_NEAR((high_x - low_x) / INCH, width, 0.001);
        EXPECT_NEAR((high_y - low_y) / INCH, width, 0.001);
        EXPECT_NEAR((high_x + low_x) / 2 / INCH, 6, 0.001);
        EXPECT_NEAR((high_y + low_y) / 2 / INCH, 9, 0.001);
    };
    measured(400.0 / 96);
    ASSERT_EQ(bench.edit({{"width", {6 * INCH}}}), "ok");
    measured(6);
    // The size of the file again.
    ASSERT_EQ(bench.edit({{"clear", {json::Array{{std::string("width")}}}}}), "ok");
    measured(400.0 / 96);
}

// R-FEAT-027 TC-2, C4, C5
TEST(artwork, gaps_are_reported_and_small_ones_closed_on_request) {
    Bench bench;
    bench.block(0, 0, 300, 100, "6");
    std::string entities;
    const auto n = [](double v) { return std::to_string(v) + "\n"; };
    const auto line = [&](double x1, double y1, double x2, double y2) { entities += "0\nLINE\n8\n0\n10\n" + n(x1) + "20\n" + n(y1) + "11\n" + n(x2) + "21\n" + n(y2); };
    for (int i = 0; i < 14; ++i)
        entities += "0\nCIRCLE\n8\n0\n10\n" + n(10 + i * 14) + "20\n10\n40\n4\n";
    for (const auto &[x, gap] : {std::pair{10.0, 0.005}, {40.0, 2.0}}) {
        line(x, 30, x + 10, 30);
        line(x + 10, 30, x + 10, 40);
        line(x + 10, 40, x, 40);
        line(x, 40, x, 30 + gap);
    }
    const std::string file = "0\nSECTION\n2\nHEADER\n9\n$INSUNITS\n70\n4\n0\nENDSEC\n0\nSECTION\n2\nENTITIES\n" + entities + "0\nENDSEC\n0\nEOF\n";
    ASSERT_EQ(bench.add(drawing("wings.dxf", file, 1)), "ok");
    const auto engraved = 180000 - bench.volume();
    EXPECT_NEAR(engraved, 14 * PI * 16, 0.01);
    const auto shown = bench.view();
    const auto &report = *shown.member("report");
    EXPECT_EQ(*report.member("asDrawn")->member("closed")->as<double>(), 14);
    const auto &open = *report.member("asDrawn")->member("open")->as<json::Array>();
    ASSERT_EQ(open.size(), 2U);
    const auto gap = [](const json::Value &one) {
        const auto &from = *one.member("from")->as<json::Array>(), &to = *one.member("to")->as<json::Array>();
        EXPECT_NEAR(*from[0].as<double>(), *to[0].as<double>(), 1e-6);
        return std::abs(*from[1].as<double>() - *to[1].as<double>());
    };
    EXPECT_NEAR(gap(open[0]) + gap(open[1]), 2.005, 1e-5);
    EXPECT_EQ(report.member("gapsClosed")->member("open")->as<json::Array>()->size(), 1U);
    EXPECT_EQ(*report.member("gapsClosed")->member("closed")->as<double>(), 15);
    // SCR-MODEL-14 E5, E9: where it lies and where it is open, for the view.
    const auto marks = json::parse(bench.pattern_work::Work::body("extrude-1").solid->about);
    ASSERT_TRUE(marks);
    EXPECT_EQ(schema::check(*marks->member("artwork"), *schema::definition("artwork_marks")).value_or(""), "");
    EXPECT_EQ(json::write(*marks->member("artwork")->member("origin")), "[150,50,6]");
    const auto number = [&](const char *name, std::size_t at) { return *(*marks->member("artwork")->member(name)->as<json::Array>())[at].as<double>(); };
    EXPECT_NEAR(number("low", 0), -95, 1e-6);
    EXPECT_NEAR(number("low", 1), -17, 1e-6); // the closed outlines alone: the open lines at the top belong to the width, not to the box
    EXPECT_NEAR(number("high", 1), -9, 1e-6);
    const auto &ends = *marks->member("artwork")->member("open")->as<json::Array>();
    ASSERT_EQ(ends.size(), 2U);
    std::vector<double> ys;
    for (const auto &end : *ends[1].as<json::Array>()) {
        const auto &at = *end.as<json::Array>();
        EXPECT_NEAR(*at[0].as<double>(), 89, 1e-6);
        ys.push_back(*at[1].as<double>());
    }
    EXPECT_NEAR(std::min(ys[0], ys[1]), 57, 1e-5);
    EXPECT_NEAR(std::max(ys[0], ys[1]), 59, 1e-5);
    ASSERT_EQ(bench.edit({{"closeGaps", {true}}}), "ok");
    EXPECT_NEAR(180000 - bench.volume(), engraved + 100, 0.05); // and nothing else moved
}

// R-FEAT-027 TC-3, C6: the drawing is in the project
TEST(artwork, a_drawing_stays_in_the_project_file) {
    Bench bench;
    bench.block(0, 0, 200, 200, "6");
    ASSERT_EQ(bench.add(drawing("wings.svg", svg(R"x(<script>fetch("https://example.org")</script><image href="https://example.org/a.png" width="9" height="9"/><rect width="400" height="200"/>)x"), 1)), "ok");
    const auto before = bench.volume();
    EXPECT_NEAR(240000 - before, 2 * std::pow(200 * INCH / 96, 2), 0.001);
    bench.reopen();
    EXPECT_NEAR(bench.volume(), before, 1e-6);
    EXPECT_EQ(json::write(json::Value{core::attach::feature_of(bench.model(), "artwork-1")->params}).find("example.org"), std::string::npos);
}

// R-FEAT-028 TC-1, C1, C3, C5
TEST(artwork, words_are_raised_with_their_holes_and_share_one_role) {
    Bench bench;
    bench.block(0, 0, 120, 60, "20", "front");
    // The front of the project looks along Y; find which end of the block that is.
    const auto before = bench.box();
    const auto whole = bench.volume();
    ASSERT_EQ(bench.add(text("TOAST", 12, 0.6, true)), "ok");
    EXPECT_EQ(bench.called(), "Text · TOAST");
    const auto after = bench.box();
    EXPECT_NEAR(std::max(std::abs(after.low.y - before.low.y), std::abs(after.high.y - before.high.y)), 0.6, 1e-5);
    const auto lettering = art::lettering("TOAST", nullptr, art::Align::centre);
    EXPECT_NEAR(bench.volume() - whole, art::area_of(lettering.shapes) * 144 * 0.6, 0.02);
    ASSERT_EQ(bench.names().count("artwork-1/top"), 1U);
    EXPECT_EQ(bench.names().at("artwork-1/top"), 5);
    // Upright and in the middle: the letters stand on a line across the face.
    const auto tops = bench.box_of("artwork-1/top");
    EXPECT_NEAR((tops.low.x + tops.high.x) / 2, 60, 1);
    EXPECT_NEAR((tops.low.z + tops.high.z) / 2, 30, 1);

    Bench acrylic;
    acrylic.block(0, 0, 60, 40, "3");
    ASSERT_EQ(acrylic.add(text("X−", 8, 0.01 * INCH)), "ok");
    EXPECT_NEAR(acrylic.box_of("artwork-1/floor").high.z, 3 - 0.254, 1e-9);
    EXPECT_NEAR(acrylic.box_of("artwork-1/floor").low.z, 3 - 0.254, 1e-9);
    EXPECT_EQ(acrylic.names().at("artwork-1/floor"), 2);
}

// R-FEAT-028 TC-3, C4: another computer without the font
TEST(artwork, words_in_a_font_that_is_not_here_stay_as_they_are) {
    Bench bench;
    bench.block(0, 0, 200, 60, "10");
    auto args = text("TOAST", 10, 1);
    args.emplace("font", json::Value{std::string("Futura")});
    EXPECT_EQ(bench.add(args), "This computer doesn't have Futura. Pick another font to change the words.");
    args.emplace("letters", letters("TOAS"));
    ASSERT_EQ(bench.add(args), "ok");
    const auto before = bench.volume();
    EXPECT_NEAR(120000 - before, (0.5 + 0.55 + 0.6 + 0.65 + 0.5) * 100, 1e-6);
    bench.reopen();
    EXPECT_NEAR(bench.volume(), before, 1e-9);
    ASSERT_EQ(bench.edit({{"height", {8.0}}, {"depth", {2.0}}}), "ok"); // the outlines are here
    EXPECT_NEAR(120000 - bench.volume(), 2.8 * 128, 1e-6);
    EXPECT_NE(bench.edit({{"words", {std::string("TOASTER")}}}).find("doesn't have Futura"), std::string::npos);
    ASSERT_EQ(bench.edit({{"words", {std::string("TOASTER")}}, {"font", {std::string(art::BUILT_IN_FONT)}}}), "ok");
    EXPECT_EQ(bench.called(), "Text · TOASTER");
    EXPECT_NEAR(120000 - bench.volume(), art::area_of(art::lettering("TOASTER", nullptr, art::Align::centre).shapes) * 128, 0.05);
}

// R-FEAT-028 TC-4, C6, C7
/** R-HIST-013 for artwork: what the panel does not show again, as the outlines, stays with the step. */
TEST(artwork, a_step_is_opened_again_without_its_font_or_file) {
    Bench bench;
    bench.block(0, 0, 100, 60, "10");
    auto words = text("AB", 10, 1);
    words["font"] = {std::string("Only Here")};
    auto first = words;
    first["letters"] = letters("AB");
    ASSERT_EQ(bench.add(first), "ok");
    const double removed = 60000 - bench.volume();
    words["depth"] = {2.0};
    ASSERT_EQ(replace(bench, words), "ok"); // the font is not needed for another depth
    EXPECT_EQ(bench.reason(), "");
    EXPECT_NEAR(60000 - bench.volume(), 2 * removed, 0.01);
    words["words"] = {std::string("BA")};
    EXPECT_EQ(replace(bench, words), "This computer doesn't have Only Here. Pick another font to change the words.");
    words["font"] = {std::string(art::BUILT_IN_FONT)};
    ASSERT_EQ(replace(bench, words), "ok");
    EXPECT_EQ(bench.called(), "Text · BA");

    ASSERT_EQ(bench.add(drawing("wings.svg", svg(R"(<rect width="200" height="100"/>)"), 1)), "ok");
    const json::Object again{{"source", {std::string("drawing")}}, {"file", {std::string("wings.svg")}}, {"depth", {1.0}}, {"width", {20.0}}, {"y", {-20.0}}};
    ASSERT_EQ(replace(bench, again, "artwork-2"), "ok");
    EXPECT_EQ(bench.reason("artwork-2"), "");
    EXPECT_NEAR(bench.box_of("artwork-2/floor").high.x - bench.box_of("artwork-2/floor").low.x, 20, 0.01);
    EXPECT_EQ(replace(bench, {{"source", {std::string("drawing")}}, {"file", {std::string("wings.svg")}}, {"depth", {1.0}}}), "Artwork from a file takes `drawing`."); // the text has none
}

/** The outlines that the panel shows while somebody types (SCR-SKETCH-05.E1). */
TEST(artwork, the_outlines_of_words_that_are_only_typed) {
    const core::Session session(core::Project{core::Model{}, nullptr});
    const auto views = art::views();
    const auto view = std::find_if(views.begin(), views.end(), [](const auto &one) { return one.name == "text_outlines"; });
    ASSERT_NE(view, views.end());
    const auto read = [&](json::Object args) {
        const auto shown = view->read(session, json::Value{std::move(args)});
        EXPECT_EQ(schema::check(shown, *schema::definition("view:text_outlines")).value_or(""), "");
        return shown;
    };
    const auto shown = read({{"words", {std::string("Oi")}}});
    EXPECT_EQ(shown.member("outlines")->as<json::Array>()->size(), 4u); // O with its hole, i with its dot
    EXPECT_TRUE(shown.member("missing")->as<json::Array>()->empty());
    const auto other = read({{"words", {std::string("AB")}}, {"font", {std::string("Only Here")}}, {"letters", letters("A")}});
    EXPECT_EQ(json::write(*other.member("missing")), R"(["B"])");
    EXPECT_NE(read({{"words", {std::string(" ")}}}).member("problem"), nullptr);
}

TEST(artwork, thin_lines_and_a_depth_through_the_part) {
    Bench bench;
    bench.block(0, 0, 100, 50, "2");
    ASSERT_EQ(bench.run(slot_work::choose("bambu-p1s-ams")), "ok");
    const auto thin = svg(R"(<path d="M0 0h20v0.3h-20zM0 5h20v2h-20z"/>)", R"(viewBox="0 0 20 10" width="20mm" height="10mm")");
    ASSERT_EQ(bench.add(drawing("lines.svg", thin, 0.5)), "ok");
    EXPECT_EQ(bench.step("extrude-1", "artwork-1").check, "The thinnest line is 0.3 mm: lines thinner than 0.4 mm may not print.");
    ASSERT_EQ(bench.edit({{"bit", {0.2}}}), "ok");
    EXPECT_EQ(bench.step("extrude-1", "artwork-1").check, "");
    bench.edit({{"depth", {2.0}}});
    EXPECT_EQ(bench.reason(), "This goes through the part.");
    ASSERT_EQ(bench.edit({{"through", {true}}}), "ok");
    EXPECT_NEAR(10000 - bench.volume(), (6 + 40) * 2, 1e-4);
    // Beside the face.
    ASSERT_EQ(bench.edit({{"through", {false}}, {"depth", {1.0}}, {"x", {45.0}}}), "ok");
    EXPECT_EQ(bench.step("extrude-1", "artwork-1").check, "Runs over the edge of the face.");
}

// R-FEAT-028 C1 with a sketch, C2 on a round face
TEST(artwork, regions_of_a_sketch_and_words_round_a_rod) {
    Bench bench;
    bench.block(0, 0, 100, 50, "10");
    bench.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":10},"entities":[{"id":"circle-1","kind":"circle","center":[30,20],"radius":5}],"constraints":[]})"));
    ASSERT_EQ(bench.add({{"source", {std::string("sketch")}}, {"sketch", {std::string("sketch-2")}}, {"regions", {json::Array{{std::string("circle-1")}}}}, {"depth", {1.0}}}), "ok");
    EXPECT_EQ(bench.called(), "Engrave 1");
    EXPECT_NEAR(50000 - bench.volume(), PI * 25, 0.001);
    EXPECT_FALSE(bench.solid_at("extrude-1", 30, 20) && bench.along("extrude-1", {30, 20, 1000}, {0, 0, -1}).front() < 990.9);

    Bench rod;
    rod.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[{"id":"circle-1","kind":"circle","center":[0,0],"radius":15}],"constraints":[]})"));
    rod.good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":40})"));
    const auto before = rod.volume();
    const std::string side = R"({"feature":"extrude-1","path":"extrude-1/circle-1/side"})";
    ASSERT_EQ(rod.add(text("RING", 6, 0.5, true), side), "ok");
    EXPECT_EQ(rod.reason(), "On a face that is not flat, say where: click the place on it.");
    ASSERT_EQ(rod.edit({{"at", {json::Array{{0.0}, {-15.0}, {20.0}}}}}), "ok");
    const double area = art::area_of(art::lettering("RING", nullptr, art::Align::centre).shapes) * 36;
    EXPECT_NEAR(rod.volume() - before, area * 0.5 * (1 + 0.25 / 15), 0.05);
}

// R-FEAT-029 TC-1, C4, C5, F-FEAT-11 AC4
TEST(artwork, a_fence_scale_follows_the_bit_opening) {
    Bench bench;
    bench.block(0, 0, 32 * INCH, 24 * INCH, "19.05");
    const auto top = pattern_work::Work::face("extrude-1");
    ASSERT_EQ(bench.command("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":38.1,"through":true,"positions":[{"x":406.4,"y":254}],"face":)" + top + "}"), "ok");
    const auto rim = [&] {
        const auto body = core::attach::bodies_of(bench.model())("extrude-1");
        for (std::uint32_t i = 1; const auto size = kernel::size_of(body->shape(), kernel::Part::edge, i); ++i)
            if (size->radius && std::abs(size->centre->z - 19.05) < 1e-6)
                return core::attach::to_json(*body->name_of(kernel::Part::edge, i, "extrude-1"));
        return json::Value{};
    }();
    ASSERT_EQ(bench.add({{"source", {std::string("scale")}}, {"preset", {std::string("fence")}}}, top), "Pick the round opening of the bit to set zero.");
    ASSERT_EQ(bench.add({{"source", {std::string("scale")}}, {"preset", {std::string("fence")}}, {"opening", rim}}, top), "ok");
    EXPECT_EQ(bench.called(), "Fence scale 1");
    const auto marks = bench.view();
    const auto &ticks = *marks.member("ticks")->as<json::Array>(), &numbers = *marks.member("numbers")->as<json::Array>();
    ASSERT_EQ(ticks.size(), 31U);
    ASSERT_EQ(numbers.size(), 8U);
    EXPECT_EQ(*numbers.front().member("text")->as<std::string>(), "0");
    EXPECT_EQ(*numbers.back().member("text")->as<std::string>(), "7");
    EXPECT_NEAR(*ticks.back().member("at")->as<double>(), 190.5, 0.001);
    // The floors in the part: 31 lines and 8 figures of one outline each, twice; the centres of the lines tell where they are.
    const auto lines = [&] {
        std::vector<kernel::Vec3> all;
        const auto made = bench.pattern_work::Work::body("extrude-1");
        EXPECT_TRUE(made.up_to_date) << made.failed;
        for (std::uint32_t i = 1; i <= made.solid->faces.size(); ++i)
            if (Bench::called(made, i, "artwork-1/floor"))
                if (const auto size = kernel::size_of(made.solid->shape, kernel::Part::face, i); size)
                    all.push_back(size->at);
        return all;
    };
    const auto first = lines();
    ASSERT_EQ(first.size(), 78U);
    double back = -1e9, front = 1e9, left = 1e9, right = -1e9;
    for (const auto &at : first) {
        EXPECT_NEAR(at.z, 19.05 - 0.508, 1e-9);
        back = std::max(back, at.y), front = std::min(front, at.y);
        left = std::min(left, at.x), right = std::max(right, at.x);
    }
    EXPECT_NEAR(back, 254 + 190.5, 0.001);
    EXPECT_NEAR(front, 254, 0.01); // the figure 0 reaches a little under its line
    for (int i = 0; i <= 30; ++i)
        EXPECT_EQ(std::count_if(first.begin(), first.end(), [&](const kernel::Vec3 &at) { return std::abs(at.y - 254 - i * 6.35) < 1e-6; }), 2) << i;
    EXPECT_NEAR((left + right) / 2, 406.4, 0.5); // one at each end of the fence
    EXPECT_GT(right - left, 400);
    // The figure 7 is wider at its top, which points to the back.
    const auto seven = art::lettering("7", nullptr, art::Align::left).shapes;
    EXPECT_GT(art::box_of(seven).height(), 0.9);
    ASSERT_EQ(bench.command("edit_hole", R"({"feature":"hole-1","positions":[{"x":406.4,"y":279.4}]})"), "ok");
    const auto moved = lines();
    ASSERT_EQ(moved.size(), first.size());
    for (std::size_t i = 0; i < first.size(); ++i) {
        EXPECT_NEAR(moved[i].y - first[i].y, 25.4, 1e-6);
        EXPECT_NEAR(moved[i].x - first[i].x, 0, 1e-6);
    }
    // C6
    ASSERT_EQ(bench.edit({{"leftRight", {true}}}), "ok");
    EXPECT_GT(lines().size(), 78U + 40);
    ASSERT_EQ(bench.edit({{"leftRight", {false}}}), "ok");
    EXPECT_EQ(lines().size(), 78U);
}

// R-FEAT-029 TC-2, C1 to C3
TEST(artwork, a_ruler_of_300_mm) {
    Bench bench;
    bench.block(0, 0, 310, 30, "5");
    ASSERT_EQ(bench.add({{"source", {std::string("scale")}}, {"length", {300.0}}, {"tick", {1.0}}, {"numberEvery", {10.0}}, {"depth", {0.3}}}), "ok");
    const auto marks = bench.view();
    const auto &ticks = *marks.member("ticks")->as<json::Array>();
    ASSERT_EQ(ticks.size(), 301U);
    EXPECT_EQ(marks.member("numbers")->as<json::Array>()->size(), 31U);
    EXPECT_EQ(*marks.member("numbers")->as<json::Array>()->back().member("text")->as<std::string>(), "300");
    const auto length = [&](std::size_t i) { return *ticks[i].member("length")->as<double>(); };
    for (std::size_t i = 0; i < ticks.size(); ++i) {
        EXPECT_NEAR(*ticks[i].member("at")->as<double>(), static_cast<double>(i), 1e-9);
        EXPECT_EQ(length(i), length(i % 10 == 0 ? 0 : i % 5 == 0 ? 5 : 1));
    }
    EXPECT_GT(length(10), length(5));
    EXPECT_GT(length(5), length(1));
    EXPECT_EQ(bench.step("extrude-1", "artwork-1").check, "");
    const auto floors = bench.box_of("artwork-1/floor");
    EXPECT_NEAR((floors.low.x + floors.high.x) / 2, 155, 2); // 300 is wider than 0
    EXPECT_NE(bench.edit({{"numberEvery", {2.5}}}).find("multiple"), std::string::npos);
}
