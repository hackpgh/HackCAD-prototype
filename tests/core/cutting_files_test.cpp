// Cutting files of a body's face and through the C interface (R-XCH-010 to R-XCH-013): what the kernel gives, written and read back.
#include "core/cutting/layout.h"
#include "core/cutting/profile.h"
#include "core/cutting/sources.h"
#include "core/cutting/writers.h"
#include "core/disk.h"
#include "core/json.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/cut_face.h"
#include "core/kernel/face.h"
#include "core/kernel/history.h"
#include "core/kernel/kernel.h"
#include "core/schema.h"

#include "hackcad/hc_api.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <numbers>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "cutting_readers.h"
#include "temporary.h"

namespace {

namespace cutting = core::cutting;

kernel::Shape made(const kernel::Result<kernel::Shape> &result) {
    if (!result)
        throw std::runtime_error(result.failure().reason);
    return *result;
}

// The number of the flat face that looks along `way`.
std::uint32_t face_looking(const kernel::Shape &shape, const kernel::Vec3 &way) {
    const auto parts = kernel::anatomy(shape);
    std::vector<std::uint32_t> all;
    for (std::size_t i = 1; parts && i <= parts->faces.size(); ++i)
        all.push_back(static_cast<std::uint32_t>(i));
    const auto faces = kernel::looks(shape, kernel::Part::face, all);
    for (std::size_t i = 0; faces && i < faces->size(); ++i) {
        const auto &d = (*faces)[i].direction;
        if ((*faces)[i].form == kernel::Form::flat && d && d->x * way.x + d->y * way.y + d->z * way.z > 0.9999)
            return all[i];
    }
    throw std::runtime_error("no such face");
}

// The lines of a face, as hc_take_cutting() makes them.
cutting::Flat flat_of(const kernel::Shape &shape, std::uint32_t face, std::vector<cutting::Piece> more = {}) {
    const auto flat = kernel::flat_face(shape, face);
    if (!flat)
        throw std::runtime_error(flat.failure().reason);
    const auto edges = kernel::face_edges(shape, face, flat->plane);
    if (!edges)
        throw std::runtime_error(edges.failure().reason);
    std::set<std::string> engraved;
    auto pieces = cutting::face_pieces(*edges, engraved);
    pieces.insert(pieces.end(), more.begin(), more.end());
    return cutting::arrange(std::move(pieces), std::move(engraved));
}

std::string dxf_of(const cutting::Flat &flat, cutting::DxfVersion version = cutting::DxfVersion::r2000) {
    std::vector<cutting::Operation> operations;
    for (std::size_t i = 0; i < flat.contours.size(); ++i)
        operations.push_back(cutting::proposed(flat, i));
    const auto all = cutting::make_cut_profiles({});
    return cutting::dxf_text(cutting::lay_out(flat, operations, cutting::check(flat, operations, 0)), *cutting::find_cut_profile(all, "plain"),
                             version, false);
}

// The lengths of the lines of a file, counter-clockwise round the one closed contour they make, from the longest.
std::vector<double> lengths_round(const readers::Dxf &dxf) {
    std::vector<std::pair<std::pair<double, double>, std::pair<double, double>>> lines;
    for (const auto &entity : dxf.entities)
        if (entity.type == "LINE")
            lines.push_back({{entity.number(10), entity.number(20)}, {entity.number(11), entity.number(21)}});
    if (lines.empty())
        return {};
    const auto same = [](std::pair<double, double> a, std::pair<double, double> b) { return std::hypot(a.first - b.first, a.second - b.second) < 1e-6; };
    std::vector<std::pair<double, double>> ring{lines.front().first, lines.front().second};
    lines.erase(lines.begin());
    while (!lines.empty()) {
        const auto next = std::find_if(lines.begin(), lines.end(), [&](const auto &l) { return same(l.first, ring.back()) || same(l.second, ring.back()); });
        if (next == lines.end())
            return {};
        ring.push_back(same(next->first, ring.back()) ? next->second : next->first);
        lines.erase(next);
    }
    ring.pop_back(); // the first point again
    double area = 0;
    for (std::size_t i = 0; i < ring.size(); ++i) {
        const auto &a = ring[i], &b = ring[(i + 1) % ring.size()];
        area += a.first * b.second - b.first * a.second;
    }
    if (area < 0)
        std::reverse(ring.begin(), ring.end());
    std::vector<double> lengths;
    for (std::size_t i = 0; i < ring.size(); ++i) {
        const auto &a = ring[i], &b = ring[(i + 1) % ring.size()];
        lengths.push_back(std::round(std::hypot(b.first - a.first, b.second - a.second) * 1000) / 1000);
    }
    std::rotate(lengths.begin(), std::max_element(lengths.begin(), lengths.end()), lengths.end());
    return lengths;
}

json::Value checked(const char *text, const char *definition) {
    const auto value = json::parse(text ? text : "null");
    EXPECT_TRUE(value) << (text ? text : "");
    if (!value)
        return {};
    EXPECT_EQ(schema::check(*value, *schema::definition(definition)).value_or(""), "") << text;
    return *value;
}

double number(const json::Value &value, const char *name) { return *value.member(name)->as<double>(); }

} // namespace

// R-XCH-010 TC-1: the plate as the kernel makes it; its holes are circles again, whatever pieces the kernel cut them into
TEST(cutting_files, a_plate_face_in_both_versions) {
    using kernel::Arc;
    using kernel::Line;
    const double s = 5 * (1 - std::numbers::sqrt2 / 2);
    const kernel::Outline outer{Line{{5, 0}, {95, 0}},   Arc{{95, 0}, {100 - s, s}, {100, 5}},       Line{{100, 5}, {100, 55}},
                                Arc{{100, 55}, {100 - s, 60 - s}, {95, 60}}, Line{{95, 60}, {5, 60}}, Arc{{5, 60}, {s, 60 - s}, {0, 55}},
                                Line{{0, 55}, {0, 5}},   Arc{{0, 5}, {s, s}, {5, 0}}};
    const auto plate = made(kernel::extrude(
        {.outer = outer, .holes = {{kernel::Circle{{20, 30}, 3}}, {kernel::Circle{{80, 30}, 3}}}, .plane = {}}, {0, 0, 1}, 5));
    const auto flat = flat_of(plate, face_looking(plate, {0, 0, 1}), {cutting::line({-20, 15}, {20, 15}, "mark")});
    for (const auto version : {cutting::DxfVersion::r2000, cutting::DxfVersion::r12}) {
        const auto dxf = readers::read_dxf(dxf_of(flat, version));
        ASSERT_TRUE(dxf.problems.empty()) << dxf.problems.front();
        EXPECT_EQ(dxf.header.at("$ACADVER").front(), version == cutting::DxfVersion::r12 ? "AC1009" : "AC1015");
        EXPECT_EQ(dxf.header.at("$INSUNITS").front(), "4");
        EXPECT_NEAR(std::stod(dxf.header.at("$EXTMAX")[0]), 100, 1e-6);
        EXPECT_NEAR(std::stod(dxf.header.at("$EXTMAX")[1]), 60, 1e-6);
        EXPECT_EQ(dxf.count("CUT", "LINE"), 4);
        EXPECT_EQ(dxf.count("CUT", "ARC"), 4);
        EXPECT_EQ(dxf.count("CUT", "CIRCLE"), 2);
        EXPECT_EQ(dxf.count("ENGRAVE", "LINE"), 1);
    }
}

// R-XCH-010 TC-3: seen from outside the part, at 0,0, flat
TEST(cutting_files, a_face_is_seen_from_outside) {
    using kernel::Line;
    const kernel::Outline l{Line{{0, 0}, {40, 0}},   Line{{40, 0}, {40, 10}}, Line{{40, 10}, {10, 10}},
                            Line{{10, 10}, {10, 30}}, Line{{10, 30}, {0, 30}}, Line{{0, 30}, {0, 0}}};
    const std::vector<double> as_drawn{40, 10, 30, 20, 10, 30}, mirrored{40, 30, 10, 20, 30, 10};
    const kernel::Vec3 slanted{0, -0.5, std::sqrt(3.0) / 2};
    struct Case {
        kernel::Plane plane;
        kernel::Vec3 looking;
        const std::vector<double> *expected;
    };
    for (const auto &one : {Case{{}, {0, 0, -1}, &mirrored}, Case{{}, {0, 0, 1}, &as_drawn},
                            Case{{.origin = {10, 20, 5}, .x_axis = {1, 0, 0}, .normal = slanted}, slanted, &as_drawn},
                            Case{{.origin = {10, 20, 5}, .x_axis = {1, 0, 0}, .normal = slanted}, {0, 0.5, -std::sqrt(3.0) / 2}, &mirrored}}) {
        const auto body = made(kernel::extrude({.outer = l, .holes = {}, .plane = one.plane}, one.plane.normal, 8));
        const auto dxf = readers::read_dxf(dxf_of(flat_of(body, face_looking(body, one.looking))));
        ASSERT_TRUE(dxf.problems.empty()) << dxf.problems.front();
        EXPECT_EQ(lengths_round(dxf), *one.expected);
        EXPECT_EQ(dxf.header.at("$EXTMIN"), (std::vector<std::string>{"0", "0", "0"}));
        for (const auto z : dxf.zs)
            EXPECT_EQ(z, 0);
    }
}

// R-XCH-010 C6: a recess in the face is engraved, a hole through it is cut
TEST(cutting_files, recesses_are_engraved) {
    auto plate = made(kernel::box(100, 60, 5));
    const auto pocket = made(kernel::moved(made(kernel::box(10, 4, 2)), {20, 20, 4}));
    plate = made(kernel::combine(kernel::Boolean::cut, plate, pocket));
    const auto through = made(kernel::moved(made(kernel::box(10, 4, 10)), {60, 20, -1}));
    plate = made(kernel::combine(kernel::Boolean::cut, plate, through));
    const auto flat = flat_of(plate, face_looking(plate, {0, 0, 1}));
    std::multiset<cutting::Role> roles;
    for (const auto &contour : flat.contours)
        roles.insert(contour.role);
    EXPECT_EQ(roles, (std::multiset<cutting::Role>{cutting::Role::outline, cutting::Role::hole, cutting::Role::engraving}));
}

namespace {

// The C interface with a sketch of four squares, with gaps of 0.0008, 0.008 and 0.4 mm and none, and one with a slot.
class Cutting : public testing::Test {
  protected:
    void SetUp() override {
        ASSERT_NE(context_.get(), nullptr);
        run(commands::part("Panel"));
        std::string entities;
        const double gaps[] = {0.0008, 0.008, 0.4, 0};
        for (int i = 0; i < 4; ++i) {
            const double x = i * 60.0;
            const std::vector<std::pair<double, double>> at{{x, 0}, {x + 50, 0}, {x + 50, 50}, {x, 50}, {x, gaps[i]}};
            for (std::size_t k = 0; k + 1 < at.size(); ++k)
                entities += line(at[k], at[k + 1]);
        }
        sketch(entities);
        std::string slot;
        const std::vector<std::pair<double, double>> plate{{0, 0}, {100, 0}, {100, 60}, {0, 60}, {0, 0}},
            narrow{{20, 20}, {30, 20}, {30, 20.15}, {20, 20.15}, {20, 20}};
        for (const auto *outline : {&plate, &narrow})
            for (std::size_t k = 0; k + 1 < outline->size(); ++k)
                slot += line((*outline)[k], (*outline)[k + 1]);
        sketch(slot);
    }

    void run(const std::string &command) { ASSERT_EQ(hc_execute(context_.get(), command.c_str(), nullptr), HC_OK) << hc_last_error(); }
    std::string line(std::pair<double, double> a, std::pair<double, double> b) {
        const auto n = [](double v) { return json::write(json::Value{v}); };
        const std::string comma = lines_++ ? "," : "";
        return comma + R"({"id":"line-)" + std::to_string(lines_) + R"(","kind":"line","start":[)" + n(a.first) +
               "," + n(a.second) + "],\"end\":[" + n(b.first) + "," + n(b.second) + "]}";
    }
    void sketch(const std::string &entities) {
        run(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" + entities +
                                             R"(],"constraints":[]})"));
        lines_ = 0;
    }

    hc_cutting *take(const std::string &sketch) {
        hc_cutting *taken = nullptr;
        EXPECT_EQ(hc_take_cutting(context_.get(), (R"({"sketch":")" + sketch + "\"}").c_str(), &taken), HC_OK) << hc_last_error();
        taken_.reset(taken);
        return taken;
    }
    json::Value check(const std::string &options = R"({"kerf":0})") {
        const char *report = nullptr;
        EXPECT_EQ(hc_check_cutting(taken_.get(), options.c_str(), &report), HC_OK) << hc_last_error();
        return checked(report, "cutting_report");
    }
    std::string options(const std::string &format, const std::string &more) const {
        return R"({"kerf":)" + more + R"(,"format":")" + format + R"(","path":)" + json::write(json::Value{folder_.path("part." + format)}) +
               R"(,"layers":{"cut":{"name":"CUT","colour":"#FF0000","width":0.025},"score":{"name":"SCORE","colour":"#0000FF","width":0.025},)"
               R"("engrave":{"name":"ENGRAVE","colour":"#000000","width":0.025}}})";
    }

    std::unique_ptr<hc_context, decltype(&hc_destroy)> context_{hc_create(), &hc_destroy};
    std::unique_ptr<hc_cutting, decltype(&hc_free_cutting)> taken_{nullptr, &hc_free_cutting};
    Temporary folder_;
    int lines_ = 0;
};

} // namespace

// R-XCH-012 TC-1 and C8: the file waits for the open lines to be confirmed, and the sketch stays as it was
TEST_F(Cutting, open_lines_wait_and_the_sketch_does_not_change) {
    take("sketch-1");
    auto report = check();
    EXPECT_EQ(number(report, "closed"), 2);
    EXPECT_EQ(number(report, "open"), 2);
    const auto &gaps = *report.member("gaps")->as<json::Array>();
    ASSERT_EQ(gaps.size(), 2U);
    EXPECT_NEAR(number(gaps[0], "size"), 0.008, 1e-9);
    EXPECT_NEAR(number(gaps[1], "size"), 0.4, 1e-9);

    EXPECT_EQ(hc_write_cutting(taken_.get(), options("dxf", "0").c_str()), HC_BAD_COMMAND);
    EXPECT_EQ(std::string(hc_last_error()), "2 open lines would be exported as it is: confirm it first.");
    EXPECT_FALSE(std::filesystem::exists(disk::native(folder_.path("part.dxf"))));

    const auto first = static_cast<int>(number(gaps[0], "index"));
    ASSERT_EQ(hc_close_cutting_gaps(taken_.get(), (R"({"gaps":[)" + std::to_string(first) + "]}").c_str()), HC_OK) << hc_last_error();
    report = check();
    EXPECT_EQ(number(report, "closed"), 3);
    EXPECT_EQ(number(report, "open"), 1);
    EXPECT_EQ(hc_close_cutting_gaps(taken_.get(), R"({"gaps":[7]})"), HC_BAD_ARGUMENT);

    auto confirmed = options("dxf", "0");
    confirmed.insert(confirmed.size() - 1, R"(,"openConfirmed":true)");
    ASSERT_EQ(hc_write_cutting(taken_.get(), confirmed.c_str()), HC_OK) << hc_last_error();
    const auto dxf = readers::read_dxf(bytes_of(folder_.path("part.dxf")));
    EXPECT_TRUE(dxf.problems.empty()) << dxf.problems.front();
    EXPECT_EQ(dxf.count("CUT", "LINE"), 17); // the four squares and the line that closed the 0.008 mm gap

    take("sketch-1"); // taken again from the model: still four squares with their gaps
    report = check();
    EXPECT_EQ(number(report, "closed"), 2);
    EXPECT_EQ(number(report, "open"), 2);
}

// R-XCH-012 TC-3 and C6: refused with the reason, written when the slot is left out
TEST_F(Cutting, a_slot_narrower_than_the_cut_is_refused) {
    take("sketch-2");
    const auto report = check(R"({"kerf":0.2})");
    const auto &troubles = *report.member("troubles")->as<json::Array>();
    ASSERT_EQ(troubles.size(), 1U);
    EXPECT_EQ(*troubles[0].member("reason")->as<std::string>(), "Hole 1: the 0.15 mm slot is narrower than the cut.");
    EXPECT_EQ(hc_write_cutting(taken_.get(), options("svg", "0.2").c_str()), HC_BAD_COMMAND);
    EXPECT_EQ(std::string(hc_last_error()), "Hole 1: the 0.15 mm slot is narrower than the cut.");

    std::string key;
    for (const auto &contour : *report.member("contours")->as<json::Array>())
        if (*contour.member("name")->as<std::string>() == "Hole 1")
            key = *contour.member("key")->as<std::string>();
    auto without = options("svg", "0.2");
    without.insert(without.size() - 1, R"(,"operations":{)" + json::write(json::Value{key}) + R"(:"leave_out"})");
    ASSERT_EQ(hc_write_cutting(taken_.get(), without.c_str()), HC_OK) << hc_last_error();
    const auto svg = readers::XmlReader(bytes_of(folder_.path("part.svg"))).read();
    EXPECT_EQ(svg.at("width"), "100.2mm");
    EXPECT_EQ(svg.all("path").size(), 1U);
}

TEST_F(Cutting, requests_that_cannot_be_met) {
    hc_cutting *taken = nullptr;
    EXPECT_EQ(hc_take_cutting(context_.get(), R"({"sketch":"sketch-9"})", &taken), HC_NOT_FOUND);
    EXPECT_EQ(hc_take_cutting(context_.get(), R"({"body":"extrude-9","face":1})", &taken), HC_NOT_FOUND);
    EXPECT_EQ(hc_take_cutting(context_.get(), R"({"sketch":"sketch-1","face":1})", &taken), HC_BAD_ARGUMENT);
    EXPECT_EQ(taken, nullptr);
    take("sketch-1");
    EXPECT_EQ(hc_check_cutting(taken_.get(), R"({"kerf":-1})", nullptr), HC_BAD_ARGUMENT);
    const auto report = check();
    std::string out;
    for (const auto &contour : *report.member("contours")->as<json::Array>())
        out += (out.empty() ? "" : ",") + json::write(*contour.member("key")) + R"(:"leave_out")";
    auto options_out = options("dxf", "0");
    options_out.insert(options_out.size() - 1, R"(,"openConfirmed":true,"operations":{)" + out + "}");
    EXPECT_EQ(hc_write_cutting(taken_.get(), options_out.c_str()), HC_BAD_COMMAND);
    EXPECT_EQ(std::string(hc_last_error()), "There is nothing to export: every line is left out.");
}

// R-XCH-010 C1: a face of a body through the C interface
TEST(cutting_files, a_body_face_through_the_c_interface) {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};
    ASSERT_EQ(hc_execute(context.get(), commands::part("Box").c_str(), nullptr), HC_OK);
    ASSERT_EQ(hc_execute(context.get(), commands::extrude("part-1", 30, 20, 5).c_str(), nullptr), HC_OK);
    ASSERT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK) << hc_last_error();
    hc_cutting *taken = nullptr;
    ASSERT_EQ(hc_take_cutting(context.get(), R"({"body":"extrude-1","face":1})", &taken), HC_OK) << hc_last_error();
    std::unique_ptr<hc_cutting, decltype(&hc_free_cutting)> held{taken, &hc_free_cutting};
    const char *text = nullptr;
    ASSERT_EQ(hc_check_cutting(taken, R"({"kerf":0})", &text), HC_OK);
    const auto report = checked(text, "cutting_report");
    EXPECT_EQ(number(report, "closed"), 1);
    EXPECT_EQ(*(*report.member("contours")->as<json::Array>())[0].member("role")->as<std::string>(), "outline");
    EXPECT_EQ(hc_take_cutting(context.get(), R"({"body":"extrude-1","face":99})", &taken), HC_NOT_FOUND);
}

// R-XCH-013 C2, C3: the space's profiles beside the built-in ones; a broken file is named and left out
TEST(cutting_files, profiles_of_a_space) {
    Temporary space;
    std::filesystem::create_directories(space.folder() / "cutting");
    put(disk::utf8(space.folder() / "cutting" / "c00.json"),
        R"({"id":"space-laser","name":"Space laser","format":"svg","kerf":0.1,"layers":{"cut":{"name":"C00","colour":"#FF0000","width":0.01},)"
           R"("score":{"name":"C01","colour":"#0000FF","width":0.01},"engrave":{"name":"C02","colour":"#000000","width":0.01}}})");
    put(disk::utf8(space.folder() / "cutting" / "broken.json"), "{");
    std::unique_ptr<hc_cut_profiles, decltype(&hc_free_cut_profiles)> profiles{hc_load_cut_profiles(disk::utf8(space.folder()).c_str()),
                                                                                &hc_free_cut_profiles};
    ASSERT_NE(profiles.get(), nullptr);
    const auto read = checked(hc_cut_profiles_text(profiles.get()), "cut_profiles");
    const auto &all = *read.member("profiles")->as<json::Array>();
    ASSERT_EQ(all.size(), 3U);
    EXPECT_EQ(*all[2].member("owner")->as<std::string>(), "space");
    EXPECT_EQ(*all[2].member("layers")->member("cut")->member("name")->as<std::string>(), "C00");
    EXPECT_EQ(read.member("problems")->as<json::Array>()->size(), 1U);

    std::unique_ptr<hc_cut_profiles, decltype(&hc_free_cut_profiles)> built_in{hc_load_cut_profiles(nullptr), &hc_free_cut_profiles};
    EXPECT_EQ(checked(hc_cut_profiles_text(built_in.get()), "cut_profiles").member("profiles")->as<json::Array>()->size(), 2U);
}
