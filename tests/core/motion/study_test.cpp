// Motion studies: how joints move over time, where they stop, and when a result is out of date (R-MOT-008, R-MOT-010).
#include "document_work.h"
#include "study_work.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <variant>
#include <vector>

namespace {

using namespace study_work;
using link_work::FourBars;
using link_work::PI;

constexpr double CLOSE = 0.001;

std::string all_of(const std::vector<std::string> &texts) {
    std::string all;
    for (const auto &one : texts)
        all += (all.empty() ? "" : " ") + one;
    return all;
}

// R-MOT-008 TC-1: crank 6, coupler 30, rocker 18, ground 28 mm at 60 rpm. The rocker's ends are where crank and coupler lie in line:
// cos = (18² + 28² - 36²) / (2 · 18 · 28) and cos = (18² + 28² - 24²) / (2 · 18 · 28), which are 42.6 degrees apart.
TEST(MotionStudy, TurnsAMotorOnceAndTellsHowFarAPartSwings) {
    Lamp lamp;
    const auto stood = document_work::text(lamp.document());
    const auto run = ran(lamp, lamp.study);
    EXPECT_EQ(run.problem, "");
    ASSERT_GE(run.times.size(), 181U);
    EXPECT_NEAR(run.times.back(), 1, 1e-9);
    const auto &crank = track(run, lamp.crank), &rocker = track(run, lamp.swing);
    for (std::size_t i = 1; i < run.times.size(); ++i) {
        ASSERT_LE(run.times[i] - run.times[i - 1], 0.1);
        ASSERT_LE(std::abs(crank.values[i] - crank.values[i - 1]), 2 + 1e-6);
    }
    const auto low = [](double reach) { return std::acos((18.0 * 18 + 28 * 28 - reach * reach) / (2 * 18 * 28)) * 180 / PI; };
    EXPECT_NEAR(rocker.highest - rocker.lowest, low(36) - low(24), 0.1);
    EXPECT_NEAR(rocker.highest - rocker.lowest, 42.6, 0.1);
    EXPECT_EQ(rocker.range, "swings 43°");
    EXPECT_EQ(crank.range, "turns 360°");
    ASSERT_EQ(run.plots.size(), 1U);
    EXPECT_EQ(run.tracks[run.plots.front()].way.mate, lamp.swing) << "the part on the ground that the motor moves, not the motor";
    EXPECT_TRUE(run.halts.empty());
    EXPECT_EQ(document_work::text(lamp.document()), stood);
}

// R-MOT-008 TC-2, the part without a window: another length makes the result an old one, and the study gives the new range.
TEST(MotionStudy, IsOutOfDateWhenAPartItMovesIsAnother) {
    Lamp lamp;
    const auto before = key(lamp, lamp.study);
    run(lamp, params_fixtures::edit(lamp.length, "15 mm"));
    lamp.act("settle_mates", "{}"); // as the window does when the shapes are there
    EXPECT_NE(key(lamp, lamp.study), before);
    const auto after = ran(lamp, lamp.study);
    EXPECT_NEAR(track(after, lamp.swing).highest - track(after, lamp.swing).lowest, 51.0, 0.1);
    EXPECT_EQ(track(after, lamp.swing).range, "swings 51°");
    while (key(lamp, lamp.study) != before && lamp.undo()) {
    }
    EXPECT_EQ(key(lamp, lamp.study), before) << "after undo it is as it was asked for";
    lamp.act("edit_study", R"({"study":)" + in_quotes(lamp.study) + R"(,"name":"Flap"})");
    EXPECT_EQ(key(lamp, lamp.study), before) << "a name changes nothing of what was found";
    lamp.act("edit_drive", R"({"drive":)" + in_quotes(lamp.model().drives.front()->id) + R"(,"speed":30})");
    EXPECT_NE(key(lamp, lamp.study), before);
}

// R-MOT-008 TC-4: a crank of 17 mm cannot pass where the other two bars lie folded, 30 - 18 = 12 mm long.
TEST(MotionStudy, EndsAtTheLastPlaceThatThePartsCanReach) {
    FourBars bars(17, 30, 18, 28, 90);
    bars.act("add_drive", R"({"mate":)" + in_quotes(bars.crank) + R"(,"speed":60})");
    const auto run = ran(bars, add(bars, R"({"kind":"turn"})"));
    const double there = 270 - std::acos((17.0 * 17 + 28 * 28 - 12 * 12) / (2 * 17 * 28)) * 180 / PI;
    const auto &crank = track(run, bars.crank);
    ASSERT_EQ(run.halts.size(), 1U);
    EXPECT_EQ(run.halts.front().way.mate, bars.crank);
    EXPECT_NEAR(run.halts.front().value, there, 0.1);
    EXPECT_EQ(run.halts.front().moment, run.times.size() - 1) << "nothing is drawn past it";
    EXPECT_NEAR(crank.values.back(), there, 0.1);
    EXPECT_NEAR(run.times.back(), there / 360, 1e-3);
    EXPECT_NE(run.halts.front().words.find("Crank"), std::string::npos) << run.halts.front().words;
}

// R-MOT-008 TC-5: gears of 20 and 60 teeth; the table follows a free pinion.
TEST(MotionStudy, IsNotNeededToTryALinkByHand) {
    Machine bench;
    const auto pinion = bench.wheel(100, 100), table = bench.wheel(300, 100);
    bench.link("gears", pinion, table, R"(,"sizes":{"teeth":20,"driven_teeth":60})");
    const auto wheel = bench.mate(pinion).moving.place;
    bench.act("move_instances", R"({"instances":[)" + in_quotes(wheel) + R"(],"by":)" + mate_work::turned(20, 0, 0, 0) + "}");
    const double turned = bench.value(pinion);
    EXPECT_GT(std::abs(turned), 1);
    EXPECT_NEAR(bench.value(table), -turned / 3, CLOSE);
    bench.bring(pinion, 90);
    EXPECT_NEAR(std::abs(bench.value(table)), 30, CLOSE);
    bench.undo();
    EXPECT_NEAR(bench.value(pinion), turned, CLOSE) << "one movement is one step";
}

// R-MOT-010 TC-1: the slide, the pan axis and both; the motor goes with the slide.
TEST(TestFullTravel, BringsEachJointToItsLimitsAndThenAll) {
    Slide slide;
    const auto stood = document_work::text(slide.document());
    const auto study = add(slide, R"({"kind":"travel"})");
    const auto run = ran(slide, study);
    ASSERT_EQ(run.legs.size(), 3U) << all_of(run.notes) << run.problem;
    EXPECT_NE(run.legs[0].name.find("Carriage"), std::string::npos) << run.legs[0].name;
    EXPECT_NE(run.legs[1].name.find("Wheel"), std::string::npos) << run.legs[1].name;
    EXPECT_EQ(run.legs[2].name, "All together");
    const auto &carriage = track(run, slide.slider).values, &pan = track(run, slide.pan).values, &motor = track(run, slide.motor).values;
    const auto ends = [&](const std::vector<double> &values, const assembly::Leg &leg) {
        return std::ranges::minmax(std::vector(values.begin() + static_cast<long>(leg.first), values.begin() + static_cast<long>(leg.last) + 1));
    };
    const auto slid = ends(carriage, run.legs[0]), panned = ends(pan, run.legs[1]), still = ends(pan, run.legs[0]), waits = ends(carriage, run.legs[1]);
    EXPECT_NEAR(slid.min, 0, CLOSE);
    EXPECT_NEAR(slid.max, 500, CLOSE);
    EXPECT_NEAR(panned.min, -45, CLOSE);
    EXPECT_NEAR(panned.max, 45, CLOSE);
    EXPECT_NEAR(still.min, 10, CLOSE);
    EXPECT_NEAR(still.max, 10, CLOSE);
    EXPECT_NEAR(waits.min, 100, CLOSE);
    EXPECT_NEAR(waits.max, 100, CLOSE);
    EXPECT_NEAR(ends(carriage, run.legs[2]).max, 500, CLOSE);
    EXPECT_NEAR(ends(pan, run.legs[2]).max, 45, CLOSE);
    for (std::size_t i = 0; i < run.times.size(); ++i)
        ASSERT_NEAR(std::abs(motor[i]) / 360 * 40, carriage[i], 0.01) << "20 teeth of 2 mm are 40 mm for each turn";
    for (const auto &leg : run.legs) {
        EXPECT_NEAR(carriage[leg.last], 100, CLOSE);
        EXPECT_NEAR(pan[leg.last], 10, CLOSE);
    }
    EXPECT_NEAR(slide.value(slide.slider), 100, CLOSE);
    EXPECT_NEAR(slide.value(slide.pan), 10, CLOSE);
    slide.undo();
    EXPECT_EQ(document_work::text(slide.document()), stood) << "the study is one step, and its movement none";
}

// R-MOT-010 TC-2: one full turn, and a slider without an end is named.
TEST(TestFullTravel, TurnsAFreeWheelOnceAndLeavesOutWhatHasNoEnd) {
    Machine bench;
    const auto wheel = bench.wheel(300, 300), free = bench.slide();
    const auto run = ran(bench, add(bench, R"({"kind":"travel"})"));
    ASSERT_EQ(run.legs.size(), 1U);
    const auto &turned = track(run, wheel);
    EXPECT_NEAR(turned.highest - turned.lowest, 360, CLOSE);
    EXPECT_NEAR(track(run, free).highest, track(run, free).lowest, CLOSE);
    EXPECT_NE(all_of(run.notes).find("left out: no limits"), std::string::npos) << all_of(run.notes);
}

// A linkage has one thing to turn: what goes with it in its loop is not tested as if it were free.
TEST(TestFullTravel, TestsAClosedLoopThroughOneOfItsJoints) {
    Lamp lamp;
    const auto run = ran(lamp, add(lamp, R"({"kind":"travel"})"));
    ASSERT_EQ(run.legs.size(), 1U) << all_of(run.notes);
    EXPECT_EQ(run.problem, "");
    EXPECT_NEAR(track(run, lamp.crank).highest - track(run, lamp.crank).lowest, 360, CLOSE);
    EXPECT_NE(all_of(run.notes).find("closed loop"), std::string::npos);
}

// Keys are where a joint stands at a time; it goes evenly from one to the next, and stops where its limit is.
TEST(CustomStudy, GoesFromValueToValue) {
    Slide slide;
    const auto row = [&](const std::string &joint, const std::string &freedom, const std::string &keys) {
        return R"({"mate":)" + in_quotes(joint) + R"(,"freedom":)" + in_quotes(freedom) + R"(,"keys":[)" + keys + "]}";
    };
    const auto study = add(slide, R"({"kind":"custom","rows":[)" + row(slide.slider, "travel", R"({"time":0,"value":100},{"time":2,"value":300})") + "," +
                                      row(slide.pan, "turn", R"({"time":1,"value":0},{"time":2,"value":-45})") + "]}");
    const auto run = ran(slide, study);
    EXPECT_EQ(run.problem, "");
    EXPECT_NEAR(run.times.back(), 2, 1e-9);
    for (std::size_t i = 0; i < run.times.size(); ++i) {
        ASSERT_NEAR(track(run, slide.slider).values[i], 100 + 100 * run.times[i], CLOSE);
        ASSERT_NEAR(track(run, slide.pan).values[i], run.times[i] < 1 ? 0 : -45 * (run.times[i] - 1), CLOSE);
    }
    slide.act("edit_study", R"({"study":)" + in_quotes(study) + R"(,"rows":[)" + row(slide.slider, "travel", R"({"time":0,"value":400},{"time":2,"value":600})") + "]}");
    const auto beyond = ran(slide, study);
    ASSERT_EQ(beyond.halts.size(), 1U);
    EXPECT_NEAR(beyond.halts.front().value, 500, CLOSE);
    EXPECT_NEAR(beyond.times.back(), 1, 0.01);
}

// A stop is no result, and a project without joints says what is missing.
TEST(MotionStudy, GivesNothingWhenItIsStopped) {
    Lamp lamp;
    const auto model = lamp.model();
    int asked = 0;
    EXPECT_FALSE(assembly::run_study(model, *assembly::find_study(model, lamp.study), [&] { return ++asked > 50; }));
    EXPECT_LT(asked, 60);
}

// What was asked is stored, goes with its joints and is taken away with the last of them.
TEST(MotionStudy, IsStoredAsWhatWasAsked) {
    Lamp lamp;
    lamp.act("edit_study", R"({"study":)" + in_quotes(lamp.study) + R"(,"plots":[{"mate":)" + in_quotes(lamp.swing) + R"(,"freedom":"turn"}],"references":false})");
    const auto text = core::write(lamp.model());
    const auto read = core::read(text);
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    EXPECT_EQ(core::write(std::get<core::Model>(read)), text);
    const auto study = std::get<core::Model>(read).studies.front();
    EXPECT_EQ(study->mate, lamp.crank);
    EXPECT_FALSE(study->references);
    EXPECT_EQ(text.find("42."), std::string::npos) << "no result";
    lamp.act("delete_mates", R"({"mates":[)" + in_quotes(lamp.swing) + "]}");
    EXPECT_TRUE(lamp.model().studies.front()->plots.empty());
    lamp.act("delete_mates", R"({"mates":[)" + in_quotes(lamp.crank) + "]}");
    EXPECT_TRUE(lamp.model().studies.empty());
    lamp.undo();
    EXPECT_EQ(lamp.model().studies.size(), 1U);
}

} // namespace
