/**
 * @file
 * Reliefs from depth pictures as steps of a project (R-CAM-031).
 */
#include "relief_work.h"

#include "core/eval/model_carving.h"
#include "core/eval/preview.h"
#include "core/modules.h"
#include "core/session.h"

#include <chrono>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace {

using pictures::Depths;
using reliefs::Bench;

Depths ramp(std::uint32_t width, std::uint32_t height, unsigned bits) { return pictures::read(pictures::ramp_png(width, height, bits)); }

/** A cylinder that stands on the plane `top`. */
std::string circle(Bench &bench, double x, double y, double radius, double offset, double height) {
    const auto n = [](double value) { return pattern_work::number(value); };
    bench.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":)" + n(offset) + R"(},"entities":[{"id":"circle-1","kind":"circle","center":[)" +
                                                n(x) + "," + n(y) + R"(],"radius":)" + n(radius) + R"(}],"constraints":[]})"));
    bench.good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-)" + std::to_string(++bench.sketches) + R"(","regions":["circle-1"],"distance":)" + n(height) + "}"));
    return "extrude-" + std::to_string(++bench.extrudes);
}

} // namespace

// trace: R-CAM-031.TC-1, V1
TEST(carved_relief, a_ramp_comes_out_as_an_even_slope) {
    Bench bench;
    ASSERT_EQ(bench.add(ramp(256, 64, 8), R"(,"width":100,"depth":10)"), "ok");
    bench.expect_sound("carved_relief-1");
    EXPECT_NEAR(bench.top(-50 + 100 * 128 / 255.0, 3), -4.980, 0.002);
    for (int i = 1; i < 50; ++i) // V1: the slope is even
        ASSERT_NEAR(bench.top(-50 + 2 * i, -7), -10 + 0.2 * i, 0.002);
    const auto size = bench.measures("carved_relief-1");
    EXPECT_NEAR(size.high.x - size.low.x, 100, 1e-3);
    EXPECT_NEAR(size.high.y - size.low.y, 25, 1e-3);
    EXPECT_NEAR(size.high.z, 0, 1e-3);
    EXPECT_NEAR(size.low.z, -13, 1e-3) << "a base of 3 mm";
    EXPECT_NEAR(size.volume, 100 * 25 * (5 + 3), 0.5);
    EXPECT_NEAR(bench.told_of("step"), 0.0392, 0.0001);
    EXPECT_NEAR(bench.measures("carved_relief-1").volume, 100 * 25 * (3 + 5), 0.5) << "of a surface with many spans";

    ASSERT_EQ(bench.edit(R"("high":"black")"), "ok");
    EXPECT_NEAR(bench.top(-50 + 100 * 128 / 255.0, 3), -5.020, 0.002);
    EXPECT_NEAR(bench.top(-40, 0), -1, 0.002);

    ASSERT_EQ(bench.add(ramp(1024, 256, 16), R"(,"width":100,"depth":10)"), "ok");
    EXPECT_NEAR(bench.top(12.5, 0, "carved_relief-2"), -3.75, 0.002);
    EXPECT_NEAR(bench.told_of("step", "carved_relief-2"), 10.0 / 65535, 1e-7);
}

// trace: R-CAM-031.TC-2
TEST(carved_relief, sizes_follow_the_picture_and_wrong_ones_change_nothing) {
    Bench bench;
    const auto picture = ramp(200, 100, 8);
    ASSERT_EQ(bench.add(picture, R"(,"width":100,"depth":15,"base":4,"stock":19)"), "ok");
    EXPECT_NEAR(bench.told_of("height"), 50, 1e-9);
    const auto before = bench.document.snapshot();
    EXPECT_NE(bench.edit(R"("depth":0)").find("must be more than 0"), std::string::npos);
    EXPECT_NE(bench.edit(R"("base":6)").find("more than the stock is thick (19 mm)"), std::string::npos);
    EXPECT_NE(bench.add(picture, R"(,"width":100,"depth":15,"base":6,"stock":19)"), "ok");
    EXPECT_NE(bench.add(picture, R"(,"width":-4,"depth":15)"), "ok");
    EXPECT_EQ(bench.document.snapshot(), before);

    ASSERT_EQ(bench.edit(R"("height":80)"), "ok");
    EXPECT_NEAR(bench.told_of("height"), 80, 1e-9) << "no longer linked";
    ASSERT_EQ(bench.edit(R"("clear":["height","stock"],"width":60)"), "ok");
    EXPECT_NEAR(bench.told_of("height"), 30, 1e-9);
    ASSERT_EQ(bench.edit(R"("base":40)"), "ok");
}

// trace: R-CAM-031.TC-3, C8, C9
TEST(carved_relief, can_be_trimmed_and_combined_like_any_body) {
    Bench bench;
    ASSERT_EQ(bench.add(ramp(256, 128, 8), R"(,"width":100,"depth":10,"smoothing":2,"fade":5)"), "ok");
    bench.expect_sound("carved_relief-1");
    EXPECT_NEAR(bench.top(-49.999, 0), 0, 0.01) << "the edge is at the level around it";
    EXPECT_NEAR(bench.top(-40, 0), -9, 0.01);
    const auto size = bench.measures("carved_relief-1");
    EXPECT_LE(size.high.z, 1e-4);

    const auto disc = circle(bench, 0, 0, 20, -20, 30);
    bench.good(commands::make("add_combine", R"({"part":"part-1","body":"carved_relief-1","others":[")" + disc + R"("],"operation":"intersect"})"));
    bench.expect_sound("carved_relief-1");
    const auto trimmed = bench.measures("carved_relief-1");
    EXPECT_NEAR(trimmed.high.x, 20, 1e-3);
    EXPECT_NEAR(trimmed.volume, std::numbers::pi * 400 * 8, 20);

    const auto block = bench.block(-5, -5, 10, 10, "30", "top", -11);
    bench.good(commands::make("add_combine", R"({"part":"part-1","body":"carved_relief-1","others":[")" + block + R"("],"operation":"cut"})"));
    bench.expect_sound("carved_relief-1");
    EXPECT_NEAR(bench.top(0, 0), -11, 1e-6);
    EXPECT_NEAR(bench.top(8, 0), -4.2, 0.01);
    for (int x = -19; x <= 19; x += 2)
        for (int y = -5; y <= 5; y += 2)
            if (std::abs(x) > 5) {
                ASSERT_LE(bench.top(x, y), 1e-6);
                ASSERT_GE(bench.top(x, y), -10 - 1e-6);
            }
}

// trace: R-CAM-031.C9
TEST(carved_relief, lies_on_a_flat_face_and_follows_it) {
    Bench bench;
    const auto block = bench.block(0, 0, 200, 100, "20");
    ASSERT_EQ(bench.add(ramp(64, 32, 8), R"(,"width":40,"depth":5,"base":2,"raised":true,"x":10,"angle":90,"face":)" + Bench::face(block)), "ok");
    bench.expect_sound("carved_relief-1");
    const auto size = bench.measures("carved_relief-1");
    EXPECT_NEAR(size.high.z, 25, 1e-3) << "it stands on the face";
    EXPECT_NEAR(size.low.z, 18, 1e-3) << "and its base is in the part, so that both can be joined";
    EXPECT_NEAR(size.high.y - size.low.y, 40, 1e-3) << "a quarter turn";
    bench.good(commands::make("add_combine", R"({"part":"part-1","body":")" + block + R"(","others":["carved_relief-1"]})"));
    bench.expect_sound(block);
    EXPECT_NEAR(bench.measures(block).volume, 200 * 100 * 20 + 40 * 20 * 2.5, 2);

    ASSERT_EQ(bench.edit(R"("x":-20)"), "ok");
    bench.good(commands::make("edit_extrude", R"({"feature":")" + block + R"(","distance":30})"));
    EXPECT_NEAR(bench.measures(block).high.z, 35, 1e-3);
}

// trace: R-CAM-031.C9
TEST(carved_relief, is_wrapped_round_a_rod) {
    Bench bench;
    const auto rod = circle(bench, 0, 0, 30, 0, 80);
    const std::string side = R"(,"face":{"feature":")" + rod + R"(","path":")" + rod + R"(/circle-1/side"},"at":)";
    const auto place = bench.command("add_carved_relief", R"({"depths":)" + json::write(json::Value{core::carving::kept_text(ramp(64, 64, 8))}) + R"(,"width":40,"depth":4,"base":1,"raised":true)" + side + R"([30,0,40]})");
    ASSERT_EQ(place, "ok");
    bench.expect_sound("carved_relief-1");
    const auto size = bench.measures("carved_relief-1");
    const double half = 20.0 / 30; // the angle of half its width
    EXPECT_NEAR(size.high.z - size.low.z, 40, 1e-3);
    // Seen along y, its two ends are 40 mm apart round the rod, one 4 mm high.
    EXPECT_NEAR(size.high.y, std::max(34 * std::sin(half), 30 * std::sin(half)), 0.01);
    // The volume between radius 29 and a slope from 30 to 34 over the angle 2 * half: the integral of r dr.
    double wanted = 0;
    for (int i = 0; i < 10000; ++i) {
        const double r = 30 + 4 * (i + 0.5) / 10000;
        wanted += (r * r - 29 * 29) / 2 * (2 * half / 10000) * 40;
    }
    EXPECT_NEAR(size.volume, wanted, wanted * 1e-4);
    bench.good(commands::make("add_combine", R"({"part":"part-1","body":")" + rod + R"(","others":["carved_relief-1"]})"));
    bench.expect_sound(rod);
    EXPECT_NE(bench.edit(R"("width":400)"), "no answer");
    EXPECT_NE(bench.step(rod, "combine-1").failure.has_value() || bench.body(rod).failed.size(), 0U) << "it would meet itself on the way round";
}

// trace: R-CAM-031.TC-5, C11
TEST(carved_relief, is_undone_in_one_step_and_is_the_same_from_its_file) {
    Bench bench;
    const auto picture = ramp(300, 120, 16);
    ASSERT_EQ(bench.add(picture, R"(,"width":90,"depth":6,"smoothing":1)"), "ok");
    const auto made = bench.measures("carved_relief-1");
    bench.reopen();
    const auto again = bench.measures("carved_relief-1");
    EXPECT_EQ(again.volume, made.volume);
    EXPECT_EQ(bench.step("carved_relief-1", "carved_relief-1").id, "carved_relief-1");
    ASSERT_EQ(bench.edit(R"("depth":3)"), "ok") << "without the picture file";
    EXPECT_NEAR(bench.measures("carved_relief-1").low.z, -6, 1e-3);

    Bench other;
    ASSERT_EQ(other.add(picture, R"(,"width":90,"depth":6)"), "ok");
    other.document.undo();
    EXPECT_TRUE(other.model().parts[0]->features.empty());
    EXPECT_TRUE(other.model().geometry.empty());
    other.document.redo();
    EXPECT_EQ(other.model().parts[0]->features.size(), 1U);
}

TEST(carved_relief, no_smoothing_is_a_setting_that_is_not_there) {
    Bench bench;
    ASSERT_EQ(bench.add(ramp(64, 32, 8), R"(,"width":40,"depth":5,"smoothing":0,"fade":2)"), "ok");
    const auto &params = [&]() -> const json::Object & { return bench.model().parts[0]->features[0]->params; };
    EXPECT_FALSE(params().contains("smoothing"));
    EXPECT_TRUE(params().contains("fade"));
    ASSERT_EQ(bench.edit(R"("smoothing":1,"fade":0)"), "ok");
    EXPECT_TRUE(params().contains("smoothing"));
    EXPECT_FALSE(params().contains("fade"));
    EXPECT_EQ(bench.name_of_first(), "Relief 1");
}

TEST(carved_relief, a_picture_that_is_damaged_in_the_project_is_told) {
    Bench bench;
    ASSERT_NE(bench.command("add_carved_relief", R"({"depths":"nothing","width":40,"depth":5})"), "ok");
    ASSERT_EQ(bench.add(ramp(64, 32, 8), R"(,"width":40,"depth":5)"), "ok");
    auto model = bench.model();
    auto text = *model.geometry.begin()->second;
    text[text.size() / 2] = text[text.size() / 2] == 'A' ? 'B' : 'A';
    model.geometry.begin()->second = std::make_shared<const std::string>(text);
    const auto result = eval::evaluate(eval::plan_of(model), {.cache = bench.cache});
    ASSERT_TRUE(result);
    EXPECT_NE(result->body("carved_relief-1")->steps[0].failure->reason.find("damaged in the project file"), std::string::npos);
    model.geometry.clear();
    EXPECT_NE(eval::evaluate(eval::plan_of(model), {.cache = bench.cache})->body("carved_relief-1")->steps[0].failure->reason.find("missing in the project file"), std::string::npos);
}

// The panel opens a relief again without its file. trace: R-CAM-031.TC-5, C11
TEST(carved_relief, gives_its_depth_picture_back) {
    Bench bench;
    const auto picture = ramp(64, 32, 8);
    ASSERT_EQ(bench.add(picture, R"(,"width":40,"depth":5)"), "ok");
    const core::Session session(core::Project{bench.model(), nullptr});
    const auto look = [&](const std::string &id) {
        auto shown = core::views().at("depths_of_relief").read(session, *json::parse(R"({"feature":")" + id + "\"}"));
        EXPECT_EQ(schema::check(shown, *schema::definition("view:depths_of_relief")).value_or(""), "");
        return shown;
    };
    const auto shown = look("carved_relief-1");
    EXPECT_EQ(*shown.member("depths")->as<std::string>(), core::carving::kept_text(picture));
    EXPECT_EQ(*shown.member("report")->member("levels")->as<double>(), 256);
    EXPECT_TRUE(look("extrude-9").member("problem"));
}

TEST(carved_relief, sizes_can_be_formulas) {
    Bench bench;
    ASSERT_EQ(bench.parameter("sign", "80"), "ok");
    ASSERT_EQ(bench.add(ramp(64, 32, 8), R"(,"width":"sign","depth":"sign / 20")"), "ok");
    const auto size = bench.measures("carved_relief-1");
    EXPECT_NEAR(size.high.x - size.low.x, 80, 1e-3);
    EXPECT_NEAR(size.low.z, -7, 1e-3);
}

// The largest picture that a project keeps: seconds on this step, not minutes.
TEST(carved_relief, the_finest_one_is_made_in_seconds) {
    Bench bench;
    Depths large{.columns = 1024, .rows = 1024, .samples = {}, .across = 1024, .down = 1024};
    for (std::size_t y = 0; y < 1024; ++y)
        for (std::size_t x = 0; x < 1024; ++x)
            large.samples.push_back(static_cast<std::uint16_t>(32768 + 20000 * std::sin(static_cast<double>(x) / 40) * std::cos(static_cast<double>(y) / 55)));
    const auto start = std::chrono::steady_clock::now();
    ASSERT_EQ(bench.add(large, R"(,"width":200,"depth":10)"), "ok");
    bench.expect_sound("carved_relief-1");
    const auto mesh = kernel::tessellate(bench.body("carved_relief-1").solid->shape, 0.05, 15);
    ASSERT_TRUE(mesh);
    const auto took = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    RecordProperty("seconds", std::to_string(took));
    RecordProperty("triangles", std::to_string(mesh->triangles.size()));
    EXPECT_LT(took, 30);
    EXPECT_LT(bench.told_of("off"), 0.05);
}
