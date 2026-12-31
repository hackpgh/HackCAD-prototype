// The kernel adapter (R-FEAT-001 TC-1 to TC-3).
#include "core/kernel/history.h"
#include "core/kernel/kernel.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "mesh_checks.h"

using namespace kernel;
using std::numbers::pi;

namespace {

const Vec3 UP{0, 0, 1};

Outline rectangle(double x0, double y0, double x1, double y1) {
    return {Line{{x0, y0}, {x1, y0}}, Line{{x1, y0}, {x1, y1}}, Line{{x1, y1}, {x0, y1}}, Line{{x0, y1}, {x0, y0}}};
}

Outline polygon(const std::vector<Point2> &corners) {
    Outline outline;
    for (std::size_t i = 0; i < corners.size(); ++i)
        outline.push_back(Line{corners[i], corners[(i + 1) % corners.size()]});
    return outline;
}

Outline circle(double x, double y, double radius) { return {Circle{{x, y}, radius}}; }

// The name of the error, or "ok": what a failed comparison should print.
template <typename T> std::string outcome(const Result<T> &result) {
    return result ? "ok" : name(result.failure().error);
}

std::string extruded(const Outline &outer, const std::vector<Outline> &holes = {}, double distance = 10) {
    const auto result = extrude({outer, holes, {}}, UP, distance);
    if (!result) {
        EXPECT_FALSE(result.failure().reason.empty());
    }
    return outcome(result);
}

Measures measured(const Result<Shape> &shape) {
    EXPECT_EQ(outcome(shape), "ok");
    const auto result = shape ? measure(*shape) : Result<Measures>(shape.failure());
    EXPECT_EQ(outcome(result), "ok");
    return result ? *result : Measures{};
}

Mesh meshed(const Result<Shape> &shape, double chord, double angle) {
    EXPECT_EQ(outcome(shape), "ok");
    const auto result = shape ? tessellate(*shape, chord, angle) : Result<Mesh>(shape.failure());
    EXPECT_EQ(outcome(result), "ok");
    return result ? *result : Mesh{};
}

void expect_at(const Vec3 &point, double x, double y, double z) {
    EXPECT_NEAR(point.x, x, 1e-6);
    EXPECT_NEAR(point.y, y, 1e-6);
    EXPECT_NEAR(point.z, z, 1e-6);
}

} // namespace

// TC-1

TEST(kernel_extrude, a_rectangle_becomes_a_box) {
    const auto box = measured(extrude({rectangle(0, 0, 80, 40), {}, {}}, UP, 10));
    EXPECT_NEAR(box.volume, 32000, 0.001);
    EXPECT_NEAR(box.surface, 2 * (80 * 40 + 80 * 10 + 40 * 10), 0.001);
    expect_at(box.low, 0, 0, 0);
    expect_at(box.high, 80, 40, 10);
    EXPECT_EQ(box.faces, 6);
    EXPECT_EQ(box.edges, 12);
    EXPECT_EQ(box.corners, 8);
}

TEST(kernel_extrude, a_hole_goes_through) {
    const auto plate = measured(extrude({rectangle(0, 0, 80, 40), {circle(40, 20, 5)}, {}}, UP, 10));
    EXPECT_NEAR(plate.volume, 31214.602, 0.001);
    expect_at(plate.low, 0, 0, 0);
    expect_at(plate.high, 80, 40, 10);
    EXPECT_EQ(plate.faces, 7);
}

TEST(kernel_extrude, outlines_may_run_either_way_round) {
    const Outline backwards = polygon({{0, 0}, {0, 40}, {80, 40}, {80, 0}});
    const std::vector<Outline> holes{rectangle(10, 10, 20, 20), polygon({{30, 10}, {30, 20}, {40, 20}, {40, 10}})};
    for (const auto &outer : {rectangle(0, 0, 80, 40), backwards})
        EXPECT_NEAR(measured(extrude({outer, holes, {}}, UP, 10)).volume, 30000, 0.001);
}

TEST(kernel_extrude, arcs_bend_the_way_their_middle_point_says) {
    // A slot: two straight sides and a half circle at each end, or two bites instead of the half circles.
    const auto slot = [](double bulge) {
        return Outline{Line{{0, 0}, {30, 0}}, Arc{{30, 0}, {30 + bulge, 5}, {30, 10}}, Line{{30, 10}, {0, 10}},
                       Arc{{0, 10}, {-bulge, 5}, {0, 0}}};
    };
    EXPECT_NEAR(measured(extrude({slot(5), {}, {}}, UP, 10)).volume, 10 * (300 + 25 * pi), 0.001);
    EXPECT_NEAR(measured(extrude({slot(-5), {}, {}}, UP, 10)).volume, 10 * (300 - 25 * pi), 0.001);
}

TEST(kernel_extrude, any_plane_and_any_direction_out_of_it) {
    // On a plane seen from the front: x stays, the outline's y becomes z.
    const Plane front{{5, 6, 7}, {2, 0, 0}, {0, -3, 0}};
    const auto wall = measured(extrude({rectangle(0, 0, 80, 40), {}, front}, {0, -1, 0}, 10));
    EXPECT_NEAR(wall.volume, 32000, 0.001);
    expect_at(wall.low, 5, -4, 7);
    expect_at(wall.high, 85, 6, 47);

    // Below the plane, and leaning at 60°: the volume shrinks with the height.
    const auto below = measured(extrude({rectangle(0, 0, 80, 40), {circle(40, 20, 5)}, {}}, {0, 0, -7}, 10));
    EXPECT_NEAR(below.volume, 31214.602, 0.001);
    EXPECT_NEAR(below.low.z, -10, 1e-6);
    const auto leaning =
        measured(extrude({rectangle(0, 0, 80, 40), {circle(40, 20, 5)}, {}}, {1, 0, std::sqrt(3)}, 10));
    EXPECT_NEAR(leaning.volume, 31214.602 * std::sqrt(3) / 2, 0.001);
}

TEST(kernel_extrude, small_gaps_are_closed) {
    const Outline nearly{Line{{0, 0}, {80, 0}}, Line{{80, 5e-7}, {80, 40}}, Line{{80, 40}, {0, 40}},
                         Line{{0, 40}, {0, 5e-7}}};
    EXPECT_NEAR(measured(extrude({nearly, {}, {}}, UP, 10)).volume, 32000, 0.001);
}

// TC-2

TEST(kernel_errors, open_outlines) {
    Outline three_sides = rectangle(0, 0, 80, 40);
    three_sides.pop_back();
    EXPECT_EQ(extruded(three_sides), "open_profile");
    EXPECT_EQ(extruded(rectangle(0, 0, 80, 40), {three_sides}), "open_profile");
    EXPECT_EQ(extruded({}), "open_profile");

    Outline gap = rectangle(0, 0, 80, 40);
    gap[1] = Line{{80, 0.01}, {80, 40}};
    EXPECT_EQ(extruded(gap), "open_profile");
    EXPECT_EQ(extruded({Circle{{0, 0}, 5}, Line{{5, 0}, {6, 0}}}), "open_profile");
}

TEST(kernel_errors, crossing_outlines) {
    const struct {
        const char *what;
        Outline outer;
        std::vector<Outline> holes;
    } cases[] = {
        {"figure eight", polygon({{0, 0}, {80, 40}, {80, 0}, {0, 40}}), {}},
        {"uneven figure eight", polygon({{0, 0}, {80, 40}, {80, 0}, {0, 20}}), {}},
        {"corner on a corner", polygon({{0, 0}, {40, 20}, {80, 0}, {80, 40}, {40, 20}, {0, 40}}), {}},
        {"corner on a side", polygon({{0, 0}, {80, 0}, {80, 40}, {40, 0}, {0, 40}}), {}},
        {"side on a side", polygon({{0, 0}, {80, 0}, {80, 40}, {60, 40}, {60, 0}, {20, 0}, {20, 40}, {0, 40}}), {}},
        {"there and back", polygon({{0, 0}, {80, 0}}), {}},
        {"spike", polygon({{0, 0}, {80, 0}, {80, 40}, {80, 60}, {80, 40}, {0, 40}}), {}},
        {"shorter spike", polygon({{0, 0}, {80, 0}, {80, 60}, {80, 40}, {0, 40}}), {}},
        {"longer spike", polygon({{0, 0}, {80, 0}, {80, 40}, {80, 20}, {40, 20}, {0, 40}}), {}},
        {"arc there and back", {Arc{{0, 0}, {5, 5}, {10, 0}}, Arc{{10, 0}, {5, 5}, {0, 0}}}, {}},
        {"arc through a side",
         {Line{{0, 0}, {80, 0}}, Line{{80, 0}, {80, 10}}, Arc{{80, 10}, {40, -10}, {0, 10}}, Line{{0, 10}, {0, 0}}},
         {}},
        {"hole across the outline", rectangle(0, 0, 80, 40), {circle(80, 20, 5)}},
        {"hole touching the outline", rectangle(0, 0, 80, 40), {circle(75, 20, 5)}},
        {"hole with a corner on a corner", rectangle(0, 0, 80, 40), {polygon({{0, 0}, {20, 10}, {10, 20}})}},
        {"hole with a side on a side", rectangle(0, 0, 80, 40), {rectangle(0, 10, 20, 20)}},
        {"holes that touch at a corner",
         rectangle(0, 0, 80, 40),
         {rectangle(10, 10, 20, 20), rectangle(20, 20, 30, 30)}},
        {"holes that share a side", rectangle(0, 0, 80, 40), {rectangle(10, 10, 20, 20), rectangle(20, 10, 30, 20)}},
        {"holes that overlap", rectangle(0, 0, 80, 40), {circle(40, 20, 5), circle(46, 20, 5)}},
        {"the same hole twice", rectangle(0, 0, 80, 40), {circle(40, 20, 5), circle(40, 20, 5)}},
    };
    for (const auto &c : cases)
        EXPECT_EQ(extruded(c.outer, c.holes), "self_crossing") << c.what;
}

TEST(kernel_extrude, cusps_and_two_piece_outlines_are_fine) {
    const Outline half_disc{Line{{0, 0}, {10, 0}}, Arc{{10, 0}, {5, 5}, {0, 0}}};
    EXPECT_NEAR(measured(extrude({half_disc, {}, {}}, UP, 10)).volume, 10 * 12.5 * pi, 0.001);
    // The gap between a circle and the circle of half its size that touches it from inside at (10, 0).
    const Outline crescent{Arc{{10, 0}, {-10, 0}, {0, -10}}, Line{{0, -10}, {0, 0}}, Arc{{0, 0}, {5, 5}, {10, 0}}};
    EXPECT_NEAR(measured(extrude({crescent, {}, {}}, UP, 10)).volume, 10 * (75 * pi - 12.5 * pi), 0.001);
}

TEST(kernel_errors, holes_in_the_wrong_place) {
    EXPECT_EQ(extruded(rectangle(0, 0, 80, 40), {circle(200, 20, 5)}), "hole_outside");
    EXPECT_EQ(extruded(rectangle(0, 0, 80, 40), {circle(40, 20, 10), circle(40, 20, 5)}), "hole_outside");
    EXPECT_EQ(extruded(rectangle(0, 0, 80, 40), {circle(40, 20, 5), circle(40, 20, 10)}), "hole_outside");
    EXPECT_EQ(extruded(circle(40, 20, 5), {rectangle(0, 0, 80, 40)}), "hole_outside");
}

TEST(kernel_errors, distances_and_directions) {
    const Outline square = rectangle(0, 0, 80, 40);
    for (const double distance : {0.0, 0.001, -10.0})
        EXPECT_EQ(extruded(square, {}, distance), "zero_distance") << distance;
    EXPECT_EQ(extruded(square, {}, 0.0011), "ok");
    EXPECT_EQ(outcome(extrude({square, {}, {}}, {1, 1, 0}, 10)), "direction_in_plane");
    EXPECT_EQ(outcome(extrude({square, {}, {}}, {1000, 0, 0.01}, 10)), "zero_distance"); // 0.0001 mm thick
}

TEST(kernel_errors, numbers_that_cannot_be_used) {
    const Outline square = rectangle(0, 0, 80, 40);
    const double nan = std::numeric_limits<double>::quiet_NaN(), endless = std::numeric_limits<double>::infinity();
    EXPECT_EQ(extruded(square, {}, nan), "bad_input");
    EXPECT_EQ(extruded(square, {}, endless), "bad_input");
    EXPECT_EQ(extruded(rectangle(0, 0, nan, 40)), "bad_input");
    EXPECT_EQ(extruded(rectangle(0, 0, 1e9, 40)), "bad_input");
    EXPECT_EQ(extruded(circle(0, 0, 0)), "bad_input");
    EXPECT_EQ(extruded(circle(0, 0, -1)), "bad_input");
    EXPECT_EQ(extruded(circle(0, nan, 5)), "bad_input");
    EXPECT_EQ(extruded({Line{{0, 0}, {0, 0}}}), "bad_input");
    EXPECT_EQ(extruded({Arc{{0, 0}, {5, 0}, {10, 0}}, Line{{10, 0}, {0, 0}}}), "bad_input"); // a straight arc
    EXPECT_EQ(outcome(extrude({square, {}, {}}, {0, 0, 0}, 10)), "bad_input");
    EXPECT_EQ(outcome(extrude({square, {}, {{}, {0, 0, 1}, {0, 0, 1}}}, UP, 10)), "bad_input"); // no such plane
    EXPECT_EQ(outcome(box(1, 0, 1)), "bad_input");
    EXPECT_EQ(outcome(box(1, 1, nan)), "bad_input");

    const auto cube = box(1, 1, 1);
    ASSERT_EQ(outcome(cube), "ok");
    for (const auto &[chord, angle] : {std::pair{0.0, 15.0}, {nan, 15.0}, {0.1, 0.0}, {0.1, 91.0}, {0.1, nan}})
        EXPECT_EQ(outcome(tessellate(*cube, chord, angle)), "bad_input") << chord << ", " << angle;
}

TEST(kernel_errors, every_error_has_its_own_name) {
    std::set<std::string> names;
    for (int i = 0; i <= static_cast<int>(Error::kernel_failure); ++i)
        names.insert(name(static_cast<Error>(i)));
    EXPECT_EQ(names.size(), 34u); // six more for revolve, sweep and loft (#30), three for fillets (#40), four for patterns and bodies (#43), three for shells and drafts (#41), one for edge profiles (#47), three for diffusers and lips (#137)
}

// Create and combine

TEST(kernel_combine, join_cut_and_intersect) {
    const auto first = box(20, 20, 20);
    const auto second = extrude({rectangle(10, 0, 30, 20), {}, {}}, UP, 20); // half inside the first
    ASSERT_EQ(outcome(first), "ok");
    ASSERT_EQ(outcome(second), "ok");

    const auto joined = measured(combine(Boolean::join, *first, *second));
    EXPECT_NEAR(joined.volume, 12000, 0.001);
    EXPECT_EQ(joined.faces, 6); // one box again: faces in one surface are merged
    EXPECT_NEAR(measured(combine(Boolean::cut, *first, *second)).volume, 4000, 0.001);
    EXPECT_NEAR(measured(combine(Boolean::intersect, *first, *second)).volume, 4000, 0.001);
    EXPECT_NEAR(measured(first).volume, 8000, 0.001); // the shapes that went in are as they were
}

TEST(kernel_combine, volumes_of_crossing_pipes_add_up) {
    const auto up = extrude({circle(0, 0, 10), {}, {}}, UP, 60);
    const auto across = extrude({circle(0, 30, 6), {}, {{}, {0, 1, 0}, {1, 0, 0}}}, {1, 0, 0}, 30);
    const double both = measured(combine(Boolean::intersect, *up, *across)).volume;
    EXPECT_NEAR(measured(combine(Boolean::join, *up, *across)).volume + both, 6000 * pi + 1080 * pi, 0.01);
    EXPECT_NEAR(measured(combine(Boolean::cut, *up, *across)).volume + both, 6000 * pi, 0.01);
}

TEST(kernel_combine, nothing_left_is_an_error) {
    const auto little = box(10, 10, 10), large = box(20, 20, 20);
    const auto distant = extrude({rectangle(100, 0, 110, 10), {}, {}}, UP, 10);
    EXPECT_EQ(outcome(combine(Boolean::cut, *little, *large)), "empty_result");
    EXPECT_EQ(outcome(combine(Boolean::intersect, *little, *distant)), "empty_result");
    EXPECT_NEAR(measured(combine(Boolean::join, *little, *distant)).volume, 2000, 0.001); // two solids in one shape
}

// TC-3

TEST(kernel_mesh, a_cylinder_within_tolerance) {
    const auto mesh = meshed(extrude({circle(0, 0, 10), {}, {}}, UP, 10), 0.05, 15);
    std::set<std::uint32_t> faces;
    std::set<double> round;
    for (const auto &triangle : mesh.triangles) {
        faces.insert(triangle.face);
        Vec3 centre;
        bool flat = true;
        for (const auto i : triangle.points) {
            const auto &p = mesh.points.at(i).position;
            centre = {centre.x + p.x / 3, centre.y + p.y / 3, centre.z + p.z / 3};
            flat = flat && p.z == mesh.points.at(triangle.points[0]).position.z;
        }
        if (flat) {
            EXPECT_TRUE(std::abs(centre.z) < 1e-9 || std::abs(centre.z - 10) < 1e-9);
            continue;
        }
        EXPECT_NEAR(std::hypot(centre.x, centre.y), 10, 0.05);
        for (const auto i : triangle.points) {
            const auto &point = mesh.points.at(i);
            round.insert(std::round(std::atan2(point.position.y, point.position.x) * 1e6));
            EXPECT_NEAR(point.normal.x * 10, point.position.x, 1e-6); // straight out from the axis
            EXPECT_NEAR(point.normal.y * 10, point.position.y, 1e-6);
        }
    }
    EXPECT_EQ(faces, (std::set<std::uint32_t>{1, 2, 3}));
    EXPECT_GE(round.size(), 24u);
    EXPECT_TRUE(checks::look_at(mesh).closed);
}

TEST(kernel_mesh, tolerances_hold_for_other_sizes_and_shapes) {
    const struct {
        const char *what;
        Result<Shape> shape;
        double chord, angle;
    } cases[] = {
        {"only the angle matters", extrude({circle(0, 0, 10), {}, {}}, UP, 10), 5, 15},
        {"only the chord matters", extrude({circle(0, 0, 10), {}, {}}, UP, 10), 0.001, 45},
        {"a pin hole", extrude({rectangle(0, 0, 80, 40), {circle(40, 20, 0.1)}, {}}, UP, 10), 0.1, 15},
        {"a large drum", extrude({circle(0, 0, 2000), {}, {}}, UP, 10), 0.1, 15},
        {"a leaning cylinder", extrude({circle(0, 0, 10), {}, {}}, {1, 0, 1}, 20), 0.05, 10},
        {"crossing pipes",
         combine(Boolean::join, *extrude({circle(0, 0, 10), {}, {}}, UP, 60),
                 *extrude({circle(0, 30, 6), {}, {{}, {0, 1, 0}, {1, 0, 0}}}, {1, 0, 0}, 30)),
         0.05, 15},
    };
    for (const auto &c : cases) {
        const auto facts = checks::look_at(meshed(c.shape, c.chord, c.angle));
        const auto exact = measured(c.shape);
        EXPECT_TRUE(facts.closed) << c.what;
        EXPECT_LE(facts.worst_facet_angle, c.angle + 0.01) << c.what;
        EXPECT_LT(facts.worst_normal_length, 1e-9) << c.what;
        EXPECT_GT(facts.least_agreement, 0.5) << c.what; // normals point the way the triangles turn: outwards
        EXPECT_NEAR(facts.volume, exact.volume, exact.surface * c.chord) << c.what;
        EXPECT_NEAR(facts.surface, exact.surface, exact.surface * 0.03) << c.what;
    }
}

TEST(kernel_mesh, edges_follow_the_solid) {
    const auto plate = extrude({rectangle(0, 0, 80, 40), {circle(40, 20, 5)}, {}}, UP, 10);
    const auto mesh = meshed(plate, 0.02, 15);
    const auto counts = measured(plate);
    std::set<std::uint32_t> edges;
    std::set<std::array<double, 3>> corners_of_triangles;
    for (const auto &point : mesh.points)
        corners_of_triangles.insert({point.position.x, point.position.y, point.position.z});
    int round = 0;
    for (const auto &line : mesh.edges) {
        edges.insert(line.edge);
        ASSERT_GE(line.points.size(), 2u);
        for (const auto &p : line.points) // an edge lies exactly on the triangles beside it
            EXPECT_TRUE(corners_of_triangles.contains({p.x, p.y, p.z}));
        if (line.points.size() == 2)
            continue;
        ++round;
        for (std::size_t i = 1; i < line.points.size(); ++i) {
            const auto &a = line.points[i - 1], &b = line.points[i];
            EXPECT_NEAR(std::hypot((a.x + b.x) / 2 - 40, (a.y + b.y) / 2 - 20), 5, 0.02);
        }
    }
    EXPECT_EQ(round, 2);
    EXPECT_EQ(static_cast<int>(edges.size()), counts.edges);
    EXPECT_EQ(*edges.begin(), 1u);
    EXPECT_EQ(static_cast<int>(*edges.rbegin()), counts.edges);
}

TEST(kernel_mesh, meshing_leaves_the_shape_alone) {
    const auto cylinder = extrude({circle(0, 0, 10), {}, {}}, UP, 10);
    const auto fine = meshed(cylinder, 0.01, 15), coarse = meshed(cylinder, 1, 45), again = meshed(cylinder, 0.01, 15);
    EXPECT_LT(coarse.triangles.size(), fine.triangles.size());
    EXPECT_EQ(again.triangles.size(), fine.triangles.size());
    EXPECT_NEAR(measured(cylinder).high.x, 10, 1e-6);
}

// A leg stands in the middle of a face: its front cannot be pushed yet, and that is said instead of a crash (#139).
TEST(kernel_push, a_face_that_stands_within_another) {
    const auto base = extrude({rectangle(0, 0, 101.6, 50.8), {}, {}}, UP, 6.35);
    const auto leg = extrude({rectangle(0, 6.35, 50.8, 12.7), {}, {{0, 0, 6.35}}}, UP, 50.8);
    ASSERT_TRUE(base && leg);
    const auto bracket = combine(Boolean::join, *base, *leg);
    ASSERT_EQ(outcome(bracket), "ok");
    const auto faces = static_cast<std::uint32_t>(measure(*bracket)->faces);
    int refused = 0;
    for (std::uint32_t face = 1; face <= faces; ++face)
        if (const auto pushed = push_faces_traced(*bracket, {face}, 6.35); !pushed) {
            ++refused;
            EXPECT_EQ(pushed.failure().reason, "The faces around it cannot follow it.");
        }
    EXPECT_GE(refused, 1);
}

// A-KERN-1 K5, and more than it asks: the threads also share one shape.
TEST(kernel_threads, several_at_once) {
    const auto shared = extrude({rectangle(0, 0, 80, 40), {circle(40, 20, 5)}, {}}, UP, 10);
    ASSERT_EQ(outcome(shared), "ok");
    std::vector<std::string> problems(8);
    std::vector<std::thread> threads;
    for (std::size_t i = 0; i < problems.size(); ++i)
        threads.emplace_back([&, i] {
            for (int round = 0; round < 10 && problems[i].empty(); ++round) {
                const double radius = 2 + static_cast<double>(i);
                const auto pin = extrude({circle(15, 20, radius), {}, {}}, UP, 10);
                if (!pin) {
                    problems[i] = pin.failure().reason;
                    break;
                }
                const auto drilled = combine(Boolean::cut, *shared, *pin);
                const auto size = drilled ? measure(*drilled) : Result<Measures>(drilled.failure());
                const auto mesh = drilled ? tessellate(*drilled, 0.05, 15) : Result<Mesh>(drilled.failure());
                const auto shared_mesh = tessellate(*shared, 0.05, 15);
                if (!size || !mesh || !shared_mesh)
                    problems[i] = "an operation failed";
                else if (std::abs(size->volume - (32000 - 250 * pi - 10 * pi * radius * radius)) > 0.001)
                    problems[i] = "wrong volume";
                else if (!checks::look_at(*mesh).closed || !checks::look_at(*shared_mesh).closed)
                    problems[i] = "mesh not closed";
            }
        });
    for (auto &thread : threads)
        thread.join();
    EXPECT_EQ(problems, std::vector<std::string>(8));
}
