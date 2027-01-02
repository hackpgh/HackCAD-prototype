/**
 * @file
 * Depth pictures of bodies and meshes (R-CAM-032).
 */
#include "relief_work.h"

#include "core/carving/from_model.h"
#include "core/queries.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <numbers>
#include <string>
#include <utility>
#include <variant>

#include <gtest/gtest.h>

namespace {

using core::carving::Seen;
using core::carving::seen_from;
using kernel::Vec3;
using pictures::Depths;
using reliefs::Bench;

constexpr Vec3 ABOVE{0, 0, 1};

/** A half sphere of 20 mm radius that lies on a plate of 60 x 60 x 5 mm, with its middle over the origin. */
std::string dome(Bench &bench) {
    const auto plate = bench.block(-30, -30, 60, 60, "5", "top", -5);
    bench.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"front","offset":0},"entities":[
        {"id":"line-1","kind":"line","start":[0,0],"end":[20,0]},{"id":"line-2","kind":"line","start":[0,20],"end":[0,0]},
        {"id":"arc-1","kind":"arc","center":[0,0],"radius":20,"startAngle":0,"endAngle":1.5707963267948966}],"constraints":[]})"));
    bench.good(commands::make("add_revolve", R"({"part":"part-1","sketch":"sketch-2","regions":[")" + bench.region("sketch-2") + R"("],"axis":"y"})"));
    bench.good(commands::make("add_combine", R"({"part":"part-1","body":")" + plate + R"(","others":["revolve-1"]})"));
    bench.expect_sound(plate);
    return plate;
}

json::Value view(const Bench &bench, const std::string &args) {
    auto shown = core::apart_views().at("depths_of_model")(bench.model(), *json::parse(args), {});
    const auto wrong = schema::check(shown, *schema::definition("view:depths_of_model"));
    EXPECT_FALSE(wrong) << *wrong;
    return shown;
}

double number(const json::Value &shown, const std::string &name) {
    const auto *found = shown.member(name);
    if (found)
        return *found->as<double>();
    ADD_FAILURE() << (shown.member("problem") ? *shown.member("problem")->as<std::string>() : "no " + name);
    return 0;
}

/** The triangles of a surface over a grid of `count` x `count` cells of 1 mm around the origin; `height` gives its points. */
kernel::Mesh surface(int count, const std::function<double(double, double)> &height) {
    kernel::Mesh made;
    for (int y = 0; y <= count; ++y)
        for (int x = 0; x <= count; ++x) {
            const double at_x = x - count / 2.0, at_y = y - count / 2.0;
            made.points.push_back({.position = {at_x, at_y, height(at_x, at_y)}, .normal = ABOVE});
        }
    const auto point = [&](int x, int y) { return static_cast<std::uint32_t>(y * (count + 1) + x); };
    for (int y = 0; y < count; ++y)
        for (int x = 0; x < count; ++x) {
            made.triangles.push_back({.points = {point(x, y), point(x + 1, y), point(x + 1, y + 1)}, .face = 0});
            made.triangles.push_back({.points = {point(x, y), point(x + 1, y + 1), point(x, y + 1)}, .face = 0});
        }
    return made;
}

Seen seen(const kernel::Mesh &mesh, double spacing = 0.5, const Vec3 &toward = ABOVE) {
    const auto found = seen_from(mesh, toward, spacing, {});
    const auto *why = std::get_if<core::Refusal>(&found);
    EXPECT_EQ(why ? why->reason : "", "");
    return why ? Seen() : std::get<Seen>(found);
}

void add_plate(kernel::Mesh &mesh, double half, double z) {
    const auto first = static_cast<std::uint32_t>(mesh.points.size());
    for (const auto &[x, y] : {std::pair{-half, -half}, {half, -half}, {half, half}, {-half, half}})
        mesh.points.push_back({.position = {x, y, z}, .normal = ABOVE});
    mesh.triangles.push_back({.points = {first, first + 1, first + 2}, .face = 0});
    mesh.triangles.push_back({.points = {first, first + 2, first + 3}, .face = 0});
}

} // namespace

// trace: R-CAM-032.TC-1, TC-3, TC-4, C1, C2, C3, C7, C8
TEST(depths_of_model, a_half_sphere_keeps_its_shape_at_true_scale_and_at_another_depth) {
    Bench bench;
    const auto body = dome(bench);
    const auto shown = view(bench, R"({"body":")" + body + R"("})");
    EXPECT_NEAR(number(shown, "width"), 60, 1e-6);
    EXPECT_NEAR(number(shown, "height"), 60, 1e-6);
    EXPECT_NEAR(number(shown, "range"), 20, 0.01) << "from the plate to the top";
    EXPECT_NEAR(number(shown, "spacing"), 0.1, 1e-6);
    EXPECT_NEAR(number(shown, "hidden"), 0, 1e-3);
    ASSERT_TRUE(shown.member("depths"));
    const auto depths = core::carving::depths_from(*shown.member("depths")->as<std::string>());
    ASSERT_TRUE(depths);
    EXPECT_EQ(depths->columns, 601U);

    const auto add = [&](const Depths &picture, double depth) { return bench.add(picture, R"(,"width":60,"raised":true,"depth":)" + pattern_work::number(depth)); };
    ASSERT_EQ(add(*depths, number(shown, "range")), "ok");
    EXPECT_NEAR(bench.top(10, 0), 17.321, 0.02);
    EXPECT_NEAR(bench.top(0, -10), 17.321, 0.02);
    ASSERT_EQ(bench.edit(R"("depth":10)"), "ok");
    EXPECT_NEAR(bench.top(10, 0), 8.660, 0.02);
    bench.good(commands::make("edit_extrude", R"({"feature":")" + body + R"(","distance":9})")); // TC-4
    EXPECT_NEAR(bench.top(10, 0), 8.660, 0.02) << "it keeps the picture of the model as it was";

    const auto again = pictures::read(core::carving::png_file(*depths)); // TC-3
    EXPECT_EQ(again.samples, depths->samples);
    ASSERT_EQ(add(again, 10), "ok");
    for (const auto &[x, y] : {std::pair{0.0, 0.0}, {10.0, 0.0}, {-7.0, 12.0}, {19.0, 1.0}, {28.0, 28.0}})
        EXPECT_NEAR(bench.top(x, y, "carved_relief-2"), bench.top(x, y), 0.01);
}

// trace: R-CAM-032.C1, C3
TEST(depths_of_model, a_relief_can_be_seen_again_in_seconds) {
    Bench bench;
    Depths dome{.columns = 300, .rows = 300, .samples = {}, .across = 300, .down = 300};
    for (double y = -149.5; y < 150; ++y)
        for (double x = -149.5; x < 150; ++x)
            dome.samples.push_back(static_cast<std::uint16_t>(65535 * std::sqrt(std::max(0.0, 1 - (x * x + y * y) / 22500))));
    ASSERT_EQ(bench.add(dome, R"(,"width":60,"depth":12)"), "ok");
    const auto start = std::chrono::steady_clock::now();
    const auto shown = view(bench, R"({"body":"carved_relief-1"})");
    const auto took = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    RecordProperty("seconds", std::to_string(took));
    EXPECT_LT(took, 20);
    EXPECT_NEAR(number(shown, "width"), 60, 1e-6);
    EXPECT_NEAR(number(shown, "range"), 12, 0.02);
}

// trace: R-CAM-032.C1, C8, TC-4
TEST(depths_of_model, the_side_it_is_seen_from_is_a_choice) {
    Bench bench;
    const auto body = dome(bench);
    const auto side = view(bench, R"({"body":")" + body + R"(","direction":[0,-1,0],"spacing":0.25})");
    EXPECT_NEAR(number(side, "width"), 60, 1e-6);
    EXPECT_NEAR(number(side, "height"), 25, 0.01);
    EXPECT_NEAR(number(side, "range"), 60, 0.01) << "where nothing is, it is as low as the back of the plate (C5)";
    const auto below = view(bench, R"({"body":")" + body + R"(","direction":[0,0,-1]})");
    EXPECT_NE(below.member("problem")->as<std::string>()->find("flat"), std::string::npos);
    EXPECT_NE(view(bench, R"({"body":"nothing"})").member("problem"), nullptr);
}

// trace: R-CAM-032.TC-2, C4
TEST(depths_of_model, a_missing_triangle_is_a_gap_and_flipped_ones_change_nothing) {
    const auto height = [](double x, double y) { return std::sqrt(std::max(0.0, 400 - x * x - y * y)); };
    const auto whole = surface(50, height);
    auto broken = whole;
    for (std::size_t i = 300; i < 310; ++i)
        std::swap(broken.triangles[i * 7].points[0], broken.triangles[i * 7].points[1]);
    const std::size_t gone = 2 * (25 * 50 + 30);
    broken.triangles.erase(broken.triangles.begin() + gone);
    const auto good = seen(whole, 0.25), other = seen(broken, 0.25);
    ASSERT_EQ(good.depths.samples.size(), other.depths.samples.size());
    std::size_t different = 0;
    for (std::size_t i = 0; i < good.depths.samples.size(); ++i)
        if (good.depths.samples[i] != other.depths.samples[i]) {
            ++different;
            const double x = static_cast<double>(i % good.depths.columns) * 0.25 - 25, y = 25 - static_cast<double>(i / good.depths.columns) * 0.25;
            EXPECT_TRUE(x > 5 && x < 6 && y > 0 && y < 1) << x << ", " << y;
            EXPECT_EQ(other.depths.samples[i], 0) << "nothing there: the lowest level (C5)";
        }
    EXPECT_GT(different, 0U);
}

// trace: R-CAM-032.TC-2, C6
TEST(depths_of_model, what_an_overhang_hides_is_told) {
    // A square table: a top of 40 x 40 at 20 mm over a plate of 60 x 60, both as sheets.
    kernel::Mesh table;
    add_plate(table, 30, 0);
    add_plate(table, 30, 1);
    add_plate(table, 20, 20);
    const auto found = seen(table);
    EXPECT_NEAR(found.hidden, 1600.0 / (3600 + 1600), 0.02) << "what it stands on does not count";
    EXPECT_NEAR(found.range, 19, 1e-9);
    const auto open = surface(40, [](double x, double) { return x / 4; });
    EXPECT_EQ(seen(open).hidden, 0);
}

// trace: R-CAM-032.C1, TC-4
TEST(depths_of_model, too_many_samples_are_put_further_apart) {
    const auto wide = surface(400, [](double x, double y) { return std::sin(x / 20) * std::cos(y / 20) * 5; });
    const auto found = seen(wide, 0.1);
    EXPECT_GT(found.spacing, 0.3);
    EXPECT_LE(found.depths.samples.size(), core::carving::MOST_SAMPLES);
    EXPECT_NEAR(found.depths.across, 400, 1e-9);
}

TEST(depths_of_model, a_reference_mesh_is_seen_too_and_it_can_be_stopped) {
    kernel::Mesh none;
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(seen_from(none, ABOVE, 0.1, {})));
    const auto some = surface(30, [](double x, double y) { return x * y / 40; });
    const auto stopped = seen_from(some, ABOVE, 0.1, [] { return true; });
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(stopped));
    EXPECT_EQ(std::get<core::Refusal>(stopped).reason, "");
}
