// The rule for emergency stops: what breaks the power of a motor and what only tells the controller (R-ELEC-035, TC-1 and TC-2).
#include "circuit_work.h"

#include "core/electronics/design_check.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/stop_rule.h"

namespace {

using core::electronics::StopFinding;
using Kind = StopFinding::Kind;

struct StopWork : circuit_work::Circuit {
    std::vector<StopFinding> look() const {
        auto model = this->model();
        core::electronics::adopt_parts(model);
        return core::electronics::check_stops(model);
    }
    /** The kinds, with the motors and the relay of each: `breaks M1 by K1`. */
    std::vector<std::string> said() const {
        constexpr std::array KINDS{"breaks", "only_tells", "bypassed", "loose", "nothing", "missing", "unsupplied"};
        std::vector<std::string> all;
        for (const auto &one : look()) {
            std::string text = KINDS.at(static_cast<std::size_t>(one.kind));
            for (const auto &motor : one.motors)
                text += " " + motor;
            if (!one.relay.empty())
                text += " by " + one.relay;
            if (!one.controller.empty())
                text += " to " + one.controller;
            all.push_back(text);
        }
        return all;
    }
    /** A motor supply, an emergency stop and a mill, whose second wire goes back. */
    void mill() {
        insert("motor-supply-dc");
        insert("estop-button", 200);
        insert("mill-motor", 400);
        wire("M1.2", "PS1.-");
    }
    /** They with a controller and a relay whose contact is in the supply of the mill. */
    void with_relay() {
        mill();
        insert("esp32-devkitc-v4", 600);
        insert("relay-module", 800);
        wire("PS1.+", "K1.COM");
        wire("K1.NO", "M1.1");
        wire("PS1.-", "U1.GND1");
    }
};
using Said = std::vector<std::string>;

} // namespace

TEST(StopRule, TC1_a_contact_in_the_supply_of_the_mill_breaks_its_power) {
    StopWork work;
    work.mill();
    work.wire("PS1.+", "S1.1");
    work.wire("S1.2", "M1.1");
    EXPECT_EQ(work.said(), Said{"breaks M1"});
}

TEST(StopRule, TC1_a_relay_whose_coil_gets_its_current_through_the_stop_breaks_it) {
    StopWork work;
    work.with_relay();
    work.wire("U1.5V", "S1.1");
    work.wire("S1.2", "K1.VDD");
    work.wire("K1.GND", "U1.GND2");
    EXPECT_EQ(work.said(), Said{"breaks M1 by K1"});
    work.wire("K1.IN", "U1.GPIO5"); // the program may switch it too
    EXPECT_EQ(work.said(), Said{"breaks M1 by K1"});
}

TEST(StopRule, TC1_a_pin_of_the_controller_in_series_with_the_coil_changes_nothing) {
    StopWork work;
    work.with_relay();
    work.wire("U1.5V", "S1.1");
    work.wire("S1.2", "K1.VDD");
    work.wire("K1.GND", "U1.GPIO5");
    EXPECT_EQ(work.said(), Said{"breaks M1 by K1"});
}

TEST(StopRule, TC1_the_stop_may_be_on_the_way_back_of_the_coil) {
    StopWork work;
    work.with_relay();
    work.wire("U1.5V", "K1.VDD");
    work.wire("K1.GND", "S1.1");
    work.wire("S1.2", "U1.GND2");
    EXPECT_EQ(work.said(), Said{"breaks M1 by K1"});
}

TEST(StopRule, TC2_a_stop_between_a_pin_and_the_ground_only_tells_the_controller) {
    StopWork work;
    work.with_relay();
    work.wire("U1.5V", "K1.VDD");
    work.wire("K1.GND", "U1.GND2");
    work.wire("K1.IN", "U1.GPIO5");
    work.wire("S1.1", "U1.GPIO4");
    work.wire("S1.2", "U1.GND3");
    EXPECT_EQ(work.said(), Said{"only_tells to U1"});
}

TEST(StopRule, TC2_without_any_motor_wired_it_still_only_tells) {
    StopWork work;
    work.insert("esp32-devkitc-v4");
    work.insert("estop-button", 200);
    work.wire("S1.1", "U1.GPIO4");
    work.wire("S1.2", "U1.GND3");
    EXPECT_EQ(work.said(), Said{"only_tells to U1"});
}

TEST(StopRule, TC2_a_coil_that_a_pin_drives_past_the_stop_is_an_error) {
    StopWork work;
    work.with_relay();
    work.wire("K1.VDD", "U1.GPIO5");
    work.wire("K1.GND", "U1.GND2");
    work.wire("S1.1", "U1.GPIO4");
    work.wire("S1.2", "U1.GND3");
    EXPECT_EQ(work.said(), Said{"only_tells to U1"});
}

TEST(StopRule, TC2_a_motor_that_is_supplied_around_the_stop_is_named) {
    StopWork work;
    work.mill();
    work.insert("mill-motor", 600);
    work.wire("PS1.+", "S1.1");
    work.wire("S1.2", "M1.1");
    work.wire("PS1.+", "M2.1");
    work.wire("M2.2", "PS1.-");
    EXPECT_EQ(work.said(), Said{"bypassed M2"});
}

TEST(StopRule, the_design_check_names_the_stop_the_motor_and_the_relay) {
    using namespace circuit_work;
    StopWork work;
    const auto checks = [&] { return *work.read("modules").member("checks")->as<bool>(); };
    EXPECT_FALSE(checks()) << "nothing to look at yet";
    work.with_relay();
    const auto row = [&] {
        const auto answer = core::electronics::read_design_check(work.model(), Value{json::Object{}}, [] { return false; });
        EXPECT_EQ(schema::check(answer, *schema::definition("view:design_check")).value_or(""), "") << json::write(answer);
        for (const auto &one : list_of(answer, "rows"))
            if (text_of(one, "kind") == "stop")
                return one;
        throw std::runtime_error("no row about the stop");
    };
    EXPECT_EQ(text_of(row(), "level"), "warning");
    EXPECT_EQ(text_of(row(), "designator"), "S1");
    work.wire("U1.5V", "S1.1");
    work.wire("S1.2", "K1.VDD");
    work.wire("K1.GND", "U1.GND2");
    const auto good = row();
    EXPECT_EQ(text_of(good, "level"), "ok");
    EXPECT_EQ(text_of(good, "state"), "breaks");
    EXPECT_FALSE(text_of(good, "relay").empty());
    EXPECT_EQ(list_of(good, "motors").size(), 1U);
    EXPECT_TRUE(checks());
}

TEST(StopRule, TC2_a_stop_that_is_not_connected_is_one_warning) {
    StopWork work;
    work.insert("estop-button");
    EXPECT_EQ(work.said(), Said{"loose"});
    work.insert("motor-supply-dc", 200);
    work.wire("PS1.+", "S1.1"); // one end is not enough
    EXPECT_EQ(work.said(), Said{"loose"});
}

TEST(StopRule, a_relay_that_keeps_itself_closed_is_a_way_around) {
    StopWork work;
    work.with_relay();
    work.wire("K1.GND", "U1.GND2");
    work.wire("PS1.+", "S1.1");
    work.wire("S1.2", "K1.VDD");
    work.wire("K1.VDD", "K1.NO"); // the coil gets its current from its own contact
    EXPECT_EQ(work.said(), Said{"bypassed M1"});
}

TEST(StopRule, the_closed_contact_of_a_relay_does_not_break_the_power) {
    StopWork work;
    work.mill();
    work.insert("relay-module", 800);
    work.wire("PS1.+", "K1.COM");
    work.wire("K1.NC", "M1.1");
    work.wire("PS1.+", "S1.1");
    work.wire("S1.2", "K1.VDD");
    work.wire("K1.GND", "PS1.-");
    EXPECT_EQ(work.said(), Said{"bypassed M1"});
}

TEST(StopRule, a_relay_whose_coil_is_not_wired_is_not_trusted) {
    StopWork work;
    work.with_relay();
    work.wire("S1.1", "PS1.+");
    work.wire("S1.2", "U1.5V");
    EXPECT_EQ(work.said(), Said{"bypassed M1"});
}

TEST(StopRule, a_stop_in_the_way_back_of_the_motor_is_no_break_of_its_supply) {
    StopWork work;
    work.insert("motor-supply-dc");
    work.insert("estop-button", 200);
    work.insert("mill-motor", 400);
    work.wire("PS1.+", "M1.1");
    work.wire("M1.2", "S1.1");
    work.wire("S1.2", "PS1.-");
    EXPECT_EQ(work.said(), Said{"bypassed M1"});
}

TEST(StopRule, a_resistor_beside_the_stop_is_a_way_around) {
    StopWork work;
    work.mill();
    work.insert("resistor", 600);
    work.wire("PS1.+", "S1.1");
    work.wire("S1.2", "M1.1");
    work.wire("R1.1", "S1.1");
    work.wire("R1.2", "S1.2");
    EXPECT_EQ(work.said(), Said{"bypassed M1"});
}

TEST(StopRule, a_driver_passes_the_power_on_and_stands_for_a_motor_that_is_not_wired) {
    StopWork work;
    work.insert("motor-supply-dc");
    work.insert("estop-button", 200);
    work.insert("l298n-driver", 400);
    work.wire("PS1.-", "U1.GND");
    work.wire("S1.2", "U1.12V");
    work.wire("PS1.+", "S1.1");
    EXPECT_EQ(work.said(), Said{"breaks U1"});
    work.insert("mill-motor", 600);
    work.wire("M1.1", "U1.A1");
    work.wire("M1.2", "U1.A2");
    EXPECT_EQ(work.said(), Said{"breaks M1"});
    work.wire("PS1.+", "U1.12V");
    EXPECT_EQ(work.said(), Said{"bypassed M1"});
}

TEST(StopRule, what_cannot_be_judged_is_said) {
    StopWork work;
    work.insert("mill-motor");
    EXPECT_EQ(work.said(), Said{"missing M1"});
    work.insert("estop-button", 200);
    work.insert("motor-supply-dc", 400);
    work.wire("PS1.+", "S1.1");
    work.wire("S1.2", "M1.1");
    work.insert("mill-motor", 600);
    EXPECT_EQ(work.said(), (Said{"breaks M1", "unsupplied M2"}));
}
