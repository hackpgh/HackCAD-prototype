#include "board_milling_work.h"
#include "core/cam/copper_check.h"
#include "core/cam/milled_board.h"
#include "core/cam/simulation.h"
#include "core/electronics/copper.h"
#include "core/electronics/placed.h"
#include "../board_work.h"
#include "../night_light.h"

#include <cmath>
#include <cstddef>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace board_milling_work;
using board_files::field;
using board_files::files;
using board_files::pad;
using board_files::trace;

namespace {

/** How a setup sees a point of the board, whose corner is at 0,0 in its file; `z` is 0 on its underside. */
auto seen_by(const BoardMill &work, const cam::PlannedSetup &setup) {
    const auto part = cam::place(*work.document().snapshot(), work.job().body, work.job().blank).part.value();
    return [part, frame = setup.frame](Spot p) {
        const auto at = frame.in_machine({part.low.x + p.x, part.low.y + p.y, part.low.z});
        return Spot{at.x, at.y};
    };
}
const cam::Planned &isolation_of(const cam::PlannedSetup &setup) {
    for (const auto &one : setup.operations)
        if (one.type == cam::ISOLATE)
            return one;
    throw std::runtime_error("no isolation");
}

/** The copper of the night light on a board of 70 x 50 with a few of its traces, as the board of the project has it, from 0,0. */
struct NightLight : board_work::Drawn {
    NightLight() : Drawn(R"("width":70,"height":50,"copper":1)") {
        for (const auto &command : night_light::circuit())
            good(command);
        part("U1", 0, 12, R"("rotation":90)");
        part("R1", -25, -8);
        part("R2", -10, -8);
        part("D1", 5, -8);
        part("S1", 18, -10);
        part("LDR1", -20, -18);
        const auto at = [&](const char *one, const char *pin) { return board_work::pad_of(shown(one), pin); };
        join({at("R1", "2"), at("D1", "1")}, -14);
        join({at("R2", "1"), at("LDR1", "2")}, -13);
    }
    /** A trace on the bottom that goes along a line below both. */
    void join(std::pair<kernel::Point2, kernel::Point2> ends, double y) {
        const auto [a, b] = ends;
        put("add_trace", R"("layer":"bottom",)" + board_work::points({a, {a.x, y}, {b.x, y}, b}));
    }
    Layers layers() const {
        Layers result{.width = 70, .height = 50};
        Copper bottom;
        const auto parts = core::electronics::placed_parts(model(), layout());
        for (const auto &one : core::electronics::copper_of(layout(), parts))
            for (const auto &shape : one.shapes) {
                if (!one.bottom)
                    continue;
                cam::CopperShape copper{.lines = {{}}, .radius = shape.radius, .area = shape.core.size() > 2};
                for (const auto &p : shape.core)
                    copper.lines.front().push_back({p.x + 35, p.y + 25});
                bottom.push_back(std::move(copper));
            }
        result.bottom = std::move(bottom);
        return result;
    }
};

} // namespace

// trace: R-CAM-035.TC-1, C3, C4
TEST(board_isolation, width_of_a_cut_and_what_the_passes_clear) {
    const auto bit = tipped("v30", 30, 0.1);
    const auto cut = cam::isolation_width(bit, 0.1, core::Units::mm);
    EXPECT_EQ(cut.problem, "");
    EXPECT_NEAR(cut.width, 0.154, 0.001);
    EXPECT_NEAR(cam::cleared(cut.width, 1, 50), 0.154, 0.001);
    EXPECT_NEAR(cam::cleared(cut.width, 3, 50), 0.307, 0.001);

    // The same around one trace: measured in the path, to the side of its middle line.
    BoardMill work;
    ASSERT_EQ(work.import(files({.top = Copper{trace({{5, 15}, {35, 15}}, 1)}})), "");
    const auto program = work.program();
    ASSERT_EQ(program.setups.size(), 1U);
    const auto to = seen_by(work, program.setups[0]);
    const double y = to({20, 15}).y, x = to({20, 15}).x;
    std::vector<double> sides;
    double lowest = 0;
    const auto &isolation = isolation_of(program.setups[0]);
    along_cuts(isolation, 0.05, [&](Spot at, double z) {
        lowest = std::min(lowest, z);
        if (z < -0.1 + 1e-9 && std::abs(at.x - x) < 0.03 && at.y > y)
            sides.push_back(at.y - y - 0.5);
    });
    EXPECT_NEAR(lowest, -0.1, 1e-9);
    ASSERT_FALSE(sides.empty());
    EXPECT_NEAR(std::ranges::min(sides) - cut.width / 2, 0, 0.003);
    EXPECT_NEAR(std::ranges::max(sides) + cut.width / 2, 0.307, 0.003);
    work.change(work.operation("Isolation").id, {{"passes", num(1)}});
    const auto view = work.milling();
    EXPECT_NEAR(*list(view, "isolations")[0].member("clears")->as<double>(), 0.154, 0.001);
}

// trace: R-CAM-035.TC-2, C1, C2, C5
TEST(board_isolation, night_light_is_the_same_from_every_file) {
    const NightLight light;
    const auto layers = light.layers();
    ASSERT_GT(layers.bottom->size(), 42U);
    std::vector<cam::Planned> paths;
    for (const auto &[kind, unit] : {std::pair{"svg", "mm"}, {"dxf", "mm"}, {"svg", "in"}, {"dxf", "in"}}) {
        SCOPED_TRACE(std::string(kind) + " " + unit);
        BoardMill work;
        ASSERT_EQ(work.import(files(layers, kind, unit)), "");
        const auto program = work.program();
        ASSERT_EQ(program.setups.size(), 1U);
        const auto &isolation = isolation_of(program.setups[0]);
        ASSERT_EQ(isolation.path.problem, "");
        const auto copper = moved(*layers.bottom, seen_by(work, program.setups[0]));
        const auto judged = judge(isolation, copper, cam::nets_of(copper), 0.1536, 0.04);
        EXPECT_LT(judged.deepest, 0.006);
        EXPECT_TRUE(judged.joined.empty()) << judged.joined.size();
        paths.push_back(isolation);
    }
    // From the board itself, without a file between.
    const cam::Isolating own = cam::isolating(moved(*layers.bottom, [](Spot p) { return Spot{70 - p.x, p.y}; }), 0.1536, 3, 50);
    EXPECT_EQ(own.problem, "");
    // Every point of one lies on each other one: compared over distances to the copper would hide a shift, so point by point.
    std::vector<std::vector<Spot>> points(paths.size());
    for (std::size_t i = 0; i < paths.size(); ++i)
        along_cuts(paths[i], 0.02, [&](Spot at, double) { points[i].push_back(at); });
    const auto off = [&](const std::vector<Spot> &one, const std::vector<Spot> &other) {
        std::map<std::pair<int, int>, std::vector<Spot>> near_by;
        for (const auto &p : other)
            near_by[{static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y))}].push_back(p);
        double most = 0;
        for (std::size_t i = 0; i < one.size(); i += 7) {
            double least = 1e300;
            const int x = static_cast<int>(std::floor(one[i].x)), y = static_cast<int>(std::floor(one[i].y));
            for (int dx = -1; dx <= 1; ++dx)
                for (int dy = -1; dy <= 1; ++dy)
                    for (const auto &p : near_by[{x + dx, y + dy}])
                        least = std::min(least, std::hypot(p.x - one[i].x, p.y - one[i].y));
            most = std::max(most, least);
        }
        return most;
    };
    // Points lie up to 0.02 apart along the line, so 0.01 of the way to the next is not a difference.
    for (std::size_t i = 1; i < points.size(); ++i) {
        EXPECT_LT(off(points[i], points[0]), std::hypot(0.01, 0.01)) << i;
        EXPECT_LT(off(points[0], points[i]), std::hypot(0.01, 0.01)) << i;
    }
}

// trace: R-CAM-035.TC-3, C6, C7, C8, C9
TEST(board_isolation, a_gap_too_narrow_is_named_and_stays) {
    BoardMill work;
    work.bits = {tipped("v30", 30, 0.1), mill(1.5875)};
    const Layers board{.top = Copper{trace({{5, 10}, {30, 10}}, 1), trace({{5, 11.12}, {30, 11.12}}, 1)}};
    ASSERT_EQ(work.import(files(board)), "");
    const auto row = list(work.milling(), "isolations").at(0);
    const auto &gaps = list(row, "gaps");
    ASSERT_EQ(gaps.size(), 1U) << json::write(row);
    EXPECT_NEAR(*gaps[0].member("width")->as<double>(), 0.12, 0.001);
    EXPECT_NEAR(*row.member("width")->as<double>(), 0.154, 0.001);
    EXPECT_NE(word(gaps[0], "text").find("0.12 mm"), std::string::npos) << word(gaps[0], "text");
    EXPECT_NE(word(row, "gapsText").find("0.15"), std::string::npos) << word(row, "gapsText");
    EXPECT_EQ(list(row, "gapWarnings").size(), 1U);
    EXPECT_EQ(row.member("offer"), nullptr) << json::write(row);
    EXPECT_FALSE(cam::depth_for_width(tipped("v30", 30, 0.1), 0.12).value_or(0) >= 0.035 + cam::INTO_BOARD);
    EXPECT_NEAR(cam::isolation_width(tipped("v30", 30, 0.1), 0.065, core::Units::mm).width, 0.135, 0.001);

    // Nothing cuts in the gap.
    const auto program = work.program();
    const auto to = seen_by(work, program.setups[0]);
    const Spot middle = to({17, 10.56});
    along_cuts(isolation_of(program.setups[0]), 0.02, [&](Spot at, double) { EXPECT_GT(std::hypot(at.x - middle.x, at.y - middle.y), 0.5); });
    expect_refused(work.post(), "copper", "0.12 mm");

    // A finer bit that somebody has is offered, and with it the gap is cut.
    work.bits.push_back(tipped("v20", 20, 0.08));
    const auto better = *list(work.milling(), "isolations").at(0).member("offer");
    ASSERT_NE(better.member("bit"), nullptr) << json::write(better);
    EXPECT_EQ(word(*better.member("bit"), "id"), "v20");
    // With a gap of 0.14 the same bit fits when it goes less deep.
    BoardMill other;
    other.bits = {tipped("v30", 30, 0.1), mill(1.5875)};
    ASSERT_EQ(other.import(files({.top = Copper{trace({{5, 10}, {30, 10}}, 1), trace({{5, 11.14}, {30, 11.14}}, 1)}})), "");
    const auto less = *list(other.milling(), "isolations").at(0).member("offer");
    ASSERT_NE(less.member("depth"), nullptr) << json::write(less);
    EXPECT_NEAR(*less.member("depth")->as<double>(), 0.07, 0.0001);
    other.change(other.operation("Isolation").id, {{"depth", *less.member("depth")}});
    EXPECT_EQ(list(list(other.milling(), "isolations").at(0), "gaps").size(), 0U);
    EXPECT_FALSE(has(other.post(), "copper")) << reasons_of(other.post());
}

// trace: R-CAM-035.TC-4, C10
TEST(board_isolation, depths_that_leave_copper_or_go_too_deep_are_refused) {
    BoardMill work;
    ASSERT_EQ(work.import(files({.top = Copper{trace({{5, 10}, {30, 10}}, 1)}})), "");
    for (const double depth : {0.01, 0.8}) {
        const auto said = work.refused("change_operation", {{"operation", text(work.operation("Isolation").id)}, {"settings", {json::Object{{"depth", num(depth)}}}}});
        EXPECT_NE(said.find(depth < 0.1 ? "0.035 mm" : "0.5 mm"), std::string::npos) << said;
    }
    EXPECT_NEAR(cam::isolation_in(work.operation("Isolation").settings).depth, 0.1, 1e-9);
}

// trace: R-CAM-035.C13
TEST(board_isolation, the_picture_shows_the_bottom_from_above) {
    const BoardMill work;
    for (const bool from_below : {false, true}) {
        auto args = files({.bottom = Copper{pad({8, 10}, 1)}});
        args.insert_or_assign("bottomFromBelow", json::Value{from_below});
        const auto read = work.view("board_import", {json::Object{{"args", {args}}}});
        ASSERT_TRUE(read.member("side")) << json::write(read);
        EXPECT_EQ(*read.member("side")->as<std::string>(), "bottom");
        const auto lines = list(read, "lines");
        ASSERT_EQ(lines.size(), 2U); // the edge and the pad
        const auto points = list(lines[1], "points");
        double low = 1e9, high = -1e9;
        for (const auto &point : points) {
            const double x = *point.as<json::Array>()->at(0).as<double>();
            low = std::min(low, x);
            high = std::max(high, x);
        }
        const double middle = 8 - *read.member("width")->as<double>() / 2;
        EXPECT_NEAR((low + high) / 2, from_below ? -middle : middle, 0.05);
        EXPECT_NEAR(high - low, 1, 0.1);
    }
}

// trace: R-CAM-035.TC-8, C14
TEST(board_isolation, a_zero_on_the_table_asks_for_the_thickness) {
    BoardMill work;
    ASSERT_EQ(work.import(files({.top = Copper{trace({{5, 10}, {30, 10}}, 1)}})), "");
    const auto warned = [&] {
        const auto program = work.program();
        return std::ranges::any_of(isolation_of(program.setups.at(0)).path.warnings, [](const std::string &one) { return one.find("Measure") != std::string::npos; });
    };
    EXPECT_FALSE(warned());
    work.good("change_job", {{"job", text(work.job().id)}, {"zero", zero("bottom", "front_left")}});
    EXPECT_TRUE(warned());
    EXPECT_FALSE(has(work.post(), "copper")) << "it is no reason to refuse the file";
}

// trace: R-CAM-035.V1, C5, C6, C7
TEST(board_isolation, random_copper_stays_whole_and_every_net_is_free_or_named) {
    std::mt19937 chance(100);
    const double size = 16;
    std::size_t gaps = 0, nets = 0;
    for (int round = 0; round < 12; ++round) {
        SCOPED_TRACE(round);
        const auto side = [&] {
            auto copper = random_copper::make(chance, size, 14, round % 3 == 0);
            std::erase_if(copper, [&](const cam::CopperShape &shape) {
                return std::ranges::any_of(shape.lines.front(), [&](Spot p) { return std::min({p.x, p.y, size - p.x, size - p.y}) < shape.radius + 0.25; });
            });
            copper.push_back(pad({8, 8}, 1));
            return copper;
        };
        Layers board{.width = size, .height = size, .top = side(), .bottom = side()};
        BoardMill work;
        work.bits.push_back(drill(6.35));
        ASSERT_EQ(work.import(files(board, "svg", round % 2 ? "in" : "mm")), "");
        const auto program = work.program();
        ASSERT_EQ(program.setups.size(), 2U);
        const auto rows = list(work.milling(), "isolations");
        ASSERT_EQ(rows.size(), 2U);
        for (std::size_t i = 0; i < 2; ++i) {
            SCOPED_TRACE(i ? "bottom" : "top");
            const auto &setup = program.setups[i];
            const auto &isolation = isolation_of(setup);
            ASSERT_EQ(isolation.path.problem, "");
            const auto to = seen_by(work, setup);
            const auto copper = moved(i ? *board.bottom : *board.top, to);
            const auto net = cam::nets_of(copper);
            nets += std::set(net.begin(), net.end()).size();
            const double width = 0.1 + 2 * 0.1 * std::tan(15 * std::numbers::pi / 180);
            const auto judged = judge(isolation, copper, net, width, 0.02);
            EXPECT_LT(judged.deepest, 0.006);
            std::set<std::pair<std::size_t, std::size_t>> named;
            for (const auto &gap : cam::narrow_gaps(copper, width)) {
                named.insert(std::minmax(net[gap.one], net[gap.other]));
                ++gaps;
            }
            EXPECT_EQ(list(rows[i], "gaps").empty(), named.empty());
            // Nets that a chain of narrow gaps joins hang together too.
            for (bool more = true; more;) {
                more = false;
                const auto all = named;
                for (const auto &one : all)
                    for (const auto &other : all)
                        for (const auto &[p, q] : {std::pair{one.first, one.second}, {one.second, one.first}})
                            for (const auto &[r, s] : {std::pair{other.first, other.second}, {other.second, other.first}})
                                if (p == r && q != s)
                                    more = named.insert(std::minmax(q, s)).second || more;
            }
            for (const auto &pair : judged.joined)
                EXPECT_TRUE(named.contains(pair)) << pair.first << " and " << pair.second;
            EXPECT_EQ(named.empty(), isolation.path.blocks.empty());
            if (const auto shown = list(rows[i], "gaps").size(); shown > 1)
                EXPECT_TRUE(word(rows[i], "gapsText").starts_with(std::to_string(shown) + " gaps are narrower than the bit's ")) << word(rows[i], "gapsText");
        }
    }
    EXPECT_GT(gaps, 3U);
    EXPECT_GT(nets, 100U);
}

// trace: R-CAM-035.C5
TEST(board_isolation, a_path_that_would_damage_copper_is_found) {
    BoardMill work;
    ASSERT_EQ(work.import(files({.top = Copper{trace({{5, 10}, {30, 10}}, 1), pad({30, 20}, 2)}})), "");
    auto program = work.program();
    const auto clean = cam::simulate(program, {.cell = 0.5});
    EXPECT_TRUE(of_kind(clean, Trouble::gouge).empty()) << all_of(clean);
    for (auto &one : program.setups[0].operations)
        if (one.type == cam::ISOLATE)
            change_paths(one, [](cam::Path &path) {
                for (auto &move : path.moves) {
                    move.to.x += 0.05;
                    move.centre.x += 0.05;
                }
            });
    const auto shifted = cam::simulate(program, {.cell = 0.5});
    ASSERT_FALSE(of_kind(shifted, Trouble::gouge).empty()) << all_of(shifted);
    EXPECT_NE(of_kind(shifted, Trouble::gouge).front().text.find("copper"), std::string::npos) << all_of(shifted);
    // Lifted so far that copper is left.
    auto lifted = work.program();
    for (auto &one : lifted.setups[0].operations)
        if (one.type == cam::ISOLATE)
            change_paths(one, [](cam::Path &path) {
                for (auto &move : path.moves)
                    move.z += 0.09;
            });
    EXPECT_NE(cam::simulate(lifted, {.cell = 0.5}).outcome, cam::Simulation::Outcome::passed);
}

// trace: R-CAM-035.C10
TEST(board_isolation, fine_lengths_can_be_told_apart_in_inches) {
    EXPECT_EQ(cam::fine_length(0.035, core::Units::mm), "0.035 mm");
    EXPECT_EQ(cam::fine_length(0.035, core::Units::inch_fractions), "0.0014 in");
    EXPECT_EQ(cam::fine_length(0.02, core::Units::inch_decimals), "0.0008 in");
    EXPECT_EQ(cam::fine_length(1.27, core::Units::inch_decimals), "0.05 in");
    EXPECT_EQ(cam::fine_length(38.1, core::Units::inch_decimals), "1.5 in");
}
