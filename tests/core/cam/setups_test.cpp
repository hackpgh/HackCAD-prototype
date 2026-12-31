// A setup starts from the blank as the setups before leave it (R-CAM-040 C6 to C9).
#include "../hole_parts.h"
#include "core/cam/remaining.h"
#include "one_cut.h"
#include "random_shapes.h"
#include "round_bits.h"
#include "setups.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;

namespace {

/** 60 by 40 by 10 mm with 3 mm above it and 2 mm under it, faced on top in the first setup and cut out in the second. */
struct FacedThenCutOut : Several {
    FacedThenCutOut(const std::string &flip, bool zero_on_top, json::Object outline = cutting()) : Several(shaped(60, 40, 10, {}), {.margin = 10, .above = 3, .under = 2, .zero_on_top = zero_on_top}) {
        add("face", {}, flat(12));
        turn(flip);
        add("contour", walls(), flat(6), std::move(outline));
    }
};

} // namespace

// trace: R-CAM-040/TC-7
TEST(setups, a_cut_after_facing_goes_no_deeper_than_half_a_millimetre_into_the_table) {
    for (const std::string flip : {"none", "x", "y"})
        for (const bool on_top : {true, false}) {
            SCOPED_TRACE(flip + (on_top ? ", zero on top" : ", zero at the underside"));
            FacedThenCutOut mill(flip, on_top);
            Sheet sheet(mill.whole());
            for (std::size_t i = 0; i < 2; ++i) {
                mill.go(i);
                const auto path = mill.last();
                ASSERT_EQ(path.problem, "");
                auto frame = mill.piece->frame;
                frame.origin.z = sheet.touched(frame, on_top).value();
                auto left = sheet.lying(frame);
                const auto seen = sweep(left, path, end_of(*mill.work.tools[i].bit));
                sheet.take(frame, left);
                EXPECT_LT(seen.rapid, 1e-6);
                if (i == 1)
                    EXPECT_NEAR(seen.lowest, frame.in_machine({0, 0, sheet.box.low.z + (flip == "none" ? 0 : 12)}).z - cam::BELOW, 1e-6);
            }
        }
}

namespace {

/** Random parts with work on both sides, in blanks with some above and under them. */
struct RandomSetups : testing::TestWithParam<unsigned> {};

const std::vector<std::string> PLACES{"front_left", "front", "front_right", "left", "center", "right", "back_left", "back", "back_right"};

/** A pocket in the top and one in the underside, which may lie over each other, and a hole through the part. */
std::vector<std::string> worked_on_both_sides(random_shapes::Source &random, double width, double depth, double height) {
    auto steps = drawings::plate({}, width, depth, height);
    const double left = random.from(5, 12), front = random.from(5, 10);
    int number = 1;
    for (const bool under : {false, true})
        for (auto &one : on_top(under ? 0 : height, box(left, front, left + random.from(12, 16), front + random.from(12, 16)), random.from(2, height / 2 - 1), true, under)) {
            if (const auto place = one.find("SKETCH"); place != std::string::npos)
                one.replace(place, 6, std::to_string(number++));
            steps.push_back(std::move(one));
        }
    steps.push_back(drawings::hole("simple", R"("custom","diameter":9)", drawings::THROUGH, {{width - 9, depth - 9}}));
    return steps;
}

/** What the machine would do in the setup that is gone to: the bit goes through what is really left. */
void cut_setup(Several &mill, Sheet &sheet, int &cuts, int &noted, int *doubted = nullptr) {
    const auto &setup = mill.work.setups[mill.at];
    const auto model = mill.document().snapshot();
    const auto notes = cam::notes_of(*model, mill.work, mill.whole(), setup);
    const bool gone = std::ranges::any_of(notes, [](const std::string &one) { return one.starts_with("The zero is on the top of the blank, and "); });
    const auto doubt = cam::remaining(*model, mill.work, mill.whole(), setup).doubt;
    const double thick = sheet.reach(true) - sheet.reach(false);
    if (doubt) {
        ASSERT_TRUE(doubted) << doubt->why;
        ++*doubted;
        EXPECT_FALSE(notes.empty());
        EXPECT_LE(doubt->least, thick + 1e-6);
        EXPECT_GE(doubt->most, thick - 1e-6);
    } else {
        EXPECT_NEAR(mill.piece->blank_top - mill.piece->blank_bottom, thick, 1e-6) << "nothing is said about a thickness that is not certain";
    }
    auto frame = mill.piece->frame;
    const bool on_top = std::abs(mill.piece->blank_top) < 1e-6;
    // A member who is told that the zero is cut away measures it elsewhere; anybody else touches off where the program says.
    if (!gone) {
        const auto touched = sheet.touched(frame, on_top);
        ASSERT_TRUE(touched) << "nothing is said about a zero that is cut away";
        if (!doubt)
            EXPECT_NEAR(*touched, frame.origin.z, 1e-6) << "the zero is somewhere else than the program thinks";
        frame.origin.z = *touched;
    }
    noted += gone;
    const cam::Box real{{sheet.box.low.x, sheet.box.low.y, sheet.reach(false)}, {sheet.box.high.x, sheet.box.high.y, sheet.reach(true)}};
    const auto truth = cam::workpiece(mill.piece->body, real, frame).value();
    auto left = sheet.lying(frame);
    for (const auto &operation : setup.operations) {
        SCOPED_TRACE(operation.name + " in setup " + setup.name);
        const auto path = mill.path(operation);
        if (path.paths.empty())
            continue;
        ++cuts;
        const auto &bit = *cam::tool_in(mill.work, operation.tool)->bit;
        const auto seen = sweep(left, path, end_of(bit));
        EXPECT_LT(seen.rapid, 1e-6) << "a move through the air meets material";
        EXPECT_GE(seen.lowest, truth.blank_bottom - cam::BELOW - 1e-6) << "into the table";
        EXPECT_LE(truth.blank_top - seen.lowest, bit.mm(bit.cutting_length) + 1e-6) << "deeper than the bit cuts";
    }
    std::string where;
    EXPECT_EQ(missing_from(truth, left, where), 0) << "into the part at " << where;
    sheet.take(frame, left);
}

} // namespace

// trace: R-CAM-040/TC-8
TEST_P(RandomSetups, no_cut_goes_deeper_than_planned_in_what_the_setups_before_leave) {
    random_shapes::Source random(GetParam());
    int cuts = 0, noted = 0;
    for (int round = 0; round < 3; ++round) {
        const double height = random.from(9, 14);
        const Lies lies{.margin = std::vector<double>{3, 8, 10}[static_cast<std::size_t>(random.below(3))],
                        .above = random.below(4) == 0 ? 0.0 : random.from(1, 4),
                        .under = random.below(4) == 0 ? 0.0 : random.from(1, 4),
                        .flip = std::vector<std::string>{"none", "x", "y"}[static_cast<std::size_t>(random.below(3))],
                        .zero_on_top = random.below(2) == 0};
        Several mill(worked_on_both_sides(random, 50, 40, height), lies);
        mill.work.zero.place = PLACES[static_cast<std::size_t>(random.below(9))];
        const auto size = mill.whole().size();
        if (random.below(4) == 0)
            mill.work.zero.at = {random.from(1, size.x - 1), random.from(1, size.y - 1), random.below(2) ? size.z : 0};
        const int outline = random.below(3);
        for (int i = 0; i < 3; ++i) {
            if (i > 0)
                mill.turn(std::vector<std::string>{"none", "x", "y"}[static_cast<std::size_t>(random.below(3))]);
            if (random.below(3) > 0) {
                auto settings = cutting();
                if (random.below(3) == 0)
                    settings["depth"] = num(-0.5);
                mill.add("face", {}, flat(12), settings).on = random.below(5) > 0;
            }
            if (const auto floors = mill.floors(); !floors.empty() && random.below(2))
                mill.add("pocket", floors, flat(6));
            if (random.below(3) == 0)
                mill.add("bore", mill.round(), flat(6));
            if (i == outline)
                mill.add("contour", mill.walls(), flat(6), cutting({{"tabs", tabs(random.below(2) ? 4 : 0, 6, 2)}}));
        }
        Sheet sheet(mill.whole());
        for (std::size_t i = 0; i < mill.work.setups.size(); ++i) {
            SCOPED_TRACE("round " + std::to_string(round));
            mill.go(i);
            cut_setup(mill, sheet, cuts, noted);
            if (HasFatalFailure())
                return;
        }
    }
    EXPECT_GE(cuts, 6);
    RecordProperty("cuts", cuts);
    RecordProperty("noted", noted);
}

INSTANTIATE_TEST_SUITE_P(parts, RandomSetups, testing::Range(1U, 25U));

namespace {

/** Random parts with faces at several heights on both sides, whose blank comes off in pieces. */
struct RandomPieces : testing::TestWithParam<unsigned> {};

/** Steps and grooves across a part, from above and from below; no two of them meet. */
std::vector<std::string> stepped_on_both_sides(random_shapes::Source &random, double width, double depth, double height) {
    auto steps = drawings::plate({}, width, depth, height);
    int number = 1;
    for (const bool under : {false, true})
        for (int i = random.below(3); i > 0; --i) {
            const double from = i == 1 ? -1 : random.from(width / 2, width - 14), wide = i == 1 ? random.from(8, width / 2 - 2) : random.from(7, 12);
            const bool across = random.below(3) > 0;
            const auto shape = across ? box(from, -1, from + wide, depth + 1) : box(from, -1, from + wide, random.from(8, depth - 8));
            for (auto &one : on_top(under ? 0 : height, shape, random.from(1, height / 2 - 1), true, under)) {
                if (const auto place = one.find("SKETCH"); place != std::string::npos)
                    one.replace(place, 6, std::to_string(number++));
                steps.push_back(std::move(one));
            }
        }
    return steps;
}

} // namespace

// trace: R-CAM-040/TC-8
TEST_P(RandomPieces, what_several_cuts_leave_is_known_or_said_not_to_be_certain) {
    random_shapes::Source random(GetParam() + 500);
    const std::vector<std::string> flips{"none", "x", "y"};
    int cuts = 0, noted = 0, doubted = 0, taken = 0;
    for (int round = 0; round < 3; ++round) {
        const Lies lies{.margin = std::vector<double>{0, 2, 3, 8}[static_cast<std::size_t>(random.below(4))],
                        .above = random.from(1, 4),
                        .under = random.from(1, 4),
                        .flip = flips[static_cast<std::size_t>(random.below(3))],
                        .zero_on_top = random.below(2) == 0};
        Several mill(stepped_on_both_sides(random, 50, 40, random.from(9, 14)), lies);
        mill.work.zero.place = PLACES[static_cast<std::size_t>(random.below(9))];
        const int outline = random.below(6);
        for (int i = 0; i < 4; ++i) {
            if (i > 0)
                mill.turn(flips[static_cast<std::size_t>(random.below(3))]);
            const auto level = mill.faces([&](std::uint32_t face) { return mill.piece->facing(face) == 1; });
            for (const auto &face : level)
                if (random.below(4) > 0) {
                    auto &one = mill.add("pocket", {face}, flat(random.below(2) ? 6 : 4));
                    one.on = random.below(8) > 0;
                    if (random.below(10) == 0)
                        one.tool.clear();
                }
            if (random.below(6) == 0)
                mill.add("face", {}, flat(12));
            if (i == outline)
                mill.add("contour", mill.walls(), flat(6), cutting({{"tabs", tabs(random.below(2) ? 4 : 0, 6, 2)}}));
        }
        Sheet sheet(mill.whole());
        for (std::size_t i = 0; i < mill.work.setups.size(); ++i) {
            SCOPED_TRACE("round " + std::to_string(round));
            mill.go(i);
            taken += static_cast<int>(cam::remaining(*mill.document().snapshot(), mill.work, mill.whole(), mill.work.setups[i]).taken.size());
            cut_setup(mill, sheet, cuts, noted, &doubted);
            if (HasFatalFailure())
                return;
        }
    }
    RecordProperty("cuts", cuts);
    RecordProperty("noted", noted);
    RecordProperty("doubted", doubted);
    RecordProperty("taken", taken);
}

INSTANTIATE_TEST_SUITE_P(parts, RandomPieces, testing::Range(1U, 25U));

// trace: R-CAM-040/TC-8
TEST(setups, a_pocket_that_takes_all_of_the_top_counts_like_a_facing) {
    Several mill(shaped(60, 40, 10, {}), {.margin = 0, .above = 3, .under = 2});
    mill.add("pocket", mill.faces([&](std::uint32_t face) { return mill.piece->facing(face) == 1; }), flat(12));
    mill.turn("x");
    mill.add("bore", {}, flat(6));
    Sheet sheet(mill.whole());
    int cuts = 0, noted = 0;
    mill.go(0);
    cut_setup(mill, sheet, cuts, noted);
    EXPECT_EQ(cuts, 1);
    mill.go(1);
    EXPECT_NEAR(sheet.reach(true) - sheet.reach(false), 12, 1e-6);
    EXPECT_NEAR(mill.piece->blank_top - mill.piece->blank_bottom, 12, 1e-6);
}

// trace: R-CAM-040/TC-9
TEST(setups, a_change_of_what_comes_before_is_noticed) {
    FacedThenCutOut mill("x", true);
    const auto &model = *mill.document().snapshot();
    const auto thick = [&](const cam::Job &job) { return cam::remaining(model, job, mill.whole(), job.setups.back()).blank.size().z; };
    EXPECT_NEAR(thick(mill.work), 12, 1e-6);
    auto shallow = mill.work;
    shallow.setups[0].operations[0].settings["depth"] = num(-1); // leaves 1 mm above the part
    EXPECT_NEAR(thick(shallow), 13, 1e-6);
    auto off = mill.work;
    off.setups[0].operations[0].on = false;
    EXPECT_NEAR(thick(off), 15, 1e-6);
    auto deleted = mill.work;
    deleted.setups.erase(deleted.setups.begin());
    EXPECT_NEAR(thick(deleted), 15, 1e-6);
    auto turned = mill.work;
    std::swap(turned.setups[0], turned.setups[1]);
    EXPECT_NEAR(cam::remaining(model, turned, mill.whole(), turned.setups[0]).blank.size().z, 15, 1e-6);
}

// trace: R-CAM-040/TC-9
TEST(setups, what_was_made_before_the_change_is_out_of_date) {
    FacedThenCutOut bench("x", true); // for its bodies
    ASSERT_EQ(bench.add_job("extrude-1", shapeoko(), {{"blank", {json::Object{{"kind", text("body")}, {"body", text(bench.work.blank.body)}}}}}), "");
    bench.good("add_operation", {{"setup", text("setup-1")}, {"type", text("face")}, {"geometry", {json::Array{}}}});
    bench.good("add_setup", {{"job", text("job-1")}, {"flip", text("x")}});
    const auto facing = bench.job().setups[0].operations.back().id;
    ASSERT_EQ(bench.refused("change_operation", with_bit(facing, flat(12), cutting())), "");
    const auto second = [&](json::Object args = {}) { return bench.shown({shapeoko()}, std::move(args)); };
    const auto height = [&](const json::Value &job) {
        const auto &box = *list(job, "setups").at(1).member("box");
        return *box.member("high")->member("z")->as<double>() - *box.member("low")->member("z")->as<double>();
    };
    const auto before = second();
    const auto key = word(before, "key");
    EXPECT_NEAR(height(before), 12, 1e-6);
    EXPECT_EQ(*list(list(before, "setups").at(1), "notes").at(0).as<std::string>(), "Cut first what comes before: " + bench.job().setups[0].operations.back().name + " in setup " + bench.job().setups[0].name + " takes 3 mm off the blank. This setup counts on the 12 mm that are left.");
    EXPECT_TRUE(list(list(before, "setups").at(0), "notes").empty());
    const auto is_old = [&] { return word(second({{"simulated", {json::Object{{"job-1", text(key)}}}}}), "simulation"); };
    EXPECT_EQ(is_old(), "current");
    bench.good("change_operation", {{"operation", text(facing)}, {"settings", {json::Object{{"depth", num(-1)}}}}});
    EXPECT_EQ(is_old(), "out_of_date");
    EXPECT_NEAR(height(second()), 13, 1e-6);
    bench.good("change_operation", {{"operation", text(facing)}, {"on", {false}}});
    EXPECT_EQ(is_old(), "out_of_date");
    EXPECT_NEAR(height(second()), 15, 1e-6);
    EXPECT_TRUE(list(list(second(), "setups").at(1), "notes").empty());
}

// trace: R-CAM-040/TC-10
TEST(setups, a_zero_that_an_earlier_cut_takes_away_is_said) {
    for (const std::string flip : {"none", "x"}) {
        SCOPED_TRACE(flip);
        // The outline runs 3 mm beside the part, right over the corner of the blank.
        Several mill(shaped(60, 40, 10, {}), {.margin = 3});
        mill.add("contour", mill.walls(), flat(6));
        mill.turn(flip);
        const auto notes = [&] { return cam::notes_of(*mill.document().snapshot(), mill.work, mill.whole(), mill.work.setups[1]); };
        ASSERT_EQ(notes().size(), 1U);
        EXPECT_EQ(notes()[0], "The zero is on the top of the blank, and contour in setup A cuts the blank away there. Choose another place for the zero, or put it at the underside.");
        mill.work.zero.place = "center";
        EXPECT_TRUE(notes().empty());
        mill.work.zero = {.top = false};
        EXPECT_TRUE(notes().empty());
    }
}

// trace: R-CAM-040/TC-11
TEST(setups, tabs_that_a_facing_from_the_other_side_takes_off_are_said) {
    const auto said = [](double under) {
        Several mill(shaped(60, 40, 10, {}), {.margin = 10, .under = under});
        mill.add("contour", mill.walls(), flat(6), cutting({{"tabs", tabs(4, 6, 3)}}));
        mill.turn("x");
        mill.add("face", {}, flat(12));
        return cam::notes_of(*mill.document().snapshot(), mill.work, mill.whole(), mill.work.setups[1]);
    };
    ASSERT_EQ(said(4).size(), 1U);
    EXPECT_EQ(said(4)[0], "face takes off the tabs of contour in setup A, and what they hold comes loose. Cut the outline in the last setup.");
    ASSERT_EQ(said(1).size(), 1U);
    EXPECT_EQ(said(1)[0], "face leaves only 2 mm of the height of the tabs of contour in setup A.");
    EXPECT_TRUE(said(0).empty());
}

// trace: R-CAM-040/TC-12
TEST(setups, a_project_that_faces_nothing_before_keeps_its_cuts) {
    for (const std::string flip : {"none", "x"}) {
        Several mill(shaped(60, 40, 10, {{box(20, 10, 40, 30), -5}}), {.above = 3, .under = 2});
        mill.add("pocket", mill.floors(), flat(6));
        mill.add("contour", mill.walls(), flat(6));
        mill.turn(flip);
        const auto &setup = mill.work.setups[1];
        const auto left = cam::remaining(*mill.document().snapshot(), mill.work, mill.whole(), setup);
        EXPECT_TRUE(left.taken.empty());
        EXPECT_EQ(left.blank.low.z, mill.whole().low.z);
        EXPECT_EQ(left.blank.high.z, mill.whole().high.z);
    }
}
