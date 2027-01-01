// Route assist (R-ELEC-012): what it suggests, measured by route_work.h. What goes by the clock is in route_time_test.cpp.
#include "core/electronics/boards.h"
#include "core/electronics/route_assist.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "route_work.h"

namespace {

using board_work::list;
using board_work::number;
using board_work::points;
using board_work::text;
using commands::make;
using core::electronics::RouteSuggestion;
using json::Value;
using route_work::Assisted;
using route_work::faults;
using route_work::groups;
using route_work::locked_items;
using route_work::route;
using route_work::WIDTH;

// Two parallel traces, 1.2 mm apart, that the net between S5.2 and S6.1 has to pass; areas that stay free close the way round
// them.
struct Between : Assisted {
    Between() : Assisted(R"("width":60,"height":24,"copper":1)") {
        part("tactile-button", -20, 7);
        part("tactile-button", 20, 7);
        part("tactile-button", -20, -7);
        part("tactile-button", 20, -7);
        connect("S1.2", "S2.1");
        connect("S3.2", "S4.1");
        const auto a = at("S1.2"), b = at("S2.1"), c = at("S3.2"), d = at("S4.1");
        put("add_trace", points({a, {a.x + 7, 0.6}, {b.x - 7, 0.6}, b}));
        put("add_trace", points({c, {c.x + 7, -0.6}, {d.x - 7, -0.6}, d}));
        part("tactile-button", -20, 0);
        part("tactile-button", 20, 0);
        connect("S5.2", "S6.1");
        for (const double x : {-17.5, 17.5})
            for (const double y : {8.3, -12.0})
                put("add_keep_out", points({{x - 0.5, y}, {x + 0.5, y}, {x + 0.5, y + 3.7}, {x - 0.5, y + 3.7}}));
        net = net_of("S5.2");
    }
    std::string net;
};

TEST(route_assist, pushes_two_traces_apart) { // R-ELEC-012 TC-1
    Between work;
    work.unlock("trace-1");
    work.unlock("trace-2");
    const auto before = work.view("board");
    const auto found = work.suggest(work.net);
    EXPECT_EQ(json::write(found), json::write(work.suggest(work.net)));
    EXPECT_EQ(json::write(before), json::write(work.view("board")));
    ASSERT_EQ(list(found, "open").size(), 0U) << json::write(found);
    EXPECT_EQ(work.apply(found, work.net), "ok");
    const auto after = work.view("board");
    EXPECT_EQ(faults(after, 60, 24), std::vector<std::string>{});
    EXPECT_EQ(work.kinds(), std::vector<std::string>{});
    for (const auto &[net, count] : groups(after))
        EXPECT_EQ(count, 1U) << net;
    EXPECT_NE(json::write(work.trace("trace-1")), json::write(list(before, "traces")[0]));
    EXPECT_NE(json::write(work.trace("trace-2")), json::write(list(before, "traces")[1]));
    EXPECT_FALSE(*work.trace("trace-3").member("locked")->as<bool>());
    work.document.undo();
    EXPECT_EQ(json::write(before), json::write(work.view("board")));
}

TEST(route_assist, a_locked_trace_stays) { // R-ELEC-012 TC-1
    Between work;
    work.unlock("trace-2");
    const auto before = work.view("board");
    const auto found = work.suggest(work.net);
    ASSERT_EQ(list(found, "open").size(), 0U) << json::write(found);
    EXPECT_EQ(work.apply(found, work.net), "ok");
    const auto after = work.view("board");
    EXPECT_EQ(faults(after, 60, 24), std::vector<std::string>{});
    EXPECT_EQ(json::write(work.trace("trace-1")), json::write(list(before, "traces")[0]));
    EXPECT_NE(json::write(work.trace("trace-2")), json::write(list(before, "traces")[1]));
}

// Two pins with locked traces of GND from edge to edge between them.
struct Walled : Assisted {
    explicit Walled(int copper) : Assisted(R"("width":60,"height":30,"copper":)" + std::to_string(copper)) {
        part("tactile-button", -22, 0);
        part("tactile-button", 22, 0);
        part("tactile-button", 0, 9);
        connect("S1.2", "S2.1");
        good(make("connect_pins", R"({"from":"S3.1","to":"S1.1"})"));
        sda = net_of("S1.2");
    }
    std::string sda;
};

core::Model walled(const Walled &work, const std::vector<std::pair<double, bool>> &walls) {
    return work.with([&](core::electronics::Layout &layout) {
        int number = 90;
        for (const auto &[x, top] : walls)
            layout.board.traces.push_back({.id = "trace-" + std::to_string(number++), .net = work.net_of("S3.1"), .top = top, .width = WIDTH, .points = {{x, -14.6}, {x, 14.6}}, .locked = true});
    });
}

TEST(route_assist, names_the_net_in_the_way) { // R-ELEC-012 TC-2
    const Walled work(1);
    const auto found = route(walled(work, {{-8, false}}), work.sda);
    EXPECT_TRUE(found.change.empty());
    ASSERT_EQ(found.open.size(), 1U);
    EXPECT_EQ(found.open[0].reason, "in_the_way");
    EXPECT_EQ(found.open[0].nets, std::vector<std::string>{work.net_of("S3.1")});
}

TEST(route_assist, uses_vias_only_where_they_help) { // R-ELEC-012 TC-2
    const Walled work(2);
    // The other layer is free from pad to pad.
    const auto over = route(walled(work, {{-8, false}}), work.sda);
    EXPECT_EQ(over.open.size(), 0U);
    EXPECT_EQ(over.change.vias.size(), 0U);
    // Under two walls and over the one between them.
    const auto model = walled(work, {{-12, true}, {-4, false}, {10, true}});
    const auto under = route(model, work.sda);
    EXPECT_EQ(under.open.size(), 0U);
    EXPECT_EQ(under.change.vias.size(), 2U);
}

TEST(route_assist, prefers_a_longer_way_without_vias) { // R-ELEC-012 TC-2
    Assisted work(R"("width":60,"height":60,"copper":2)");
    work.part("tactile-button", -15, 0);
    work.part("tactile-button", 15, 0);
    work.connect("S1.2", "S2.1");
    const auto a = work.at("S1.2"), b = work.at("S2.1");
    const auto length = [](const RouteSuggestion &found) {
        double sum = 0;
        for (const auto &trace : found.change.traces)
            for (std::size_t i = 1; i < trace.points.size(); ++i)
                sum += std::hypot(trace.points[i].x - trace.points[i - 1].x, trace.points[i].y - trace.points[i - 1].y);
        return sum;
    };
    const auto blocked = [&](double reach) { // one layer after the other is closed up to `reach` from the middle
        return work.with([&](core::electronics::Layout &layout) {
            layout.board.traces.push_back({.id = "trace-90", .net = "", .top = false, .width = WIDTH, .points = {{-4, -reach}, {-4, reach}}, .locked = true});
            layout.board.traces.push_back({.id = "trace-91", .net = "", .top = true, .width = WIDTH, .points = {{4, -reach}, {4, reach}}, .locked = true});
        });
    };
    const auto close = route(blocked(8), work.net_of("S1.2"));
    EXPECT_EQ(close.change.vias.size(), 0U);
    EXPECT_GT(length(close), 1.1 * (b.x - a.x));
    EXPECT_LT(length(close), 1.5 * (b.x - a.x));
    EXPECT_EQ(route(blocked(27), work.net_of("S1.2")).change.vias.size(), 1U);
}

TEST(route_assist, a_part_that_is_not_on_the_board_does_not_stop_the_others) {
    Assisted work(R"("width":60,"height":60,"copper":2)");
    for (const double x : {-15.0, 0.0, 15.0})
        work.part("tactile-button", x, 0);
    work.part("tactile-button", 0, 20);
    work.connect("S4.2", "S1.2"); // the part that is taken off again is the first of the net
    work.connect("S1.2", "S2.1");
    work.connect("S2.1", "S3.1");
    const auto net = work.net_of("S1.2");
    work.put("take_off_board", R"("part":"S4")");
    const auto found = work.suggest(net);
    ASSERT_EQ(list(found, "open").size(), 1U) << json::write(found);
    EXPECT_EQ(text(list(found, "open")[0], "reason"), "unplaced");
    EXPECT_EQ(number(found, "routed"), 2);
    EXPECT_EQ(work.apply(found, net), "ok");
    const auto after = work.view("board");
    EXPECT_EQ(faults(after, 60, 60), std::vector<std::string>{});
    EXPECT_EQ(groups(after).at(net), 1U);
}

// A board with buttons at random places, most of their pins on small nets, areas that stay free, and what the assist made of it.
struct Chance : Assisted {
    Chance(unsigned seed, int copper) : Assisted(R"("width":90,"height":60,"copper":)" + std::to_string(copper)), random(seed) {
        std::vector<std::string> pins;
        for (int row = 0; row < 4; ++row)
            for (int column = 0; column < 6; ++column) {
                part("tactile-button", -37 + 15 * column + wander(3), -22 + 15 * row + wander(3), R"("rotation":)" + std::to_string(90 * (random() % 4)));
                const auto name = "S" + std::to_string(row * 6 + column + 1);
                pins.push_back(name + ".1");
                pins.push_back(name + ".2");
            }
        for (std::size_t i = pins.size(); i > 1; --i)
            std::swap(pins[i - 1], pins[random() % i]);
        for (std::size_t i = 0; i + 4 < pins.size();) { // four pins stay on no net
            const std::size_t size = 2 + random() % 2;
            for (std::size_t j = 1; j < size && i + j + 4 < pins.size(); ++j)
                connect(pins[i], pins[i + j]);
            if (i + 5 < pins.size())
                nets.push_back(net_of(pins[i]));
            i += size;
        }
        const double x = -29.5 + 15 * double(random() % 5);
        put("add_keep_out", points({{x - 1, -10}, {x + 1, -10}, {x + 1, -4}, {x - 1, -4}}));
    }
    double wander(double most) { return most * (double(random() % 1001) / 500 - 1) / 2; }
    std::mt19937 random; // the same numbers on every system
    std::vector<std::string> nets;
};

class RandomBoards : public testing::TestWithParam<int> {};

TEST_P(RandomBoards, never_get_worse) { // R-ELEC-012 C1 to C3, C5 and C6, by the measures of this file
    static std::size_t routed = 0, refused = 0, moved = 0, vias = 0;
    const int seed = GetParam();
    Chance work(unsigned(seed), seed % 3 == 0 ? 2 : 1);
    ASSERT_EQ(faults(work.view("board"), 90, 60), std::vector<std::string>{});
    for (const auto &net : work.nets) {
        const auto before = work.view("board");
        const auto found = work.suggest(net);
        ASSERT_EQ(text(found, "problem"), "");
        const auto &change = *found.member("change");
        if (!list(found, "open").empty()) {
            ++refused;
            for (const char *kind : {"remove", "traces", "vias", "moved"})
                EXPECT_TRUE(list(change, kind).empty()) << kind;
            for (const auto &one : list(found, "open"))
                EXPECT_FALSE(list(one, "nets").empty() && list(one, "pins").empty() && text(one, "reason") == "in_the_way");
            continue;
        }
        ++routed;
        moved += list(change, "moved").size();
        vias += list(change, "vias").size();
        ASSERT_EQ(work.apply(found, net), "ok") << net << " " << json::write(found);
        const auto after = work.view("board");
        ASSERT_EQ(faults(after, 90, 60), std::vector<std::string>{}) << net;
        const auto old = groups(before);
        for (const auto &[name, count] : groups(after))
            ASSERT_LE(count, name == net ? 1U : old.at(name)) << name;
        const auto kept = locked_items(after);
        for (const auto &[id, one] : locked_items(before))
            ASSERT_TRUE(kept.count(id) && kept.at(id) == one) << id;
        for (const auto &one : list(after, "traces"))
            if (work.random() % 5 == 0)
                work.put("lock_traces", R"("traces":[")" + text(one, "id") + "\"]");
    }
    // The traces that nobody locked, drawn anew.
    const auto before = work.view("board");
    const auto tidy = work.suggest("");
    ASSERT_EQ(text(tidy, "problem"), "");
    if (!list(*tidy.member("change"), "traces").empty()) {
        ASSERT_EQ(work.apply(tidy, ""), "ok");
        const auto after = work.view("board");
        EXPECT_EQ(faults(after, 90, 60), std::vector<std::string>{});
        const auto old = groups(before);
        for (const auto &[name, count] : groups(after))
            EXPECT_LE(count, old.at(name)) << name;
        EXPECT_EQ(locked_items(before), locked_items(after));
    }
    EXPECT_EQ(work.kinds(), std::vector<std::string>{});
    RecordProperty("routed", int(routed));
    std::printf("so far %zu routed, %zu refused, %zu traces moved, %zu vias\n", routed, refused, moved, vias);
}

INSTANTIATE_TEST_SUITE_P(route_assist, RandomBoards, testing::Range(1, 25));

TEST(route_assist, a_board_that_changed_meanwhile_is_not_made_worse) {
    Between work;
    work.unlock("trace-1");
    work.unlock("trace-2");
    const auto found = work.suggest(work.net);
    const auto old = work.view("board");
    work.put("lock_traces", R"("traces":["trace-1"])");
    const auto locked = work.view("board");
    EXPECT_NE(work.apply(found, work.net).find("trace-1"), std::string::npos);
    EXPECT_EQ(json::write(locked), json::write(work.view("board")));
    work.document.undo();
    // A part that now sits in the way.
    work.part("tactile-button", 0, 0);
    const auto there = work.view("board");
    EXPECT_NE(work.apply(found, work.net), "ok");
    EXPECT_EQ(json::write(there), json::write(work.view("board")));
}

} // namespace
