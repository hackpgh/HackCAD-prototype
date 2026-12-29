// The electronic parts of the library: pins, footprint and body (R-ELEC-008 C4, R-ELEC-011 C3).
#include "library_work.h"

#include "core/library/electronic.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <set>
#include <string>
#include <variant>
#include <vector>

using namespace library_work;

namespace {

/** The refusal of the button's file with its `electronic` changed. */
std::string refused(const std::function<void(json::Object &)> &change) {
    return refusal_of(changed(builtin("tactile-button"), [&](json::Value &file) { change(std::get<json::Object>(at(file, "electronic").content)); }));
}

json::Value parsed(const char *text) { return json::parse(text).value(); }

} // namespace

// R-ELEC-008 TC-2 (C4, C11): every part on the shelves Boards, Components, Controls and Power has pads and a dated source, and no two of its
// pins share a number.
TEST(library_electronic, every_electronic_part_has_a_footprint) {
    std::set<std::string> shelves;
    for (const auto &part : library::builtin_library().parts) {
        const bool shelf = part.shelf == "boards" || part.shelf == "controls" || part.shelf == "power" || part.shelf == "components";
        EXPECT_EQ(part.electronic.has_value(), shelf) << part.id;
        if (!part.electronic)
            continue;
        SCOPED_TRACE(part.id);
        shelves.insert(part.shelf);
        EXPECT_FALSE(part.electronic->pads.empty());
        EXPECT_NE(part.source.find("checked 20"), std::string::npos) << part.source;
        std::set<std::string> numbers;
        for (const auto &pin : part.electronic->pins)
            EXPECT_TRUE(numbers.insert(pin.number).second) << pin.number;
        EXPECT_GE(part.electronic->outline.size(), 4U);
    }
    EXPECT_EQ(shelves.size(), 4U);
}

// R-ELEC-011 C3: the body stands on the board, as high as the footprint says.
TEST(library_electronic, bodies_stand_on_the_board) {
    for (const auto &part : library::builtin_library().parts) {
        if (!part.electronic)
            continue;
        SCOPED_TRACE(part.id);
        const auto body = measures(solid(part, ""));
        EXPECT_NEAR(body.low.z, 0, 0.001);
        if (part.electronic->height)
            EXPECT_NEAR(body.high.z, *part.electronic->height, 0.001);
        double right = -1000, top = -1000;
        for (const auto &corner : part.electronic->outline) {
            right = std::max(right, corner.x);
            top = std::max(top, corner.y);
        }
        for (const auto &line : part.electronic->marks)
            for (const auto &point : line)
                right = std::max(right, point.x);
        EXPECT_NEAR(body.high.x, right, 0.3);
        EXPECT_NEAR(body.high.y, top, 0.05);
    }
}

// The rows of the Arduino Nano are 15.24 mm apart with 15 holes each (its data sheet, page 11).
TEST(library_electronic, the_nano_has_two_rows_of_fifteen) {
    const auto &nano = *builtin("arduino-nano").electronic;
    ASSERT_EQ(nano.pads.size(), 30U);
    const auto pad = [&](const std::string &pin) { return *std::ranges::find(nano.pads, pin, &library::Pad::pin); };
    EXPECT_DOUBLE_EQ(pad("D12").at.x - pad("D13").at.x, 15.24);
    EXPECT_NEAR(pad("D13").at.y - pad("VIN").at.y, 35.56, 1e-9);
    EXPECT_DOUBLE_EQ(pad("D9").hole_width, 1.0);
}

TEST(library_electronic, faults_are_refused_with_their_reasons) {
    EXPECT_NE(refused([](json::Object &part) { part["prefix"] = {std::string("9")}; }).find("prefix"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["colour"] = {1.0}; }).find("colour"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pins"] = parsed(R"([{"number":"1"},{"number":"1"}])"); }).find("Two pins"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pins"] = parsed(R"([{"number":"1"},{"number":"2"},{"number":"3"}])"); }).find("no pad"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pads"] = parsed(R"([{"pin":"7","at":[0,0],"size":[2,2],"shape":"round"}])"); }).find("\"7\""), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pads"] = parsed(R"([{"pin":"1","at":[0,0],"size":[2,2],"shape":"round","hole":[2,2]}])"); }).find("smaller"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["outline"] = parsed("[[0,0],[1,1]]"); }).find("outline"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["height"] = {-1.0}; }).find("height"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["leads"] = parsed(R"({"shortest":9,"longest":5})"); }).find("two pads"), std::string::npos);
    const auto three = changed(builtin("potentiometer"), [](json::Value &file) {
        std::get<json::Object>(at(file, "electronic").content)["leads"] = parsed(R"({"shortest":5,"longest":9})");
    });
    EXPECT_NE(refusal_of(three).find("two pads"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["edge"] = {true}; }).find("port"), std::string::npos);
}

// How far the bent leads of the parts with two leads reach on a grid of holes (R-ELEC-004 C4), and no others.
TEST(library_electronic, bent_leads_say_how_far_they_reach) {
    std::set<std::string> bent;
    for (const auto &part : library::builtin_library().parts)
        if (part.electronic && part.electronic->leads) {
            bent.insert(part.id);
            EXPECT_LT(part.electronic->leads->shortest, part.electronic->leads->longest) << part.id;
        }
    EXPECT_EQ(bent, (std::set<std::string>{"led-red", "photoresistor", "resistor"}));
    EXPECT_DOUBLE_EQ(builtin("resistor").electronic->leads->shortest, 5.08);
    EXPECT_DOUBLE_EQ(builtin("resistor").electronic->leads->longest, 30.48);
}
