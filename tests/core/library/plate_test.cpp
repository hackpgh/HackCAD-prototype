// A plate that a member measures (R-LIB-016 C3 to C6): what is missing, what is wrong, and the part that comes out of it.
#include "core/library/plate.h"

#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/library/build.h"
#include "hackcad/hc_api.h"
#include "hackcad/hc_library.h"

#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "library_work.h"

namespace {

using namespace library_work;

constexpr double INCH = 25.4;

// Measures in inches as the schema has them in mm; `more` replaces or adds, a null takes away.
json::Value described(const std::string &more = "{}") {
    json::Object given{{"shape", {std::string("round")}}, {"count", {4.0}}, {"name", {std::string("My router plate")}},
                       {"date", {std::string("2026-12-28")}}, {"diameter", {6 * INCH}}, {"thickness", {0.25 * INCH}},
                       {"hole", {0.25 * INCH}}, {"circle", {5.5 * INCH}}};
    const auto change = *json::parse(more);
    for (const auto &[name, value] : *change.as<json::Object>()) {
        if (value.as<std::monostate>())
            given.erase(name);
        else
            given[name] = value;
    }
    return {std::move(given)};
}

// The answer of the C interface.
json::Value answer_to(const std::string &more = "{}") {
    const char *text = nullptr;
    EXPECT_EQ(hc_measured_plate(json::write(described(more)).c_str(), &text), HC_OK) << hc_last_error();
    return json::parse(text ? text : "").value_or(json::Value{});
}

std::string text_of(const json::Value &answer, const char *name) { return *answer.member(name)->as<std::string>(); }

library::Part part_of(const json::Value &answer) {
    auto read = library::read_part(text_of(answer, "file"));
    if (const auto *refusal = std::get_if<core::Refusal>(&read))
        throw std::runtime_error(refusal->reason);
    return std::get<library::Part>(std::move(read));
}

} // namespace

// TC-2: a round 6 in plate with four 1/4 in holes, 5 3/4 in from edge to edge.
TEST(library_plate, round_plate_measured_from_edge_to_edge) {
    const auto answer = answer_to(R"({"edgeToEdge":true,"circle":146.05})");
    EXPECT_EQ(text_of(answer, "missing"), "");
    EXPECT_EQ(text_of(answer, "problem"), "");
    EXPECT_NEAR(*answer.member("circle")->as<double>(), 5.5 * INCH, 1e-6);
    const auto part = part_of(answer);
    EXPECT_EQ(part.name, "My router plate");
    EXPECT_EQ(part.source, "Measured by me, 2026-12-28");
    EXPECT_EQ(part.shelf, library::ROUTER_SHELF);

    const auto shape = solid(part, "");
    const double r = 3 * INCH, hole = 0.125 * INCH;
    EXPECT_NEAR(measures(shape).volume, std::numbers::pi * (r * r - 4 * hole * hole) * 0.25 * INCH, 0.01);

    // the same places as the listed base of TC-1
    const auto mine = library::round_holes_of(part, ""), listed = library::round_holes_of(builtin("router-base-milwaukee"), "");
    ASSERT_EQ(mine.size(), 4u);
    ASSERT_GE(listed.size(), 4u);
    for (std::size_t i = 0; i < 4; ++i) {
        EXPECT_NEAR(mine[i].x, listed[i].x, 1e-6);
        EXPECT_NEAR(mine[i].y, listed[i].y, 1e-6);
        EXPECT_NEAR(std::hypot(mine[i].x, mine[i].y), 69.85, 1e-6);
        EXPECT_NEAR(mine[i].diameter, 6.35, 1e-6);
    }
}

// TC-3: without a hole size there is no part and the hole size is named; holes outside the plate are marked.
TEST(library_plate, names_what_is_missing_and_marks_what_is_outside) {
    const auto unsized = answer_to(R"({"hole":null})");
    EXPECT_EQ(text_of(unsized, "missing"), "hole");
    EXPECT_EQ(text_of(unsized, "file"), "");

    const auto wide = answer_to(R"({"circle":165.1})");
    EXPECT_EQ(text_of(wide, "missing"), "");
    EXPECT_EQ(text_of(wide, "file"), "");
    const auto &holes = *wide.member("holes")->as<json::Array>();
    ASSERT_EQ(holes.size(), 4u);
    for (const auto &hole : holes)
        EXPECT_TRUE(*hole.member("outside")->as<bool>());
}

// C3, C5: the measures are asked for in the order of the numbers in the picture.
TEST(library_plate, asks_in_order) {
    EXPECT_EQ(text_of(answer_to(R"({"diameter":null,"thickness":null,"hole":null,"circle":null})"), "missing"), "diameter");
    EXPECT_EQ(text_of(answer_to(R"({"thickness":null,"hole":null,"circle":null})"), "missing"), "thickness");
    EXPECT_EQ(text_of(answer_to(R"({"hole":null,"circle":null})"), "missing"), "hole");
    EXPECT_EQ(text_of(answer_to(R"({"circle":null})"), "missing"), "circle");
    EXPECT_EQ(text_of(answer_to(R"({"name":""})"), "missing"), "name");
    EXPECT_EQ(text_of(answer_to(R"({"shape":"rectangular"})"), "missing"), "width");
    EXPECT_EQ(text_of(answer_to(R"({"shape":"rectangular","width":200,"height":200})"), "missing"), "corner");
    const auto placed = answer_to(R"({"byPlace":true,"count":3,"places":[{"x":50,"y":50},{"x":-50}]})");
    EXPECT_EQ(text_of(placed, "missing"), "y");
    EXPECT_EQ(*placed.member("missingHole")->as<double>(), 2);
    EXPECT_EQ(placed.member("holes")->as<json::Array>()->size(), 1u) << "what is known is drawn";
}

// C3: a rectangular plate with holes by X and Y, rounded corners and an opening.
TEST(library_plate, rectangular_plate_by_places) {
    const auto answer = answer_to(
        R"({"shape":"rectangular","width":200,"height":150,"corner":10,"thickness":10,"hole":6,"opening":40,"byPlace":true,"count":3,
            "places":[{"x":60,"y":50},{"x":-60,"y":50},{"x":0,"y":-55}]})");
    ASSERT_NE(text_of(answer, "file"), "") << json::write(answer);
    const auto shape = solid(part_of(answer), "");
    const auto pi = std::numbers::pi;
    EXPECT_NEAR(measures(shape).volume, 10 * (200 * 150 - (4 - pi) * 100 - 3 * pi * 9 - pi * 400), 0.01);
    // a hole in the round of a corner is outside though it is within the width and height
    const auto corner = answer_to(
        R"({"shape":"rectangular","width":200,"height":150,"corner":40,"thickness":10,"hole":6,"byPlace":true,"count":1,"places":[{"x":94,"y":69}]})");
    EXPECT_TRUE(*corner.member("holes")->as<json::Array>()->front().member("outside")->as<bool>());
    // square corners are a radius of 0
    EXPECT_NO_THROW(solid(part_of(answer_to(R"({"shape":"rectangular","width":200,"height":200,"corner":0})")), ""));
}

TEST(library_plate, says_what_cannot_be) {
    const auto problem = [](const std::string &more) {
        const auto answer = answer_to(more);
        EXPECT_EQ(text_of(answer, "file"), "") << more;
        return text_of(answer, "problem");
    };
    EXPECT_EQ(problem(R"({"thickness":0})"), "A measure must be more than 0.");
    EXPECT_EQ(problem(R"({"count":3,"edgeToEdge":true})"),
              "Only an even number of holes has two opposite ones: measure the bolt circle itself, or X and Y.");
    EXPECT_EQ(problem(R"({"edgeToEdge":true,"circle":5})"), "The distance from edge to edge is no longer than the hole is wide.");
    EXPECT_EQ(problem(R"({"shape":"rectangular","width":200,"height":200,"corner":101})"), "The corner radius is larger than half the plate.");
    EXPECT_EQ(problem(R"({"opening":160})"), "The centre opening is larger than the plate.");
    EXPECT_EQ(problem(R"({"opening":138})"), "A screw hole runs into the centre opening.");
    EXPECT_EQ(problem(R"({"circle":4})"), "A screw hole lies in the middle of the plate, where the bit goes.");
    EXPECT_EQ(problem(R"({"count":12,"circle":20})"), "Two screw holes run into each other.");
}

TEST(library_plate, refuses_what_is_not_a_description) {
    const char *text = nullptr;
    EXPECT_EQ(hc_measured_plate(nullptr, &text), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_measured_plate("{", &text), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_measured_plate(json::write(described(R"({"count":13})")).c_str(), &text), HC_BAD_ARGUMENT) << "at most 12 holes";
    EXPECT_EQ(hc_measured_plate(json::write(described(R"({"count":null})")).c_str(), &text), HC_BAD_ARGUMENT);
    EXPECT_EQ(text, nullptr);
}
