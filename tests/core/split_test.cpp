// Splits with pins, dovetails and bosses, and two-part enclosures (R-FEAT-021, R-FEAT-022), through the commands that a
// member's clicks become.
#include "core/eval/evaluator.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"

namespace {

using pattern_work::number;
using pattern_work::Work;

// A printer with a slip fit of 0.2 mm and a nozzle of 0.4 mm.
void printer(Work &work) {
    ASSERT_EQ(work.command("set_printer", R"({"printer":{"id":"P1","name":"P1","values":{"slip":0.2,"nozzle":0.4}}})"), "ok");
}

// Splits the first block on the right plane at x.
std::string split(Work &work, double x, const std::string &more = "") {
    return work.command("add_split", R"({"part":"part-1","body":"extrude-1","plane":"right","offset":)" + number(x) +
                                         (more.empty() ? "" : "," + more) + "}");
}

// The number, from 1, of the face of a body that has this name; 0 when none has.
std::uint32_t face_named(const eval::BodyReport &body, const std::string &name) {
    if (!body.solid)
        return 0;
    for (std::size_t i = 0; i < body.solid->faces.size(); ++i)
        if (std::find(body.solid->faces[i].begin(), body.solid->faces[i].end(), name) != body.solid->faces[i].end())
            return static_cast<std::uint32_t>(i + 1);
    return 0;
}

// The size of a named face of a body.
std::optional<kernel::Size> size_of(const eval::BodyReport &body, const std::string &name) {
    const auto face = face_named(body, name);
    if (face == 0)
        return std::nullopt;
    const auto size = kernel::size_of(body.solid->shape, kernel::Part::face, face);
    return size ? std::optional<kernel::Size>(*size) : std::nullopt;
}

// The lengths between neighbouring crossings of a line with a body.
std::vector<double> lengths(const std::vector<double> &crossings) {
    std::vector<double> between;
    for (std::size_t i = 1; i < crossings.size(); ++i)
        between.push_back(crossings[i] - crossings[i - 1]);
    return between;
}

// R-FEAT-021 TC-1: the two-layer toaster split in the middle, with pins and screw bosses.
TEST(split, toaster_halves_keep_skin_and_liner_with_pins_and_bosses) {
    Work work;
    work.block(0, 0, 90, 60, "70");
    ASSERT_EQ(work.command("add_shell", R"({"part":"part-1","body":"extrude-1","faces":[)" + Work::face("extrude-1", "start") +
                                            R"(],"wall":2,"layers":2,"gap":1.5,"liner":1.2,"ribs":4})"),
              "ok");
    ASSERT_EQ(split(work, 45, R"("pins":3,"bosses":2,"screw":"M2")"), "ok");
    const auto back = work.body("extrude-1"), front = work.body("split-1");
    for (const auto *body : {&back, &front})
        for (const auto &step : body->steps)
            ASSERT_FALSE(step.failure) << body->id << " " << step.id << " " << step.failure->reason;
    // Each half has skin, gap and liner across it.
    for (const double x : {20.0, 70.0}) {
        const auto *half = x < 45 ? &back : &front;
        const auto line = lengths(work.along(half->id, {x, -10, 35}, {0, 1, 0}));
        ASSERT_GE(line.size(), 5u) << x;
        EXPECT_NEAR(line[0], 2, 0.001) << x;
        EXPECT_NEAR(line[1], 1.5, 0.001) << x;
        EXPECT_NEAR(line[2], 1.2, 0.001) << x;
    }
    for (int pin = 1; pin <= 3; ++pin) {
        const auto parts = "split-1/(pin" + std::to_string(pin) + ")/";
        EXPECT_NE(face_named(back, parts + "side"), 0u) << pin;
        EXPECT_EQ(face_named(front, parts + "side"), 0u) << pin;
        EXPECT_NE(face_named(front, parts + "hole"), 0u) << pin;
    }
    for (int boss = 1; boss <= 2; ++boss) {
        const auto parts = "split-1/(boss" + std::to_string(boss) + ")/";
        const auto tap = size_of(back, parts + "tap"), clearance = size_of(front, parts + "clearance");
        ASSERT_TRUE(tap && clearance) << boss;
        EXPECT_NEAR(*tap->radius, 0.8, 0.001);       // M2 tap drill 1.6
        EXPECT_NEAR(*clearance->radius, 1.2, 0.001); // M2 clearance 2.4
        EXPECT_NE(face_named(front, parts + "seat"), 0u) << boss;
    }
    EXPECT_EQ(back.name, "");
}

// R-FEAT-021 TC-2: the volumes of the halves add up; pins and holes fit with the printer's slip.
TEST(split, halves_add_up_and_pins_fit_with_slip) {
    Work work;
    printer(work);
    work.block(0, 0, 90, 60, "40");
    ASSERT_EQ(split(work, 45), "ok");
    EXPECT_NEAR(work.measures("extrude-1").volume + work.measures("split-1").volume, 216000, 0.01);
    EXPECT_NEAR(work.measures("extrude-1").volume, 108000, 0.01);
    ASSERT_EQ(work.command("edit_split", R"({"feature":"split-1","pins":2})"), "ok");
    const auto back = work.body("extrude-1"), front = work.body("split-1");
    ASSERT_EQ(work.error("extrude-1", "split-1"), "");
    for (int pin = 1; pin <= 2; ++pin) {
        const auto parts = "split-1/(pin" + std::to_string(pin) + ")/";
        const auto hole = size_of(front, parts + "hole"), end = size_of(front, parts + "hole-end"), side = size_of(back, parts + "side");
        ASSERT_TRUE(hole && end && side) << pin;
        EXPECT_NEAR(2 * *hole->radius, 4.4, 0.001);
        EXPECT_NEAR(end->at.x - 45, 5.2, 0.001);
        EXPECT_NEAR(2 * *side->radius, 4, 0.001);
        const auto &at = *hole->centre;
        const double edge = std::min({at.y, 60 - at.y, at.z, 40 - at.z});
        EXPECT_GE(edge - 2.2, 1.2 - 1e-6) << pin;
    }
}

// R-FEAT-021 TC-3: dovetails hold the halves together with the clearance on their sloped sides.
TEST(split, dovetails_hold_with_clearance) {
    Work work;
    work.block(0, 0, 90, 60, "40");
    ASSERT_EQ(split(work, 45, R"("dovetails":2,"clearance":0.2)"), "ok");
    const auto back = work.body("extrude-1"), front = work.body("split-1");
    ASSERT_EQ(work.error("extrude-1", "split-1"), "");
    ASSERT_EQ(work.error("split-1", "split-1"), "");
    for (const char *side : {"1", "3"}) {
        const auto groove = face_named(front, std::string("split-1/(dovetail1)/groove") + side);
        const auto tongue = face_named(back, std::string("split-1/(dovetail1)/tongue") + side);
        ASSERT_NE(groove, 0u);
        ASSERT_NE(tongue, 0u);
        const auto between = kernel::between({back.solid->shape, kernel::Part::face, tongue}, {front.solid->shape, kernel::Part::face, groove});
        ASSERT_TRUE(between);
        EXPECT_NEAR(between->distance, 0.2, 0.005) << side;
        EXPECT_NE(between->contact, kernel::Contact::overlapping);
    }
    // Along the normal of the cut, beside the neck of the tongue: front material lies between the plane and the tongue.
    const auto behind = work.along("extrude-1", {40, 30, 12.6}, {1, 0, 0});
    const auto ahead = work.along("split-1", {40, 30, 12.6}, {1, 0, 0});
    ASSERT_EQ(behind.size(), 4u);
    ASSERT_GE(ahead.size(), 2u);
    EXPECT_NEAR(ahead[0], 5, 1e-6);
    EXPECT_LT(ahead[1], behind[2]);
    EXPECT_GT(behind[2], 5);
}

// R-FEAT-021 TC-4: a dragged pin keeps its place; the plane moves; a plane that misses; pins without room.
TEST(split, dragged_pin_keeps_its_place_and_errors_name_the_cause) {
    Work work;
    printer(work);
    work.block(0, 0, 90, 60, "40");
    ASSERT_EQ(split(work, 45, R"("pins":2)"), "ok");
    const auto first = size_of(work.body("split-1"), "split-1/(pin1)/hole");
    ASSERT_TRUE(first);
    const auto moved = kernel::Vec3{first->centre->x, first->centre->y + 5, first->centre->z};
    const std::string place = "[" + number(moved.y / 60) + "," + number(moved.z / 40) + "]";
    ASSERT_EQ(work.command("edit_split", R"({"feature":"split-1","places":[)" + place + ",null]}"), "ok");
    const auto dragged = size_of(work.body("split-1"), "split-1/(pin1)/hole");
    ASSERT_TRUE(dragged);
    EXPECT_NEAR(dragged->centre->y, moved.y, 0.001);
    EXPECT_NEAR(dragged->centre->z, moved.z, 0.001);
    ASSERT_EQ(work.command("edit_split", R"({"feature":"split-1","offset":30})"), "ok");
    EXPECT_EQ(work.along("extrude-1", {-10, 0.5, 0.5}, {1, 0, 0}), (std::vector<double>{10, 40}));
    EXPECT_EQ(work.along("split-1", {-10, 0.5, 0.5}, {1, 0, 0}), (std::vector<double>{40, 100}));
    const auto after = size_of(work.body("split-1"), "split-1/(pin1)/hole");
    ASSERT_TRUE(after);
    EXPECT_NEAR(after->centre->y, moved.y, 0.001);
    EXPECT_NEAR(after->centre->z, moved.z, 0.001);
    EXPECT_NEAR(size_of(work.body("split-1"), "split-1/(pin1)/hole-end")->at.x, 35.2, 0.001);
    ASSERT_EQ(work.command("edit_split", R"({"feature":"split-1","pins":3})"), "ok");
    for (int pin = 1; pin <= 3; ++pin)
        EXPECT_NE(face_named(work.body("extrude-1"), "split-1/(pin" + std::to_string(pin) + ")/side"), 0u) << pin;
    ASSERT_EQ(work.command("edit_split", R"({"feature":"split-1","offset":95})"), "ok");
    const auto missed = work.step("extrude-1", "split-1");
    ASSERT_TRUE(missed.failure);
    EXPECT_EQ(missed.failure->reason, "The plane does not cross this body.");

    Work plate;
    plate.block(0, 0, 90, 60, "6");
    ASSERT_EQ(split(plate, 45, R"("pins":2,"pinDiameter":4)"), "ok");
    const auto thin = plate.step("extrude-1", "split-1");
    ASSERT_TRUE(thin.failure);
    EXPECT_EQ(thin.failure->reason, "Not enough material for pin 1 and pin 2. Move them, use smaller pins or screws, or fewer.");
}

// R-FEAT-022 TC-1: a two-part enclosure: Front shell and Back shell, a lip and its groove, one group, one undo.
TEST(enclosure, halves_lip_and_groove_in_one_group) {
    Work work;
    printer(work);
    work.block(0, 0, 100, 60, "26");
    ASSERT_EQ(work.command("add_enclosure", R"({"part":"part-1","body":"extrude-1","wall":2,"at":11})"), "ok");
    const auto back = work.body("extrude-1"), front = work.body("split-1");
    EXPECT_EQ(back.name, "Back shell");
    EXPECT_EQ(front.name, "Front shell");
    for (const auto *body : {&back, &front})
        for (const auto &step : body->steps)
            EXPECT_FALSE(step.failure) << body->id << " " << step.id << " " << step.failure->reason;
    // Across the wall 1 mm above the split: the lip of the back shell, the wall of the front shell beside it.
    const auto lip = work.along("extrude-1", {-10, 30, 12}, {1, 0, 0});
    const auto wall = work.along("split-1", {-10, 30, 12}, {1, 0, 0});
    ASSERT_GE(lip.size(), 2u);
    ASSERT_GE(wall.size(), 2u);
    EXPECT_NEAR(lip[1] - lip[0], 0.9, 0.001);
    EXPECT_NEAR(lip[0] - wall[1], 0.2, 0.001);
    // Down through the lip: its top 2 mm above the split, the floor of the groove 0.2 mm above it.
    const auto lip_top = work.along("extrude-1", {1.5, 30, 100}, {0, 0, -1});
    const auto groove = work.along("split-1", {1.5, 30, 100}, {0, 0, -1});
    ASSERT_FALSE(lip_top.empty());
    ASSERT_EQ(groove.size(), 2u);
    EXPECT_NEAR(100 - lip_top[0], 13, 0.001);
    EXPECT_NEAR(lip_top[0] - groove[1], 0.2, 0.001);
    int grouped = 0;
    for (const auto &feature : work.model().parts.front()->features)
        if (const auto group = feature->params.find("group");
            group != feature->params.end() && group->second.as<std::string>() && *group->second.as<std::string>() == "Two-part enclosure")
            ++grouped;
    EXPECT_EQ(grouped, 3);
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(work.model().parts.front()->features.size(), 2u); // the sketch and the extrude
    EXPECT_NEAR(work.measures("extrude-1").volume, 156000, 0.01);
}

// R-FEAT-022 TC-3, the edit (the lifted preview is not built): the split of the group set to Z 13 moves both halves and the lip.
TEST(enclosure, editing_the_split_moves_halves_and_lip) {
    Work work;
    printer(work);
    work.block(0, 0, 100, 60, "26");
    ASSERT_EQ(work.command("add_enclosure", R"({"part":"part-1","body":"extrude-1","wall":2,"at":11})"), "ok");
    ASSERT_EQ(work.command("edit_split", R"({"feature":"split-1","offset":13})"), "ok");
    for (const auto *id : {"extrude-1", "split-1"})
        for (const auto &step : work.body(id).steps)
            EXPECT_FALSE(step.failure) << id << " " << step.id << " " << step.failure->reason;
    const auto lip_top = work.along("extrude-1", {1.5, 30, 100}, {0, 0, -1});
    const auto groove = work.along("split-1", {1.5, 30, 100}, {0, 0, -1});
    ASSERT_FALSE(lip_top.empty());
    ASSERT_EQ(groove.size(), 2u);
    EXPECT_NEAR(100 - lip_top[0], 15, 0.001); // 2 mm above the split at 13
    EXPECT_NEAR(lip_top[0] - groove[1], 0.2, 0.001);
}

// R-FEAT-022 TC-2: a wall too thin for a lip that the nozzle can print.
TEST(enclosure, thin_wall_is_refused_with_the_smallest_wall) {
    Work work;
    printer(work);
    work.block(0, 0, 100, 60, "26");
    EXPECT_EQ(work.command("add_enclosure", R"({"part":"part-1","body":"extrude-1","wall":0.8,"at":11})"),
              "The lip would be 0.3 mm thick, thinner than the nozzle (0.4 mm): the smallest wall for a lip is 1.0 mm.");
    EXPECT_EQ(work.model().parts.front()->features.size(), 2u);
}

} // namespace
