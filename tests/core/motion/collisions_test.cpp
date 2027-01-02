// Parts that hit each other during a motion study, those that come close, and what was not checked (R-MOT-009).
#include "core/assembly/study_collisions.h"

#include "study_work.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

using namespace study_work;
using assembly::Verdict;

assembly::Collisions checked(const core::Model &model, const std::string &study, bool complete = false, const std::function<bool()> &stop = [] { return false; }) {
    const auto asked = assembly::find_study(model, study);
    if (!asked) {
        ADD_FAILURE() << "there is no study " << study;
        return {};
    }
    const auto run = *assembly::run_study(model, *asked, [] { return false; });
    EXPECT_EQ(run.problem, "");
    return assembly::study_collisions(model, *asked, run, complete, stop);
}

/** Of the project as it is when the study exists, whichever argument is worked out first. */
assembly::Collisions checked(const mate_work::Bench &bench, const std::string &study, bool complete = false, const std::function<bool()> &stop = [] { return false; }) { return checked(bench.model(), study, complete, stop); }

/** A block of so many millimetres along x that slides away from the origin over a frame, and what stands in its way. */
struct Rail : Machine {
    std::string block, joint;
    double length, forward = 1;
    explicit Rail(double its_length, double highest = 500) : length(its_length) {
        block = place(box("Block", length, 40, 30), shifted(0, 0, 20));
        joint = join("slider", edge(frame, "end", "line-1"), edge(block, "start", "line-1"), limits("travel", 0, highest));
        bring(joint, 10);
        forward = origin(block).x > 0 ? 1 : -1;
        bring(joint, 0);
    }
    /** Something `deep` along x that the block reaches after `distance`; it does not touch the frame. */
    std::string stand(const std::string &name, double distance, double deep, double high = 60) {
        return place(box(name, deep, 60, high), shifted(forward > 0 ? length + distance : -distance - deep, -10, 21));
    }
    void fix(const std::string &instance, const std::string &onto) { join("fastened", whole(onto), whole(instance)); }
    void only_reference(const std::string &instance) { act("set_instance", R"({"instance":)" + in_quotes(instance) + R"(,"mode":"reference"})"); }
    /** From 0 to a value in a time, and so on. */
    std::string moves(const std::string &keys, const std::string &more = {}) {
        return add(*this, R"({"kind":"custom","rows":[{"mate":)" + in_quotes(joint) + R"(,"freedom":"travel","keys":)" + keys + "}]" + more + "}");
    }
};

// R-MOT-009 TC-1: a slider with the envelope of a camera as a reference, 12 mm from the end plate when it is at 500 mm.
TEST(MotionCollisions, TellWhatComesCloseAtTheEndOfATravel) {
    Rail rail(40);
    const auto camera = rail.place(rail.box("Camera", 60, 40, 50), shifted(-10, 0, 50));
    rail.fix(camera, rail.block);
    rail.only_reference(camera);
    rail.fix(rail.stand("Idler end plate", 500 + 10 + 12, 8, 120), rail.frame);
    const auto with = add(rail, R"({"kind":"travel"})"), without = add(rail, R"({"kind":"travel","references":false})");
    const auto found = checked(rail, with);
    EXPECT_EQ(found.verdict, Verdict::clear) << found.headline;
    EXPECT_EQ(found.headline, "No collisions");
    ASSERT_EQ(found.clearances.size(), 1U);
    const auto &close = found.clearances.front();
    EXPECT_NEAR(close.distance, 12, 1e-6);
    EXPECT_TRUE(close.at_end);
    EXPECT_EQ(close.words, "Camera is 12 mm from Idler end plate at 500 mm");
    const auto less = checked(rail, without);
    EXPECT_EQ(less.verdict, Verdict::clear) << less.headline;
    EXPECT_TRUE(less.clearances.empty()) << less.clearances.front().words;
    EXPECT_EQ(less.notes.front(), "1 reference part is not checked.");
}

// R-MOT-009 TC-2: 50 mm/s towards a post that is 123.4 mm away.
TEST(MotionCollisions, EndAtTheFirstContactAndNameBothParts) {
    Rail rail(40);
    rail.fix(rail.stand("Post", 123.4, 10), rail.frame);
    const auto found = checked(rail, rail.moves(R"([{"time":0,"value":0},{"time":6,"value":300}])"));
    ASSERT_EQ(found.contacts.size(), 1U) << found.headline;
    const auto &hit = found.contacts.front();
    EXPECT_EQ(found.verdict, Verdict::collides);
    EXPECT_EQ(hit.shared.first_name, "Block") << "the one that moves is named first";
    EXPECT_EQ(hit.shared.second_name, "Post");
    EXPECT_NEAR(hit.when.time, 2.468, 0.01);
    ASSERT_EQ(hit.when.values.size(), 1U);
    EXPECT_NEAR(hit.when.values.front().value, 123.4, 0.1);
    EXPECT_NE(hit.words.find("Block hits Post at 2.47 s"), std::string::npos) << hit.words;
    EXPECT_NE(hit.words.find("123.4 mm"), std::string::npos) << hit.words;
    ASSERT_EQ(hit.when.stand.size(), 1U);
    EXPECT_EQ(hit.when.stand.front().first, rail.block);
    EXPECT_NEAR(std::abs(hit.when.stand.front().second[9]), 123.4, 0.1);
    EXPECT_NEAR(found.until, hit.when.time, 1e-9) << "what comes after it was not looked at";
    EXPECT_NE(found.notes.back().find("not checked"), std::string::npos);
}

// R-MOT-009 TC-3: from one moment to the next the block is before the sheet and then behind it.
TEST(MotionCollisions, FindAThinPartBetweenTwoMoments) {
    Rail rail(5);
    rail.fix(rail.stand("Sheet", 200.2, 0.5), rail.frame);
    const auto found = checked(rail, rail.moves(R"([{"time":0,"value":0},{"time":1,"value":500}])"));
    ASSERT_EQ(found.contacts.size(), 1U) << found.headline;
    EXPECT_NEAR(found.contacts.front().when.values.front().value, 200.2, 0.1);
    EXPECT_EQ(found.contacts.front().shared.second_name, "Sheet");
}

// C1 holds for the fastest point: the middle of this arm hardly moves while its tip goes 6 mm from moment to moment.
TEST(MotionCollisions, FindAThinPinAtTheFastEndOfAnArm) {
    Machine bench;
    const auto post = bench.place(bench.box("Pillar", 10, 10, 40), shifted(500, 500, 20)), arm = bench.place(bench.box("Arm", 200, 1, 5), shifted(500, 500, 60));
    bench.join("fastened", bench.whole(bench.frame), bench.whole(post));
    const auto joint = bench.join("revolute", bench.edge(post, "line-1", "line-4"), bench.edge(arm, "line-1", "line-4"));
    bench.act("add_drive", R"({"mate":)" + in_quotes(joint) + R"(,"speed":600})");
    const double angle = 33.1 * 3.14159265358979323846 / 180;
    const auto pin = bench.place(bench.box("Pin", 0.4, 0.4, 60), shifted(500 + 199 * std::cos(angle), 500 + 199 * std::sin(angle), 20));
    bench.join("fastened", bench.whole(bench.frame), bench.whole(pin));
    const auto found = checked(bench, add(bench, R"({"kind":"turn"})"));
    ASSERT_EQ(found.contacts.size(), 1U) << found.headline;
    EXPECT_EQ(found.contacts.front().shared.first_name, "Arm");
    EXPECT_EQ(found.contacts.front().shared.second_name, "Pin");
    const double turned = std::abs(found.contacts.front().when.values.front().value);
    EXPECT_TRUE(std::abs(turned - 33) < 1 || std::abs(turned - 327) < 1) << turned;
}

// R-MOT-009 TC-4: three walls on the way; the complete list has them all, and a check that is stopped has no verdict.
TEST(MotionCollisions, ListAllWhenAskedAndSayNothingOfWhatWasStopped) {
    Rail rail(5);
    for (const double at : {100.0, 200.0, 300.0})
        rail.fix(rail.stand("Wall " + std::to_string(static_cast<int>(at)), at, 1), rail.frame);
    const auto study = rail.moves(R"([{"time":0,"value":0},{"time":4,"value":400},{"time":8,"value":0}])");
    EXPECT_EQ(checked(rail, study).contacts.size(), 1U);
    std::size_t asked = 0;
    const auto all = checked(rail, study, true, [&] { return ++asked == 0; });
    ASSERT_EQ(all.contacts.size(), 3U) << all.headline;
    EXPECT_EQ(all.headline, "3 collisions");
    for (std::size_t i = 0; i < 3; ++i) {
        EXPECT_NEAR(all.contacts[i].when.values.front().value, 100.0 * static_cast<double>(i + 1), 0.1);
        ASSERT_EQ(all.contacts[i].again.size(), 1U) << "on its way back it hits it again";
    }
    EXPECT_NEAR(all.contacts[2].again.front(), 8 - 3.06, 0.01) << "301 mm and the 5 mm of the block";
    EXPECT_NEAR(all.until, 8, 1e-9);
    const std::size_t half = asked / 2;
    asked = 0;
    const auto stopped = checked(rail, study, true, [&] { return ++asked > half; });
    EXPECT_EQ(stopped.verdict, Verdict::unchecked);
    EXPECT_EQ(stopped.headline.rfind("Not checked", 0), 0U) << stopped.headline;
}

// C8: a part that cannot be looked at, and one that overlapped before, take away the plain "No collisions".
TEST(MotionCollisions, NeverSayNoneWhenSomethingWasNotChecked) {
    Rail rail(40);
    const auto study = add(rail, R"({"kind":"travel"})");
    EXPECT_EQ(checked(rail, study).verdict, Verdict::clear);
    auto model = rail.model();
    auto ghost = *model.instances.front();
    ghost.id = "inst-99";
    ghost.name = "Gone part";
    ghost.source = "part-99";
    model.instances.push_back(std::make_shared<const assembly::Instance>(ghost));
    const auto found = checked(model, study);
    EXPECT_EQ(found.verdict, Verdict::partly);
    ASSERT_EQ(found.unchecked.size(), 1U);
    EXPECT_EQ(found.unchecked.front().name, "Gone part");
    EXPECT_NE(found.headline.find("Not checked: 1"), std::string::npos) << found.headline;

    rail.stand("Stop", -3, 10); // it is in the block from the start
    const auto before = checked(rail, study);
    EXPECT_EQ(before.verdict, Verdict::partly) << before.headline;
    EXPECT_EQ(before.already.size(), 1U);
    EXPECT_TRUE(before.contacts.empty());
}

// C5 and C6: parts on a joint are made to touch; others that pass at less than 1 mm are told at any time.
TEST(MotionCollisions, TellHowCloseTwoPartsPass) {
    Rail rail(40);
    const auto beside = rail.place(rail.box("Cover", 20, 5, 30), shifted(rail.forward * 240, 40.4, 21));
    rail.fix(beside, rail.frame);
    const auto found = checked(rail, add(rail, R"({"kind":"travel"})"));
    EXPECT_EQ(found.verdict, Verdict::clear) << found.headline;
    ASSERT_EQ(found.clearances.size(), 1U);
    EXPECT_NEAR(found.clearances.front().distance, 0.4, 1e-6);
    EXPECT_FALSE(found.clearances.front().at_end);
    EXPECT_NE(found.clearances.front().words.find("Block is 0.4 mm from Cover at "), std::string::npos) << found.clearances.front().words;
}

} // namespace
