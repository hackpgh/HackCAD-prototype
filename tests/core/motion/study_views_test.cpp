// What the window reads of motion studies: the stored ones, a run with its frames, what was hit, and when a result is an old one.
#include "study_work.h"

#include <string>

namespace {

using namespace study_work;
using assembly_work::number_of;
using assembly_work::text_of;

const json::Array &list(const json::Value &of, const char *name) { return *of.member(name)->as<json::Array>(); }

// R-MOT-008 C1, C2, C4, C5: a run has as many places and values as frames, and its key goes with the parts.
TEST(StudyViews, GiveTheFramesAndTheCurves) {
    Lamp lamp;
    const auto asked = R"({"study":)" + in_quotes(lamp.study) + "}";
    const auto all = lamp.look("studies");
    ASSERT_EQ(list(all, "studies").size(), 1U);
    const auto &study = list(all, "studies")[0];
    EXPECT_EQ(text_of(study, "kind"), "turn");
    EXPECT_NE(text_of(study, "name").find("One turn of "), std::string::npos) << text_of(study, "name");
    EXPECT_EQ(list(all, "ways").size(), 4U);
    ASSERT_EQ(list(all, "motors").size(), 1U);
    EXPECT_EQ(text_of(list(all, "motors")[0], "mate"), lamp.crank);

    const auto run = lamp.apart("motion_study", asked);
    EXPECT_EQ(text_of(run, "problem"), "");
    const auto frames = list(run, "times").size(), moved = list(run, "moved").size();
    ASSERT_GE(frames, 181U);
    ASSERT_EQ(list(run, "frames").size(), frames);
    for (const auto &frame : list(run, "frames"))
        ASSERT_EQ(frame.as<json::Array>()->size(), moved * 12);
    const auto &rocker = list(run, "tracks")[static_cast<std::size_t>(*list(run, "plots")[0].as<double>())];
    EXPECT_EQ(text_of(rocker, "range"), "swings 43°");
    EXPECT_EQ(text_of(rocker, "unit"), "°");
    EXPECT_EQ(list(rocker, "values").size(), frames);
    EXPECT_EQ(text_of(list(run, "parameters")[0], "value"), "18 mm");

    const auto key = text_of(run, "key");
    EXPECT_EQ(text_of(study, "key"), key);
    EXPECT_EQ(text_of(lamp.look("study_key", asked), "key"), key);
    mate_work::run(lamp, params_fixtures::edit(lamp.length, "15 mm"));
    lamp.act("settle_mates", "{}");
    EXPECT_NE(text_of(lamp.look("study_key", asked), "key"), key);
    EXPECT_EQ(text_of(lamp.look("study_key", R"({"study":"study-99"})"), "key"), "");
    EXPECT_NE(text_of(lamp.apart("motion_study", R"({"study":"study-99"})"), "problem"), "");
}

// R-MOT-009, R-MOT-010: both checks say what they are of, and a study that is gone is not one without collisions.
TEST(StudyViews, SayWhatWasChecked) {
    Slide slide;
    const auto travel = add(slide, R"({"kind":"travel"})"), press = add(slide, R"({"kind":"press"})");
    const auto found = slide.apart("motion_collisions", R"({"study":)" + in_quotes(travel) + R"(,"complete":true})");
    EXPECT_EQ(text_of(found, "key"), key(slide, travel));
    EXPECT_NE(text_of(found, "verdict"), "unchecked") << json::write(found);
    const auto gone = slide.apart("motion_collisions", R"({"study":"study-99"})");
    EXPECT_EQ(text_of(gone, "verdict"), "unchecked");
    EXPECT_EQ(text_of(gone, "headline").rfind("Not checked", 0), 0U);
    EXPECT_EQ(text_of(slide.apart("button_presses", R"({"study":)" + in_quotes(press) + "}"), "headline"), "Not checked: no switch with a button is in this project.");
}

} // namespace
