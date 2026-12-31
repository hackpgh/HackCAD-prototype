// What holds the blank of a setup, and whether it holds enough of it (R-CAM-022).
#include "core/cam/cam.h"
#include "core/cam/grip.h"
#include "core/cam/turn.h"
#include "simulated.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace cam_work;
using State = cam::Grip::State;

/** A body as it was cast, which is the blank of a job and stands in a vise. The part that is cut out of it is a small block inside it. */
struct Held : Machined {
    explicit Held(const std::vector<std::string> &steps) : Machined(steps, {.margin = 0}) {
        const auto inside = piece->block.high - core::cutting::Point{3, 3};
        params_fixtures::run(*this, commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":1},"entities":[{"id":"circle-1","kind":"circle","center":)" + drawings::at(inside.x, inside.y) + R"(,"radius":0.5}],"constraints":[]})"));
        params_fixtures::run(*this, commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":["circle-1"],"distance":2,"operation":"new_body"})"));
        work.blank = {.kind = "body", .body = "extrude-1"};
        work.setups[0].holding.kind = "vise";
    }

    /** Puts the upright face at a place into the jaws. */
    void pick(double x, double y) {
        const auto found = faces([&](std::uint32_t face) {
            if (piece->facing(face) != 0)
                return false;
            const auto mesh = *kernel::tessellate(piece->body->shape(), 0.01, 5);
            kernel::Vec3 low{1e9, 1e9, 1e9}, high{-1e9, -1e9, -1e9};
            for (const auto &one : mesh.triangles)
                if (one.face == face)
                    for (const auto point : one.points) {
                        const auto &at = mesh.points[point].position;
                        low = {std::min(low.x, at.x), std::min(low.y, at.y), 0};
                        high = {std::max(high.x, at.x), std::max(high.y, at.y), 0};
                    }
            return low.x - 0.01 < x && x < high.x + 0.01 && low.y - 0.9 < y && y < high.y + 0.9;
        });
        ASSERT_EQ(found.size(), 1U);
        work.setups[0].holding.face = *found.front().member("face");
    }

    cam::Grip grip() const {
        const auto &model = *document().snapshot();
        const auto placed = cam::place(model, "extrude-2", work.blank);
        EXPECT_EQ(placed.problem, "");
        auto job = work;
        job.body = "extrude-2";
        return cam::grip_of(model, job, 0, cam::remaining(model, job, placed.blank.value(), job.setups[0]));
    }
};

/** A body that is as high as given, with this outline. */
std::vector<std::string> standing(const std::string &entities, const std::string &region, double height) {
    return {commands::part("Part"), commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top"},"entities":[)" + entities + R"(],"constraints":[]})"),
            commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":[")" + region + R"("],"distance":)" + std::to_string(height) + R"(,"operation":"new_body"})")};
}
std::vector<std::string> standing(const std::vector<core::cutting::Point> &corners, double height) {
    std::string lines, region;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto id = "line-" + std::to_string(i + 1);
        const auto next = corners[(i + 1) % corners.size()];
        lines += (i ? "," : "") + std::string(R"({"id":")") + id + R"(","kind":"line","start":)" + drawings::at(corners[i].x, corners[i].y) + R"(,"end":)" + drawings::at(next.x, next.y) + "}";
        region += (i ? "+" : "") + id;
    }
    return standing(lines, region, height);
}

/** The side plate as it was cast: 120 mm long, a wall of 8 mm and four ribs of 18 mm, 10 mm deep. */
std::vector<core::cutting::Point> side_plate() {
    std::vector<core::cutting::Point> outline{{120, 10}, {120, 18}, {0, 18}, {0, 10}};
    for (const double x : {6, 31, 56, 81})
        outline.insert(outline.end(), {{x, 10}, {x, 0}, {x + 18, 0}, {x + 18, 10}});
    return outline;
}

} // namespace

// trace: R-CAM-022/TC-1, F-CAM-4/AC4
TEST(grip, the_rib_side_of_a_cast_side_plate_has_enough_contact) {
    Held plate(standing(side_plate(), 40));
    plate.pick(40, 0);
    const auto grip = plate.grip();
    EXPECT_EQ(grip.state, State::enough) << grip.text;
    // By hand: the jaw goes from -10 to 90 around the picked rib, is kept on the plate, and touches four ribs of 18 mm in its 100 mm.
    EXPECT_NEAR(grip.contact.value(), 0.72, 0.011);
    EXPECT_NEAR(grip.wall.value(), 8, 0.01) << "behind the other jaw, between the ribs";
    EXPECT_NE(grip.text.find("enough contact"), std::string::npos) << grip.text;
    // The box around the body would be touched all over.
    EXPECT_LT(grip.contact.value(), 0.8);
    ASSERT_EQ(grip.obstacles.size(), 2U);
}

// trace: R-CAM-022/TC-2, R-CAM-022.C3
TEST(grip, each_bad_grip_is_warned_with_its_own_cause) {
    Held boss(standing({{0, 10}, {35, 10}, {35, 0}, {65, 0}, {65, 10}, {100, 10}, {100, 30}, {0, 30}}, 40));
    boss.pick(50, 0);
    auto grip = boss.grip();
    EXPECT_EQ(grip.state, State::warned);
    ASSERT_EQ(grip.reasons.size(), 1U) << grip.reasons.back();
    EXPECT_NE(grip.reasons[0].find("30 %"), std::string::npos) << grip.reasons[0];

    Held flange(standing({{0, 0}, {120, 0}, {120, 4}, {0, 4}}, 40));
    flange.pick(60, 0);
    grip = flange.grip();
    EXPECT_EQ(grip.state, State::warned);
    ASSERT_EQ(grip.reasons.size(), 1U) << grip.reasons.back();
    EXPECT_NE(grip.reasons[0].find("4 mm"), std::string::npos) << grip.reasons[0];
    EXPECT_NE(grip.reasons[0].find("wall"), std::string::npos) << grip.reasons[0];

    // An arc that rises 0.8 mm over the 100 mm.
    Held bent(standing(R"({"id":"line-1","kind":"line","start":)" + drawings::at(100, 0) + R"(,"end":)" + drawings::at(100, 30) + R"(},{"id":"line-2","kind":"line","start":)" + drawings::at(100, 30) + R"(,"end":)" + drawings::at(0, 30) +
                           R"(},{"id":"line-3","kind":"line","start":)" + drawings::at(0, 30) + R"(,"end":)" + drawings::at(0, 0) + R"(},{"id":"arc-1","kind":"arc","center":)" + drawings::at(50, 1562.1) +
                           R"(,"radius":1562.9,"startAngle":268.1666914872294,"endAngle":271.8333085127706})",
                       "arc-1+line-1+line-2+line-3", 40));
    bent.pick(50, -0.4);
    grip = bent.grip();
    EXPECT_EQ(grip.state, State::warned);
    ASSERT_EQ(grip.reasons.size(), 1U) << grip.reasons.back();
    EXPECT_NE(grip.reasons[0].find("0.8 mm out of flat"), std::string::npos) << grip.reasons[0];
}

// trace: R-CAM-022.C6, R-CAM-022.C7
TEST(grip, what_nobody_checked_is_never_a_passed_check) {
    Held plate(standing({{0, 0}, {120, 0}, {120, 20}, {0, 20}}, 40));
    for (const auto *kind : {"none", "tape", "clamps", "vise"}) {
        plate.work.setups[0].holding.kind = kind;
        const auto grip = plate.grip();
        EXPECT_EQ(grip.state, State::open) << kind;
        EXPECT_FALSE(grip.may_post()) << kind;
        EXPECT_FALSE(grip.text.empty()) << kind;
        EXPECT_EQ(grip.unheld.empty(), std::string(kind) == "tape") << kind; // tape is flat: there is nothing to hit
    }
    // A face that looks up cannot be held.
    const auto top = plate.faces([&](std::uint32_t face) { return plate.piece->facing(face) == 1; });
    plate.work.setups[0].holding.face = *top.front().member("face");
    EXPECT_EQ(plate.grip().state, State::open);
    EXPECT_NE(plate.grip().text.find("upright"), std::string::npos);
}

namespace {

/** The first job as the panel shows it. */
json::Value job_in(Held &held) { return list(held.read("jobs", {json::Object{{"machines", {json::Array{cam::to_json(known_machine())}}}}}), "jobs").at(0); }
std::string refusal(Held &held) { return *job_in(held).member("refusals")->member("post")->as<std::string>(); }
json::Value grip_in(Held &held) { return *job_in(held).member("setups")->as<json::Array>()->front().member("grip"); }

} // namespace

// trace: R-CAM-022/TC-3
TEST(grip, a_warning_is_confirmed_once_and_asked_again_after_a_change) {
    Held flange(standing({{0, 0}, {120, 0}, {120, 4}, {0, 4}}, 40));
    params_fixtures::run(flange, commands::make("add_job", R"({"machine":{"id":")" + known_machine().id + R"(","name":"Machine"},"body":"extrude-2"})"));
    // Without workholding.
    EXPECT_NE(refusal(flange).find("what holds the blank"), std::string::npos) << refusal(flange);
    params_fixtures::run(flange, commands::make("change_setup", R"({"setup":"setup-1","confirmGrip":true})"));
    EXPECT_EQ(refusal(flange), "");
    EXPECT_EQ(*grip_in(flange).member("state")->as<std::string>(), "open");

    // The flange in a vise, on the body itself.
    const auto hold = [&](double x, double y) {
        flange.pick(x, y);
        params_fixtures::run(flange, commands::make("change_setup", R"({"setup":"setup-1","workholding":{"kind":"vise","jaw":{"width":100,"height":25},"face":)" + json::write(*flange.work.setups[0].holding.face) + "}}"));
    };
    params_fixtures::run(flange, commands::make("change_job", R"({"job":"job-1","blank":{"kind":"body","body":"extrude-1"}})"));
    EXPECT_NE(refusal(flange), "") << "another blank";
    hold(60, 0);
    EXPECT_NE(refusal(flange).find("4 mm"), std::string::npos) << refusal(flange);
    params_fixtures::run(flange, commands::make("change_setup", R"({"setup":"setup-1","confirmGrip":true})"));
    EXPECT_EQ(refusal(flange), "");
    EXPECT_EQ(*grip_in(flange).member("state")->as<std::string>(), "warned") << "a warning stays one";

    // The other side of the flange, and the first again: what was confirmed went with the change.
    hold(60, 4);
    EXPECT_NE(refusal(flange), "");
    hold(60, 0);
    EXPECT_NE(refusal(flange), "");
}

// trace: R-CAM-022.C1, R-CAM-022.C3, R-CAM-022.C5, DLG-CAM-01.E7
TEST(grip, the_plan_says_it_before_the_job_is_made) {
    Held flange(standing({{0, 0}, {120, 0}, {120, 4}, {0, 4}}, 40));
    flange.pick(60, 0);
    const json::Value blank{json::Object{{"kind", text("body")}, {"body", text("extrude-1")}}}, vise{json::Object{{"kind", text("vise")}, {"face", *flange.work.setups[0].holding.face}}};
    const auto ask = [&](json::Object more) {
        more.insert_or_assign("machine", cam::to_json(known_machine()));
        more.insert_or_assign("body", text("extrude-2"));
        more.insert_or_assign("blank", blank);
        return *flange.read("job_plan", {std::move(more)}).member("grip");
    };
    EXPECT_EQ(word(ask({}), "state"), "open");
    const auto grip = ask({{"workholding", vise}});
    EXPECT_EQ(word(grip, "state"), "warned");
    EXPECT_NE(list(grip, "reasons").at(0).as<std::string>()->find("4 mm"), std::string::npos);
    EXPECT_FALSE(*grip.member("confirmed")->as<bool>());
    EXPECT_EQ(list(grip, "holds").size(), 2U);

    // Confirmed in the panel, the job starts with it.
    auto checked = *vise.as<json::Object>();
    checked.insert_or_assign("confirmed", *grip.member("key"));
    EXPECT_TRUE(*ask({{"workholding", {checked}}}).member("confirmed")->as<bool>());
    params_fixtures::run(flange, command("add_job", {{"machine", ref(known_machine().id, "Machine")}, {"body", text("extrude-2")}, {"blank", blank}, {"workholding", {checked}}}));
    EXPECT_EQ(refusal(flange), "");
    EXPECT_EQ(json::write(*grip_in(flange).member("key")), json::write(*grip.member("key")));
    // A step changes the blank and what holds it at once.
    params_fixtures::run(flange, command("change_job", {{"job", text("job-1")}, {"setup", text("setup-1")}, {"workholding", {json::Object{{"kind", text("tape")}}}}}));
    EXPECT_EQ(word(grip_in(flange), "state"), "open");
    EXPECT_NE(params_fixtures::refusal(flange, command("change_job", {{"job", text("job-1")}, {"setup", text("setup-9")}, {"workholding", vise}})), "");
}

namespace {

/** A plate that is turned over on two pins, with something that holds it in one of the setups. */
struct TurnedPlate : Several {
    TurnedPlate() : Several(shaped(60, 40, 12, {}), {.margin = 15}) {
        turn("x");
        work.setups[1].pins = cam::new_pins(*document().snapshot(), work, 1, 6).pins;
    }
    cam::Grip grip(std::size_t setup) const {
        const auto &model = *document().snapshot();
        return cam::grip_of(model, work, setup, cam::remaining(model, work, whole(), work.setups[setup]));
    }
    /** A clamp of 20 by 20 mm with its middle beside pin 1, from the corner of the blank. */
    void clamp(std::size_t setup, double beside) {
        const auto corner = cam::footprint_of(whole(), work.zero, work.setups[1].flip).low;
        const auto &pin = work.setups[1].pins[0];
        work.setups[setup].holding = {.kind = "clamps", .clamps = {{.x = pin.x - corner.x - 10 + beside, .y = pin.y - corner.y - 10, .width = 20, .depth = 20, .height = 25}}};
    }
};

} // namespace

// trace: R-CAM-022.C5, R-CAM-022.C8, R-CAM-022/TC-4
TEST(grip, a_clamp_on_a_pin_is_named) {
    TurnedPlate plate;
    plate.clamp(0, 0);
    EXPECT_EQ(plate.grip(0).state, State::warned);
    EXPECT_EQ(plate.grip(0).text, "Clamp 1 is where the hole of pin 1 is drilled. Move one of them.");
    plate.clamp(1, 0);
    EXPECT_EQ(plate.grip(1).text, "Clamp 1 stands on pin 1. Move one of them.");
    // By hand: half the clamp and the radius of the pin are 13 mm.
    plate.clamp(1, 12.9);
    EXPECT_EQ(plate.grip(1).state, State::warned);
    plate.clamp(1, 13.1);
    EXPECT_EQ(plate.grip(1).state, State::enough);
    plate.clamp(1, -13.1);
    const auto was = plate.grip(1).key;
    EXPECT_EQ(plate.grip(1).state, State::enough);
    // Whoever confirmed it looked at the pins where they were.
    plate.work.setups[1].pins[0].x -= 1;
    EXPECT_NE(plate.grip(1).key, was);
    EXPECT_EQ(plate.grip(1).state, State::warned);
}

// trace: R-CAM-022.C8
TEST(grip, a_vise_needs_a_board_for_the_pins) {
    TurnedPlate plate;
    plate.work.blank = {.kind = "margin", .margin = 15};
    plate.go(1);
    plate.work.setups[1].holding = {.kind = "vise"};
    plate.work.setups[1].holding.face = *plate.walls().front().member("face");
    const auto grip = plate.grip(1);
    ASSERT_EQ(grip.state, State::warned);
    EXPECT_TRUE(std::ranges::any_of(grip.reasons, [](const std::string &one) { return one.starts_with("Registration pins stand in a board under the blank."); })) << grip.text;
}

// trace: R-CAM-022.C1
TEST(grip, clamps_stand_where_they_were_placed) {
    Held plate(standing({{0, 0}, {120, 0}, {120, 80}, {0, 80}}, 12));
    auto &holding = plate.work.setups[0].holding;
    holding = {.kind = "clamps", .clamps = {{.x = -20, .y = 30, .width = 40, .depth = 20, .height = 25}}};
    const auto grip = plate.grip();
    EXPECT_EQ(grip.state, State::enough);
    ASSERT_EQ(grip.obstacles.size(), 1U);
    const auto &box = grip.obstacles[0].box;
    // The zero is on the left front corner of the top.
    EXPECT_NEAR(box.low.x, -20, 1e-9);
    EXPECT_NEAR(box.high.x, 20, 1e-9);
    EXPECT_NEAR(box.low.y, 30, 1e-9);
    EXPECT_NEAR(box.low.z, -12, 1e-9);
    EXPECT_NEAR(box.high.z, 13, 1e-9);
    // What is kept is read as it was.
    const auto kept = cam::to_json(holding);
    EXPECT_EQ(json::write(cam::to_json(cam::workholding_of(kept))), json::write(kept));
}
