// Caps over the buttons of switches: which reach, which are too short and which bind (R-MOT-010 C6).
#include "core/assembly/button_press.h"

#include "../lift/lift_work.h"

#include <string>
#include <vector>

namespace {

using assembly::PressEnd;
using mate_work::in_quotes;
using mate_work::shifted;

/** The push button of the library whose button goes another way down; nothing for one of which nobody knows it. */
std::string switch_file(std::optional<double> travel) {
    return library_work::changed(library_work::builtin("tactile-button"), [&](json::Value &file) {
        auto &electronic = library_work::at(file, "electronic");
        if (travel)
            library_work::at(electronic, "travel") = json::Value{*travel};
        else
            std::get<json::Object>(electronic.content).erase("travel");
    });
}

struct Pad : lift_work::Bench {
    /** A switch whose button ends 5.75 mm over this place. */
    std::string button(double x, std::optional<double> travel = 0.25) { return from_shelf(switch_file(travel), shifted(x, 0, 0)); }
    /** A cap of 8 x 8 x 3 mm whose lower face is so far over the button. */
    std::string cap(const std::string &name, double x, double over) { return place(box(name, 8, 8, 3), shifted(x - 4, -4, 5.75 + over)); }
    assembly::Presses pressed(bool references = true) const { return *assembly::press_buttons(model(), references, [] { return false; }); }
};

// R-MOT-010 TC-3
TEST(PressButtons, TellWhichCapsReachFallShortAndBind) {
    Pad pad;
    pad.button(0);
    pad.button(30);
    pad.button(60);
    pad.cap("Cap A", 0, 0);
    pad.cap("Cap B", 30, 0.4);
    pad.cap("Cap C", 60, 0);
    pad.place(pad.box("Front shell", 10, 8, 2), shifted(63, -4, 5.75 - 2 - 0.1)); // 1 mm under the edge of the third cap
    const auto before = pad.model();
    const auto found = pad.pressed();
    ASSERT_EQ(found.switches.size(), 3U);
    EXPECT_EQ(found.headline, "1 of 3 switches reached");
    EXPECT_FALSE(found.good);
    const auto &a = found.switches[0], &b = found.switches[1], &c = found.switches[2];
    EXPECT_EQ(a.end, PressEnd::reaches) << a.words;
    EXPECT_EQ(a.outcome, "reaches the switch");
    EXPECT_EQ(a.cap_name, "Cap A");
    EXPECT_EQ(b.end, PressEnd::falls_short) << b.words;
    EXPECT_EQ(b.outcome, "does not reach, 0.15 mm short");
    EXPECT_NEAR(b.missing, 0.15, 0.002);
    EXPECT_EQ(c.end, PressEnd::binds) << c.words;
    EXPECT_EQ(c.outcome, "binds on Front shell");
    EXPECT_NEAR(c.way, 0.1, 0.005);
    EXPECT_EQ(assembly::find(pad.model(), before.instances[3]->id)->at, before.instances[3]->at) << "nothing in the project moved";
}

TEST(PressButtons, FollowTheAxisOfATurnedSwitch) {
    Pad pad;
    pad.from_shelf(switch_file(0.25), mate_work::turned(90, 0, 0, 50)); // about z
    const auto tilted = std::string("[1,0,0,0,0,-1,0,1,0,0,0,0]");      // its z looks along -y
    pad.from_shelf(switch_file(0.25), tilted);
    pad.place(pad.box("Key", 8, 3, 8), shifted(-4, -5.75 - 0.2 - 3, -4));
    const auto found = pad.pressed();
    ASSERT_EQ(found.switches.size(), 2U);
    EXPECT_EQ(found.switches[0].end, PressEnd::unchecked) << "nothing is over it";
    EXPECT_EQ(found.switches[1].end, PressEnd::reaches) << found.switches[1].words;
    EXPECT_NEAR(found.switches[1].way, 0.2, 0.002);
}

TEST(PressButtons, SayWhatWasNotChecked) {
    Pad pad;
    EXPECT_EQ(pad.pressed().headline, "Not checked: no switch with a button is in this project.");
    {
        Pad old; // from a library that did not say it
        old.button(0, {});
        old.cap("Cap A", 0, 0);
        const auto found = old.pressed();
        ASSERT_EQ(found.switches.size(), 1U);
        EXPECT_EQ(found.switches[0].end, PressEnd::unchecked);
        EXPECT_NE(found.switches[0].outcome.find("does not say how far"), std::string::npos) << found.switches[0].outcome;
    }
    pad.button(30);
    pad.cap("Cap B", 30, -0.3);
    pad.button(60);
    pad.cap("Cap C", 60, 0);
    pad.place(pad.box("Wall", 2, 8, 20), shifted(63, -4, 0)); // it is in the cap before that moves
    const auto found = pad.pressed();
    ASSERT_EQ(found.switches.size(), 2U);
    EXPECT_FALSE(found.good);
    EXPECT_EQ(found.headline, "0 of 2 switches reached");
    EXPECT_EQ(found.switches[0].end, PressEnd::held_down) << found.switches[0].words;
    EXPECT_EQ(found.switches[1].end, PressEnd::unchecked);
    EXPECT_NE(found.switches[1].outcome.find("overlap before"), std::string::npos) << found.switches[1].outcome;
    EXPECT_FALSE(assembly::press_buttons(pad.model(), true, [] { return true; }).has_value());
}

} // namespace
