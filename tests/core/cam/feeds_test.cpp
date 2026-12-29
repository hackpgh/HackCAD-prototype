// Feeds and speeds (R-CAM-007): the presets, the limits of the machine, and which numbers are refused.
#include "bit_work.h"

#include <cmath>
#include <limits>

using namespace cam_work;

namespace {

cam::Numbers by(const std::string &preset, const cam::Limits &machine, const cam::Bit &bit = feeder()) { return cam::numbers(bit, "softwood", preset, {}, machine); }

json::Value fields(json::Object some) { return {std::move(some)}; }

/** A job with one pocket, cut with the feeder. */
struct Pocket : Mill {
    Pocket() {
        const auto body = board("Top", {0, 0, 0}, {20, 14, 0.75});
        EXPECT_EQ(add_job(body, shapeoko(), {{"material", text("softwood")}}), "");
        good("add_operation", {{"setup", text(job().setups.front().id)}, {"type", text("pocket")}, {"bit", cam::to_json(feeder())}});
    }
    std::string id() const { return job().setups.front().operations.front().id; }
    json::Object args(json::Object more) const {
        more.emplace("operation", text(id()));
        return more;
    }
    json::Value choice(json::Object more = {}) const {
        more.emplace("bits", json::Value{json_of({feeder()})});
        more.emplace("machine", cam::to_json(shapeoko()));
        return read("bit_choice", {args(std::move(more))});
    }
};

} // namespace

// trace: R-CAM-007.TC-1, TC-5, C1, C2, C6, C12, C13
TEST(feeds, the_three_presets_are_real_numbers) {
    EXPECT_NEAR(*by("gentle", limits()).feed, 1260, 1e-9);
    EXPECT_NEAR(*by("normal", limits()).feed, 1800, 1e-9);
    EXPECT_NEAR(*by("fast", limits()).feed, 2250, 1e-9);
    EXPECT_NEAR(*by("gentle", limits()).plunge, 378, 1e-9);
    EXPECT_NEAR(*by("normal", limits()).plunge, 540, 1e-9);
    EXPECT_NEAR(*by("fast", limits()).plunge, 675, 1e-9);
    EXPECT_EQ(*by("", limits()).feed, *by("normal", limits()).feed);
    EXPECT_FALSE(by("fast", limits()).feed_limited);
    // Fast never goes deeper than the source says, and Gentle stays above it.
    EXPECT_EQ(*by("fast", limits()).depth, 3);
    EXPECT_NEAR(*by("gentle", limits()).depth, 2.1, 1e-9);
}

// trace: R-CAM-007.TC-2, C3, C4, C5
TEST(feeds, the_machine_limits_the_speed_first_and_then_the_feed) {
    auto slow = limits();
    slow.lowest = 5000, slow.highest = 10000;
    const auto turned_down = by("normal", slow);
    EXPECT_EQ(turned_down.speed, 10000);
    EXPECT_NEAR(*turned_down.feed, 1000, 1e-9);
    EXPECT_TRUE(turned_down.speed_limited);
    EXPECT_FALSE(turned_down.feed_limited);

    auto weak = limits();
    weak.feed_xy = 2000;
    const auto held = by("fast", weak);
    EXPECT_EQ(*held.feed, 2000);
    EXPECT_TRUE(held.feed_limited);
    EXPECT_FALSE(held.speed_limited);
    weak.feed_z = 100;
    EXPECT_EQ(*by("fast", weak).plunge, 100);
    EXPECT_TRUE(by("fast", weak).plunge_limited);

    auto quick = limits();
    quick.lowest = 20000; // a spindle that cannot turn slowly: the feed goes up with it
    EXPECT_EQ(by("normal", quick).speed, 20000);
    EXPECT_NEAR(*by("normal", quick).feed, 2000, 1e-9);
}

// trace: R-CAM-007.TC-6, C15
TEST(feeds, a_feed_above_what_the_chip_load_gives_says_by_how_much) {
    const auto over = [](const std::string &preset, const cam::Limits &machine, const cam::Typed &typed = {}) { return cam::numbers(feeder(), "softwood", preset, typed, machine).over; };
    EXPECT_EQ(over("gentle", limits()), 0);
    EXPECT_EQ(over("normal", limits()), 0);
    EXPECT_EQ(over("fast", limits()), 25);
    EXPECT_NEAR(*by("fast", limits()).plain_feed, 1800, 1e-9);

    // The machine holds it back: part of the way, just to the feed of the chip load, and below it.
    auto weak = limits();
    for (const auto &[highest, percent] : {std::pair{2000.0, 11}, std::pair{1800.0, 0}, std::pair{1500.0, 0}}) {
        weak.feed_xy = highest;
        EXPECT_EQ(over("fast", weak), percent) << highest;
        EXPECT_TRUE(by("fast", weak).feed_limited) << highest;
    }
    // A slower spindle takes the feed down with it, so each edge still takes off a quarter more.
    auto slow = limits();
    slow.lowest = 5000, slow.highest = 10000;
    EXPECT_EQ(over("fast", slow), 25);
    EXPECT_NEAR(*by("fast", slow).plain_feed, 1000, 1e-9);

    EXPECT_EQ(over("normal", limits(), {.feed = 2700}), 50);
    EXPECT_EQ(over("fast", limits(), {.feed = 1800}), 0);
    EXPECT_EQ(over("normal", limits(), {.feed = 1801}), 1); // never less than one when it is above
}

// trace: R-CAM-007.C14
TEST(feeds, the_sources_of_a_bit_do_not_speak_for_numbers_that_somebody_typed) {
    Pocket pocket;
    auto known = feeder();
    known.unknown["sources"] = fields({{"numbers", fields({{"source", text("A chart")}, {"link", text("https://example.org")}, {"date", text("2026-12-28")}})}});
    EXPECT_EQ(pocket.choice({{"bits", json::Value{json_of({known})}}, {"tool", text("feeder")}}).member("sources"), nullptr);
    known.cutting["softwood"].note = "From the chart.";
    EXPECT_NE(pocket.choice({{"bits", json::Value{json_of({known})}}, {"tool", text("feeder")}}).member("sources"), nullptr);
}

// trace: R-CAM-007.TC-3, C7, C8, C9, C10
TEST(feeds, a_material_without_a_chip_load_has_no_feed_and_bad_numbers_are_refused) {
    Pocket pocket;
    const json::Value machine{json::Object{{"feedXY", num(5000)}, {"feedZ", num(1000)}, {"lowest", num(10000)}, {"highest", num(30000)}}};
    pocket.good("change_operation", pocket.args({{"settings", fields({{"feed", num(1800)}})}, {"limits", machine}}));
    const auto kept = [&] { return *pocket.job().setups.front().operations.front().settings.at("feed").as<double>(); };
    for (const double wrong : {0.0, -5.0, std::numeric_limits<double>::quiet_NaN(), 99999.0}) {
        EXPECT_NE(pocket.refused("change_operation", pocket.args({{"settings", fields({{"feed", num(wrong)}})}, {"limits", machine}})), "") << wrong;
        EXPECT_EQ(kept(), 1800) << wrong;
    }
    EXPECT_EQ(pocket.refused("change_operation", pocket.args({{"settings", fields({{"plungeFeed", num(1001)}})}, {"limits", machine}})), "The plunge feed can be at most 39.4 in/min on this machine.");
    EXPECT_NE(pocket.refused("change_operation", pocket.args({{"settings", fields({{"spindleSpeed", num(9000)}})}, {"limits", machine}})), "");

    pocket.good("change_job", {{"job", text("job-1")}, {"material", text("brass")}});
    const auto choice = pocket.choice();
    EXPECT_NE(word(choice, "ask").find("no chip load for brass"), std::string::npos);
    EXPECT_EQ(choice.member("numbers")->member("feed"), nullptr);
    EXPECT_EQ(choice.member("numbers")->member("plunge"), nullptr);
    EXPECT_EQ(kept(), 1800); // it counts again when the material does
}

// trace: R-CAM-007.C10, C11
TEST(feeds, a_preset_takes_typed_numbers_away) {
    Pocket pocket;
    pocket.good("change_operation", pocket.args({{"settings", fields({{"feed", num(900)}, {"depth", num(9)}})}}));
    EXPECT_EQ(*pocket.choice().member("numbers")->member("feed")->as<double>(), 900);
    pocket.good("change_operation", pocket.args({{"settings", fields({{"preset", text("gentle")}})}}));
    const auto numbers = *pocket.choice().member("numbers");
    EXPECT_NEAR(*numbers.member("feed")->as<double>(), 1260, 1e-9);
    EXPECT_EQ(*numbers.member("passes")->as<double>(), 5); // 9 mm deep in steps of 2.1
    EXPECT_EQ(word(*numbers.member("texts"), "speed"), "18000 rpm");
    EXPECT_EQ(word(*numbers.member("texts"), "feed"), "49.6 in/min");
}

// trace: R-CAM-007.TC-5, C12, C13
TEST(feeds, the_depth_per_pass_stays_within_the_published_one) {
    Pocket pocket;
    pocket.good("change_operation", pocket.args({{"settings", fields({{"depth", num(9)}})}}));
    for (const auto &[preset, passes] : {std::pair{"gentle", 5}, std::pair{"normal", 3}, std::pair{"fast", 3}}) {
        pocket.good("change_operation", pocket.args({{"settings", fields({{"preset", text(preset)}})}}));
        EXPECT_EQ(*pocket.choice().member("numbers")->member("passes")->as<double>(), passes) << preset;
    }
}

// trace: R-CAM-007.C8
TEST(feeds, without_a_material_the_material_is_asked_for) {
    Pocket pocket;
    pocket.good("change_job", {{"job", text("job-1")}, {"material", text("")}});
    if (const auto choice = pocket.choice(); word(*choice.member("material"), "id").empty())
        EXPECT_EQ(word(choice, "ask"), "Choose the material. How fast a bit may go depends on it.");
}
