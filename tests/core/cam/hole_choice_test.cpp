// What the panel of an operation shows of holes, countersinks, taps and engraved lines: their size, the right bit and its numbers (SCR-CAM-02, R-CAM-013).
#include "../hole_parts.h"
#include "machined.h"
#include "round_bits.h"
#include "table_job.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;
using drawings::hole;
using drawings::plate;
using drawings::THROUGH;

namespace {

double number(const json::Value &value, const char *name) {
    const auto *found = value.member(name);
    return found && found->as<double>() ? *found->as<double>() : -1;
}

/** A plate with holes in a job that has the operations its shapes ask for. */
struct Shop : Machined {
    explicit Shop(const std::vector<std::string> &holes) : Machined(plate(holes, 100, 60, 20)) { EXPECT_EQ(add_job("extrude-1", shapeoko(), from_model()), ""); }
    const cam::Operation &operation(const std::string &type) const {
        for (const auto &one : job().setups[0].operations)
            if (one.type == type)
                return one;
        ADD_FAILURE() << "no " << type;
        return job().setups[0].operations.front();
    }
    /** All bits are the member's own. */
    json::Value choice(const std::string &type, std::vector<cam::Bit> bits, json::Object more = {}) const {
        for (auto &one : bits)
            one.owner = cam::BitOwner::space;
        more.emplace("operation", text(operation(type).id));
        more.emplace("bits", json::Value{json_of(bits)});
        return read("bit_choice", {std::move(more)});
    }
    std::string state(const std::string &type) const {
        const auto shown = read("jobs", {json::Object{{"machines", {json::Array{cam::to_json(shapeoko())}}}}});
        for (const auto &one : cam_work::list(cam_work::list(cam_work::list(shown, "jobs").at(0), "setups").at(0), "operations"))
            if (word(one, "type") == type)
                return word(one, "state") + " " + word(one, "problem");
        return "none";
    }
};

cam::Bit named(cam::Bit bit, const std::string &id) {
    bit.id = bit.name = id;
    return bit;
}

} // namespace

// tests: R-CAM-013/TC-6
TEST(hole_choice, a_drill_of_another_size_says_the_difference_and_a_flat_bit_can_stand_in) {
    Shop shop({hole("simple", custom(6), THROUGH, {{50, 30}})});
    const auto wide = named(drill(6.35), "wide"), narrow = named(flat(3.175), "narrow");
    const auto shown = shop.choice("drill", {wide, narrow}, {{"tool", text("wide")}});
    EXPECT_DOUBLE_EQ(number(*shown.member("measured"), "hole"), 6);
    ASSERT_TRUE(shown.member("difference"));
    EXPECT_NEAR(number(*shown.member("difference"), "value"), 0.35, 1e-9);
    EXPECT_EQ(word(*shown.member("difference"), "text"), "The hole is 6 mm wide and this drill 6.35 mm: 0.35 mm too wide.");
    EXPECT_NE(word(shown, "problem"), "");
    EXPECT_FALSE(shown.member("recommended"));
    EXPECT_NE(word(shown, "needed"), "");
    const auto &others = cam_work::list(shown, "substitutes");
    ASSERT_EQ(others.size(), 1u); // not the drill, which is wider than the hole
    EXPECT_EQ(word(*others[0].member("bit"), "id"), "narrow");
    EXPECT_NE(word(others[0], "text").find("round and round"), std::string::npos);

    // Accepted, it is no problem any more, in the panel and in the list of operations.
    const auto accepted = shop.choice("drill", {wide, narrow}, {{"tool", text("wide")}, {"settings", {json::Object{{"acceptedDifference", num(0.35)}}}}});
    EXPECT_EQ(word(accepted, "problem"), "");
    EXPECT_TRUE(accepted.member("difference"));
    const auto put = [&](json::Object settings) {
        return shop.refused("change_operation", {{"operation", text(shop.operation("drill").id)}, {"tool", text("wide")}, {"bit", cam::library_json(wide)}, {"settings", {std::move(settings)}}});
    };
    ASSERT_EQ(put({}), "");
    EXPECT_NE(shop.state("drill").find("wider than the hole"), std::string::npos) << shop.state("drill");
    ASSERT_EQ(put({{"acceptedDifference", num(0.35)}}), "");
    EXPECT_EQ(shop.state("drill"), "no_toolpath ");

    EXPECT_FALSE(shop.choice("drill", {named(drill(6.04), "right")}, {{"tool", text("right")}}).member("difference"));
}

// trace: R-CAM-013.C3
TEST(hole_choice, a_drill_shows_how_far_it_goes_down_at_a_time) {
    Shop shop({hole("simple", custom(3), THROUGH, {{50, 30}})});
    const auto pecks = [&](json::Object settings) {
        const auto shown = shop.choice("drill", {drill(3)}, {{"tool", text("feeder")}, {"settings", {std::move(settings)}}});
        return number(*shown.member("numbers"), "depth");
    };
    EXPECT_NEAR(pecks({}), 9, 1e-9);
    EXPECT_NEAR(pecks({{"depthPerPass", num(4)}}), 4, 1e-9);
    EXPECT_NEAR(pecks({{"depthPerPass", num(30)}}), 9, 1e-9);
}

// tests: R-CAM-013/TC-5
TEST(hole_choice, a_tap_shows_the_thread_and_a_feed_that_follows_from_its_speed) {
    Shop shop({hole("tapped", R"("M5")", deep(12), {{50, 30}})});
    const auto shown = shop.choice("tap", {tap(5, 0.8)}, {{"tool", text("feeder")}, {"settings", {at_speed(300)}}});
    EXPECT_DOUBLE_EQ(number(*shown.member("measured"), "hole"), 5); // the thread, not the hole that is drilled for it
    EXPECT_TRUE(shown.member("recommended"));
    const auto &numbers = *shown.member("numbers");
    EXPECT_NEAR(number(numbers, "feed"), 240, 1e-9);
    EXPECT_NEAR(number(numbers, "plunge"), 240, 1e-9);
    EXPECT_FALSE(numbers.member("chipLoad"));
    auto unknown = tap(5, 0.8);
    unknown.pitch.reset();
    EXPECT_NE(word(shop.choice("tap", {unknown}, {{"tool", text("feeder")}, {"settings", {at_speed(300)}}}), "ask").find("pitch"), std::string::npos);
}

// trace: R-CAM-013.C1, R-CAM-006.C1
TEST(hole_choice, the_shape_says_what_a_countersink_and_the_drill_before_a_bore_need) {
    Shop shop({hole("countersink", custom(4.8) + R"(,"head":9.8,"sinkAngle":82)", THROUGH, {{30, 30}})});
    const auto cone = shop.choice("countersink", {round_bit("countersink", 12, 20, 82)});
    EXPECT_NEAR(number(*cone.member("measured"), "head"), 9.8, 1e-6);
    EXPECT_NEAR(number(*cone.member("measured"), "hole"), 4.8, 1e-6);
    EXPECT_NEAR(number(*cone.member("measured"), "angle"), 82, 1e-3);
    EXPECT_TRUE(cone.member("recommended"));
}
