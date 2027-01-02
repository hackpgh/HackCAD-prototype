// A display that a member measures (R-ELEC-038): where its picture is, which readings cannot be, and the part that comes out of it.
#include "core/electronics/modules.h"
#include "core/json.h"
#include "core/library/electronic.h"
#include "core/library/part.h"
#include "core/schema.h"
#include "hackcad/hc_api.h"
#include "hackcad/hc_library.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "library_work.h"

namespace {

using namespace library_work;

const std::vector<std::pair<std::string, double>> READINGS = {{"width", 121}, {"height", 76}, {"thickness", 8}, {"pictureWidth", 108}, {"pictureHeight", 65}, {"left", 8.6}, {"top", 4.1}};

// The first `count` readings of V1, and whatever replaces one of them.
json::Value described(std::size_t count = 7, const std::string &more = "{}") {
    json::Object given{{"name", {std::string("My display")}}, {"date", {std::string("2027-01-01")}}};
    for (std::size_t i = 0; i < count; ++i)
        given[READINGS[i].first] = {READINGS[i].second};
    const auto change = *json::parse(more);
    for (const auto &[name, value] : *change.as<json::Object>())
        given[name] = value;
    return {std::move(given)};
}

// The answer of the C interface, which must fit the schema.
json::Value answer_to(const json::Value &given) {
    const char *text = nullptr;
    EXPECT_EQ(hc_measured_display(json::write(given).c_str(), &text), HC_OK) << hc_last_error();
    auto answer = json::parse(text ? text : "").value_or(json::Value{});
    EXPECT_EQ(schema::check(answer, *schema::definition("measured_display_answer")).value_or(""), "") << json::write(answer);
    return answer;
}

std::string text_of(const json::Value &answer, const char *name) { return *answer.member(name)->as<std::string>(); }
double number_of(const json::Value &answer, const char *name) { return *answer.member(name)->as<double>(); }

// What is wrong, as `kind field amount`; empty when nothing is.
std::string fault_of(const std::string &more, std::size_t count = 7) {
    const auto answer = answer_to(described(count, more));
    const auto *fault = answer.member("fault");
    if (!fault)
        return {};
    EXPECT_EQ(text_of(answer, "file"), "");
    EXPECT_FALSE(answer.member("right"));
    return text_of(*fault, "kind") + " " + text_of(*fault, "field") + " " + std::to_string(std::lround(number_of(*fault, "amount") * 100));
}

} // namespace

// R-ELEC-038 TC-1
TEST(library_display, seven_readings_say_where_the_picture_is) {
    const auto answer = answer_to(described());
    EXPECT_EQ(text_of(answer, "missing"), "");
    EXPECT_NEAR(number_of(answer, "right"), 2.1, 1e-9);
    EXPECT_NEAR(number_of(answer, "up"), 1.4, 1e-9);

    const auto read = library::read_part(text_of(answer, "file"));
    if (const auto *refused = std::get_if<core::Refusal>(&read))
        FAIL() << refused->reason;
    const auto &part = std::get<library::Part>(read);
    EXPECT_EQ(part.name, "My display");
    EXPECT_EQ(part.source, "Measured by me, 2027-01-01");
    EXPECT_EQ(part.shelf, "boards");
    ASSERT_TRUE(part.electronic && part.electronic->picture);
    EXPECT_NEAR(part.electronic->picture->width, 108, 1e-9);
    EXPECT_NEAR(part.electronic->picture->height, 65, 1e-9);
    const auto middle = part.electronic->picture_middle();
    EXPECT_NEAR(middle.x, 2.1, 1e-9);
    EXPECT_NEAR(middle.y, 1.4, 1e-9);
    EXPECT_NEAR(measures(solid(part, "")).volume, 121.0 * 76 * 8, 0.01);
}

// R-ELEC-038 TC-1: C1
TEST(library_display, every_built_in_display_has_its_picture_inside_it) {
    int displays = 0;
    for (const auto &part : library::builtin_library().parts) {
        const bool called = std::ranges::find(part.tags, "display") != part.tags.end();
        ASSERT_EQ(called, part.electronic && part.electronic->picture.has_value()) << part.id;
        if (!called)
            continue;
        ++displays;
        const auto [left, right] = std::ranges::minmax(part.electronic->outline, {}, &kernel::Point2::x);
        const auto [low, high] = std::ranges::minmax(part.electronic->outline, {}, &kernel::Point2::y);
        EXPECT_EQ(library::off_the_display(*part.electronic->picture, right.x - left.x, high.y - low.y), "") << part.id;
        EXPECT_NE(part.source.find("checked 20"), std::string::npos) << part.id;
    }
    EXPECT_EQ(displays, 3);
}

// C3: the next reading that is missing, one after the other
TEST(library_display, asks_for_one_reading_after_the_other) {
    for (std::size_t i = 0; i < READINGS.size(); ++i) {
        const auto answer = answer_to(described(i));
        EXPECT_EQ(text_of(answer, "missing"), READINGS[i].first);
        EXPECT_EQ(text_of(answer, "file"), "");
        EXPECT_FALSE(answer.member("fault"));
    }
    EXPECT_EQ(text_of(answer_to(described(7, R"({"name":" "})")), "missing"), "name");
}

// C5
TEST(library_display, refuses_a_picture_larger_than_the_display_or_past_its_edge) {
    EXPECT_EQ(fault_of("{}"), "");
    EXPECT_EQ(fault_of(R"({"pictureWidth":125})"), "wider pictureWidth 12100");
    EXPECT_EQ(fault_of("{\"pictureWidth\":125}", 4), "wider pictureWidth 12100");
    EXPECT_EQ(fault_of(R"({"pictureHeight":76.5})"), "higher pictureHeight 7600");
    EXPECT_EQ(fault_of(R"({"left":16})"), "right left 300");
    EXPECT_EQ(fault_of(R"({"top":11.25})"), "bottom top 25");
    EXPECT_EQ(fault_of(R"({"width":0})"), "nothing width 0");
    EXPECT_EQ(fault_of(R"({"thickness":-1})"), "nothing thickness 0");
    EXPECT_EQ(fault_of(R"({"left":-0.5})"), "negative left 0");
    EXPECT_EQ(fault_of(R"({"left":0,"top":0})"), "") << "a picture may begin at the edge";
    EXPECT_EQ(fault_of(R"({"left":13,"top":11})"), "") << "and may end there";
}

// C1: a part file from elsewhere
TEST(library_display, a_part_with_a_picture_outside_it_is_refused) {
    auto file = text_of(answer_to(described()), "file");
    const auto at = file.find("2.1");
    ASSERT_NE(at, std::string::npos);
    file.replace(at, 3, "9.9");
    const auto read = library::read_part(file);
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(read));
    EXPECT_NE(std::get<core::Refusal>(read).reason.find("picture"), std::string::npos);
}
