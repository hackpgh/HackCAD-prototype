#include "core/cam/surface_map.h"
#include "height_work.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

using namespace height_work;

namespace {

/** The farthest that the depth under the copper is from the wanted one, over all cutting places of an isolation. */
struct Off {
    double most = 0;
    int places = 0;
};
Off off_depth(const cam::Planned &isolation, const Ground &ground, double depth) {
    Off result;
    for (const auto &path : isolation.path.paths) {
        core::cutting::Point from;
        double from_z = 0;
        for (const auto &move : path->moves) {
            if (move.motion == cam::Motion::cut || move.motion == cam::Motion::ramp) {
                const double length = core::cutting::apart(from, move.to) + std::abs(move.sweep) * 5;
                const int count = std::max(4, static_cast<int>(length / 0.2));
                for (int i = 0; i <= count; ++i) {
                    const double part = static_cast<double>(i) / count;
                    const auto at = cam::point_on(from, move, part);
                    const double z = from_z + (move.z - from_z) * part;
                    if (move.motion == cam::Motion::cut)
                        result.most = std::max(result.most, std::abs(z - ground(at.x, at.y) + depth));
                    ++result.places;
                }
            }
            from = move.to;
            from_z = move.z;
        }
    }
    return result;
}

std::vector<std::vector<cam::Move>> moves_of(const cam::Planned &operation) {
    std::vector<std::vector<cam::Move>> result;
    for (const auto &path : operation.path.paths)
        result.push_back(path->moves);
    return result;
}
bool same_moves(const cam::Planned &a, const cam::Planned &b) {
    return std::ranges::equal(moves_of(a), moves_of(b), [](const auto &one, const auto &other) {
        return std::ranges::equal(one, other, [](const cam::Move &m, const cam::Move &n) { return m.motion == n.motion && m.to.x == n.to.x && m.to.y == n.to.y && m.z == n.z && m.sweep == n.sweep; });
    });
}

} // namespace

// trace: R-CAM-037.TC-1, R-CAM-037.V1, C1, C8, C9
TEST(height_map, a_tilted_board_is_cut_equally_deep_everywhere) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    const auto view = work.heights();
    EXPECT_EQ(*view.member("columns")->as<double>(), 5);
    EXPECT_EQ(*view.member("rows")->as<double>(), 3);
    ASSERT_EQ(list(view, "points").size(), 15U);
    EXPECT_NEAR(*list(view, "area")[2].as<double>() - *list(view, "area")[0].as<double>(), 80, 1);
    EXPECT_NEAR(*list(view, "area")[3].as<double>() - *list(view, "area")[1].as<double>(), 60, 1);
    const auto flat = work.planned();
    const auto ground = falling(view);
    ASSERT_EQ(work.load(work.measured(ground)), "");
    // Measured but not turned on: still flat.
    EXPECT_TRUE(same_moves(isolation_of(flat), isolation_of(work.planned())));
    ASSERT_EQ(work.turn(true), "");

    const auto program = work.planned();
    const auto off = off_depth(isolation_of(program), ground, 0.1);
    EXPECT_GT(off.places, 1000);
    EXPECT_LT(off.most, 0.01);
    EXPECT_GT(off_depth(isolation_of(flat), ground, 0.1).most, 0.19);
    // Drilling and the outline are as they were.
    ASSERT_EQ(program.setups[0].operations.size(), flat.setups[0].operations.size());
    int others = 0;
    for (std::size_t i = 0; i < program.setups[0].operations.size(); ++i) {
        const auto &one = program.setups[0].operations[i];
        if (one.type == cam::ISOLATE)
            continue;
        ++others;
        EXPECT_TRUE(same_moves(one, flat.setups[0].operations[i])) << one.name;
    }
    EXPECT_EQ(others, 2);
}

// trace: R-CAM-037.C8
TEST(height_map, a_twisted_board_is_followed_between_its_points) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    ASSERT_EQ(work.refused("change_height_map", {{"setup", text(work.setup())}, {"on", json::Value{true}}, {"columns", num(4)}, {"rows", num(6)}}), "");
    const auto view = work.heights();
    std::vector<double> heights;
    std::size_t i = 0;
    for (const auto &point : list(view, "points")) {
        (void)point;
        heights.push_back(0.12 * std::sin(static_cast<double>(i++) * 1.7)); // every cell twists, and no point stands out
    }
    i = 0;
    ASSERT_EQ(work.load(work.measured([&](double, double) { return heights[i++]; })), "");
    // Bilinear between the four points around a place, worked out here.
    const auto &area = list(view, "area");
    const auto at = [&](std::size_t n) { return *area[n].as<double>(); };
    const Ground ground = [&](double x, double y) {
        const double u = std::clamp((x - at(0)) / (at(2) - at(0)) * 3, 0.0, 3.0), v = std::clamp((y - at(1)) / (at(3) - at(1)) * 5, 0.0, 5.0);
        const auto c = static_cast<std::size_t>(std::min(u, 2.0)), r = static_cast<std::size_t>(std::min(v, 4.0));
        const double s = u - static_cast<double>(c), t = v - static_cast<double>(r);
        const auto h = [&](std::size_t column, std::size_t row) { return heights[row * 4 + column]; };
        return (h(c, r) * (1 - s) + h(c + 1, r) * s) * (1 - t) + (h(c, r + 1) * (1 - s) + h(c + 1, r + 1) * s) * t;
    };
    const auto off = off_depth(isolation_of(work.planned()), ground, 0.1);
    EXPECT_GT(off.places, 1000);
    EXPECT_LT(off.most, 0.01);
}

// trace: R-CAM-037.C8, R-CAM-037.C15
TEST(height_map, moves_through_the_air_stay_over_a_raised_place) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    ASSERT_EQ(work.turn(true), "");
    ASSERT_EQ(work.load(work.measured([](double, double) { return 1.5; })), "");
    ASSERT_EQ(work.confirm(), ""); // so far from the zero it is asked about
    const auto program = work.planned();
    for (const auto &path : isolation_of(program).path.paths) {
        core::cutting::Point from;
        double from_z = 1e9;
        bool begun = false;
        for (const auto &move : path->moves) {
            if (begun && move.motion == cam::Motion::rapid) {
                EXPECT_GE(move.z, 1.5 + 0.5) << "a rapid ends in or at the copper";
                if (core::cutting::apart(from, move.to) > 1e-9)
                    EXPECT_GE(std::min(from_z, move.z), 1.5 + 0.5) << "a rapid goes sideways through the copper";
            }
            from = move.to;
            from_z = move.z;
            begun = true;
        }
    }
}

// trace: R-CAM-037.C6, R-CAM-037.C8, R-CAM-024.C18, R-CAM-037.C14, R-CAM-037.C20
TEST(height_map, the_file_follows_the_copper_on_every_kind_of_machine) {
    for (const auto &[name, inches, direction, scale] : {std::tuple{"mm", false, 1, 1.0}, {"inch", true, 1, 1.0}, {"Z counts down", false, -1, 1.0}, {"scaled", true, -1, 1.02}}) {
        SCOPED_TRACE(name);
        MapMill work(inches ? "in_decimals" : "mm");
        work.machine.units = inches ? "in" : "mm";
        work.machine.axes[2].direction = direction;
        work.machine.axes[2].scale = scale;
        ASSERT_EQ(work.import(files(wide_board())), "");
        const auto ground = falling(work.heights());
        ASSERT_EQ(work.load(work.measured(ground, 0, inches), 0, inches), "");
        ASSERT_EQ(work.turn(true), "");
        for (std::size_t i = 0; i < 15; ++i)
            EXPECT_NEAR(*work.map().heights[i], 0.2 - 0.1 * static_cast<double>(i % 5), 1e-6);
        const auto program = work.planned();
        for (const bool dry_run : {false, true}) {
            const auto posting = work.posted(dry_run);
            const auto compared = expect_same_moves(posting, program, work.machine, dry_run);
            EXPECT_GT(compared.cuts, 100);
            ASSERT_FALSE(posting.files.empty());
            EXPECT_NE(posting.files.front().text.find("measured on setup"), std::string::npos);
        }
    }
}

// trace: R-CAM-037.C8, R-CAM-037.C19
TEST(height_map, a_file_that_does_not_follow_the_copper_is_not_given) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    ASSERT_EQ(work.load(work.measured(falling(work.heights()))), "");
    ASSERT_EQ(work.turn(true), "");
    ASSERT_EQ(reasons_of(work.posted()), "");
    const auto damaged = work.posted(false, [](std::string &text) {
        // One cut far too deep.
        const auto at = text.find("\nG1 X");
        const auto z = text.find(" Z-0", at);
        ASSERT_NE(z, std::string::npos);
        text.replace(z, 4, " Z-1");
    });
    EXPECT_TRUE(damaged.files.empty());
    EXPECT_FALSE(damaged.reasons.empty());
}

// trace: R-CAM-037.C8, R-CAM-022
TEST(height_map, the_simulation_cuts_the_copper_as_it_was_measured) {
    MapMill work;
    ASSERT_EQ(work.import(files(wide_board())), "");
    const auto flat = work.posted();
    const auto old = work.last;
    ASSERT_EQ(reasons_of(flat), "");
    ASSERT_EQ(work.load(work.measured(falling(work.heights()))), "");
    ASSERT_EQ(work.turn(true), "");
    // The simulation of the flat cut does not count for the levelled one.
    EXPECT_TRUE(work.posted(false, {}, &old).files.empty());
    const auto posting = work.posted();
    EXPECT_EQ(reasons_of(posting), "");
    for (const auto &one : work.last.findings)
        ADD_FAILURE() << one.text;
    // And turned off, the flat cut needs a new one too.
    const auto levelled = work.last;
    ASSERT_EQ(work.turn(false), "");
    EXPECT_TRUE(work.posted(false, {}, &levelled).files.empty());
    EXPECT_EQ(reasons_of(work.posted()), "");
}
