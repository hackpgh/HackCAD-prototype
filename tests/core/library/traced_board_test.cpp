// A board that somebody traces on a photo (R-ELEC-039): what the ruler, the corners and the typed length come to in millimetres.
#include "core/json.h"
#include "core/schema.h"
#include "hackcad/hc_api.h"
#include "hackcad/hc_library.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace {

using json::Array;
using json::Object;
using json::Value;

struct Spot {
    double x = 0, y = 0;
};

Value point(const Spot &at) { return {Object{{"x", {at.x}}, {"y", {at.y}}}}; }

const std::vector<Spot> CORNERS = {{100, 100}, {1086, 100}, {1086, 790}, {100, 790}}; // 986 x 690 pixels

/** A trace with a ruler of 500 pixels that is `length` mm long there. */
struct Trace {
    Object all{{"ruler", {Object{{"from", point({100, 900})}, {"to", point({600, 900})}, {"length", {50.0}}}}}};

    Trace &corners(const std::vector<Spot> &at) {
        Array list;
        for (const auto &one : at)
            list.push_back(point(one));
        return set("corners", {std::move(list)});
    }
    Trace &hole(const Spot &at, double diameter) { return add("holes", {Object{{"at", point(at)}, {"diameter", {diameter}}}}); }
    Trace &port(const Spot &from, const Spot &to) { return add("ports", {Object{{"from", point(from)}, {"to", point(to)}}}); }
    Trace &true_length(double length) { return set("trueLength", {length}); }
    Trace &set(const std::string &name, Value value) {
        all.insert_or_assign(name, std::move(value));
        return *this;
    }
    Trace &add(const std::string &name, Value one) {
        auto &list = all[name];
        if (!list.as<Array>())
            list = {Array{}};
        std::get<Array>(list.content).push_back(std::move(one));
        return *this;
    }
};

Value answer_to(const Trace &trace) {
    const char *text = nullptr;
    EXPECT_EQ(hc_traced_board(json::write({trace.all}).c_str(), &text), HC_OK) << hc_last_error();
    auto answer = *json::parse(text ? text : "{}");
    EXPECT_FALSE(schema::check(answer, *schema::definition("traced_board_answer"))) << json::write(answer);
    return answer;
}

std::string word(const Value &from, const char *name) { return from.member(name) ? *from.member(name)->as<std::string>() : std::string(); }
double number(const Value &from, const char *name) { return from.member(name) ? *from.member(name)->as<double>() : std::nan(""); }
const Value &one(const Value &board, const char *list, std::size_t i) { return board.member(list)->as<Array>()->at(i); }

std::vector<Spot> turned(std::vector<Spot> spots, double degrees, const Spot &about = {600, 450}) {
    const double turn = degrees * std::numbers::pi / 180;
    for (auto &spot : spots) {
        const double x = spot.x - about.x, y = spot.y - about.y;
        spot = {about.x + x * std::cos(turn) - y * std::sin(turn), about.y + x * std::sin(turn) + y * std::cos(turn)};
    }
    return spots;
}

} // namespace

// R-ELEC-039 TC-1
TEST(library_traced_board, the_ruler_gives_the_scale_and_the_typed_length_the_board) {
    const auto early = answer_to({Object{{"corners", {Array{point({100, 100})}}}}});
    EXPECT_EQ(word(early, "problem"), "Mark the ruler first."); // C2

    EXPECT_NEAR(number(answer_to({}), "scale"), 0.1, 1e-12);
    EXPECT_EQ(word(answer_to({}), "missing"), "corners");

    // The upper edge leans by 1.2 degrees about its middle and is made exact (C3).
    const double rise = 493 * std::tan(1.2 * std::numbers::pi / 180);
    auto trace = Trace().corners({{100, 100 + rise}, {1086, 100 - rise}, {1086, 790}, {100, 790}}).hole({140, 750}, 30);
    const auto traced = answer_to(trace);
    EXPECT_EQ(word(traced, "missing"), "trueLength");
    EXPECT_NEAR(number(traced, "traced"), 98.6, 1e-9);
    EXPECT_FALSE(traced.member("board"));

    const auto answer = answer_to(trace.true_length(100));
    const auto &board = *answer.member("board");
    EXPECT_EQ(word(answer, "missing"), "");
    EXPECT_EQ(number(board, "length"), 100); // C4: exactly
    EXPECT_NEAR(number(board, "width"), 69.98, 1e-9);
    EXPECT_NEAR(number(one(board, "holes", 0), "x"), 4.06, 1e-9);
    EXPECT_NEAR(number(one(board, "holes", 0), "y"), 4.06, 1e-9);
    EXPECT_NEAR(number(one(board, "holes", 0), "diameter"), 3.04, 1e-9);
    EXPECT_FALSE(*answer.member("tilted")->as<bool>()); // 1.4 % apart
    for (std::size_t i = 0; i < 4; ++i) {
        const auto &corner = answer.member("outline")->as<Array>()->at(i);
        EXPECT_NEAR(number(corner, "x"), i == 0 || i == 3 ? 100 : 1086, 1e-6);
        EXPECT_NEAR(number(corner, "y"), i < 2 ? 790 : 100, 1e-6);
    }
}

// R-ELEC-039.C5
TEST(library_traced_board, a_ruler_that_disagrees_is_told_and_the_typed_length_counts) {
    for (const auto &[length, tilted] : std::vector<std::pair<double, bool>>{{101.5, false}, {101.6, true}, {95.7, false}, {95.6, true}, {103.5, true}}) {
        const auto answer = answer_to(Trace().corners(CORNERS).true_length(length));
        EXPECT_EQ(*answer.member("tilted")->as<bool>(), tilted) << length;
        EXPECT_EQ(number(*answer.member("board"), "length"), length);
    }
}

// R-ELEC-039.C3
TEST(library_traced_board, a_board_that_lies_askew_is_turned_level_and_a_slanted_one_is_refused) {
    for (const double degrees : {-20.0, 7.0, 30.0}) {
        const auto spots = turned({CORNERS[2], CORNERS[0], CORNERS[1], CORNERS[3], {140, 750}}, degrees); // clicked in no order
        const auto answer = answer_to(Trace().corners({spots[0], spots[1], spots[2], spots[3]}).hole(spots[4], 30).true_length(98.6));
        ASSERT_TRUE(answer.member("board")) << json::write(answer);
        const auto &board = *answer.member("board");
        EXPECT_NEAR(number(board, "width"), 69, 1e-9) << degrees;
        EXPECT_NEAR(number(one(board, "holes", 0), "x"), 4, 1e-9);
        EXPECT_NEAR(number(one(board, "holes", 0), "y"), 4, 1e-9);
    }
    const auto slanted = answer_to(Trace().corners({{100, 100}, {1086, 100}, {1186, 790}, {0, 790}}).true_length(100));
    EXPECT_NE(word(slanted, "problem").find("not square"), std::string::npos) << json::write(slanted);
    EXPECT_FALSE(slanted.member("board"));
}

// R-ELEC-039.C3
TEST(library_traced_board, a_port_goes_to_the_edge_it_is_at) {
    const auto answer = answer_to(Trace().corners(CORNERS).port({90, 400}, {160, 490}).port({543, 770}, {643, 800}).port({1040, 300}, {1100, 360}).port({200, 95}, {300, 130}).true_length(98.6));
    const auto &board = *answer.member("board");
    const std::vector<std::tuple<std::string, double, double>> expected{{"left", 34.5, 9}, {"front", 49.3, 10}, {"right", 46, 6}, {"back", 15, 10}};
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto &[edge, distance, width] = expected[i];
        EXPECT_EQ(word(one(board, "ports", i), "edge"), edge);
        EXPECT_NEAR(number(one(board, "ports", i), "distance"), distance, 1e-9) << edge;
        EXPECT_NEAR(number(one(board, "ports", i), "width"), width, 1e-9) << edge;
    }
}

TEST(library_traced_board, what_cannot_be_is_said_in_words) {
    const auto problem = [](const Trace &trace) { return word(answer_to(trace), "problem"); };
    EXPECT_EQ(problem(Trace().corners(CORNERS).hole({50, 400}, 30)), "Hole 1 is not on the board.");
    EXPECT_EQ(problem(Trace().corners({{100, 100}, {105, 100}, {105, 700}, {100, 700}})), "The outline is too small to measure by.");
    EXPECT_NE(problem(Trace().corners({{100, 100}, {100, 100}, {600, 700}, {100, 700}})), "");
    EXPECT_EQ(problem(Trace().corners({CORNERS[0], CORNERS[1], CORNERS[2], CORNERS[3], {5, 5}})), "A board has four corners.");
    EXPECT_EQ(problem(Trace().set("ruler", {Object{{"from", point({10, 10})}, {"to", point({20, 10})}, {"length", {50.0}}}})), "The line on the ruler is too short to measure by.");
    Trace many;
    for (int i = 0; i < 201; ++i)
        many.hole({500, 500}, 30);
    EXPECT_EQ(problem(many.corners(CORNERS)), "A board has at most 200 holes.");
    const char *text = nullptr;
    EXPECT_EQ(hc_traced_board("{", &text), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_traced_board(R"({"path":"/a/b"})", &text), HC_BAD_ARGUMENT);
}
