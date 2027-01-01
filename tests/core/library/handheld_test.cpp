// The Handheld sample of the start screen: clean as shipped, and the board and the case follow the same settings (R-ELEC-030).
#include "core/assembly/interference.h"
#include "core/starters.h"

#include "../board_work.h"
#include "insert_work.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace {

using board_work::list, board_work::text;

constexpr const char *FRONT = "extrude-1", *BACK = "extrude-10";

// A copy of the sample, as the gallery opens it.
struct Handheld : board_work::Boarded {
    Handheld() {
        auto made = core::build_starter(*core::find_starter("sample-handheld"), {});
        if (const auto *refusal = std::get_if<core::Refusal>(&made))
            throw std::runtime_error(refusal->reason);
        document = core::Document(std::get<core::Model>(std::move(made)), core::builtin_commands());
    }

    // Changes a setting, and lets what follows the case settle as the app does.
    void set(const std::string &name, const std::string &formula) {
        const auto &all = model().parameters;
        const auto found = std::ranges::find(all, name, [](const auto &one) { return one->name; });
        ASSERT_NE(found, all.end()) << name;
        good(commands::make("edit_parameter", R"({"parameter":")" + (*found)->id + R"(","formula":")" + formula + "\"}"));
        settle();
    }
    void face(const std::string &variant) {
        good(commands::make("use_variant", R"({"variant":")" + variant + "\"}"));
        settle();
    }
    bool behind() const {
        for (const auto &[known, read] : core::apart_views())
            if (known == "case_upkeep")
                return *read(model(), *json::parse("{}"), {}).member("behind")->as<bool>();
        throw std::runtime_error("no view case_upkeep");
    }
    void settle() {
        for (int i = 0; i < 9 && behind(); ++i)
            good(commands::make("settle_case_links", "{}"));
        EXPECT_FALSE(behind());
    }

    // Every step of every body, with its reason when it is not built.
    void expect_built() const {
        const auto all = *eval::evaluate(eval::plan_of(model()), {.cache = cache});
        EXPECT_GE(all.bodies.size(), 19u);
        for (const auto &one : all.bodies) {
            EXPECT_TRUE(one.up_to_date) << one.id << ": " << one.failed;
            for (const auto &step : one.steps)
                EXPECT_EQ(step.state, eval::State::built) << one.id << " " << step.name << ": " << (step.failure ? step.failure->reason : "");
        }
    }
    void expect_no_collision() const {
        const auto found = assembly::interference(model(), {}, [] { return false; });
        ASSERT_TRUE(found);
        EXPECT_GE(found->checked, 19u);
        EXPECT_TRUE(found->unchecked.empty());
        for (const auto &one : found->overlaps)
            ADD_FAILURE() << one.first_name << " and " << one.second_name << " share " << one.volume << " mm3";
    }
    double wide(const std::string &id) const {
        const auto box = library_work::measures(shape(id));
        return box.high.x - box.low.x;
    }
    double board() const {
        const auto outline = list(view("board"), "outline");
        const auto x = [](const json::Value &point) { return *(*point.as<json::Array>())[0].as<double>(); };
        const auto [low, high] = std::ranges::minmax(outline, {}, x);
        return x(high) - x(low);
    }
};

} // namespace

// R-ELEC-030 TC-1, C1, C2
TEST(handheld, it_is_clean_as_shipped) {
    const Handheld sample;
    EXPECT_FALSE(sample.behind());
    sample.expect_built();
    sample.expect_no_collision();

    const auto check = sample.view("board_check");
    EXPECT_EQ(text(check, "problem"), "");
    EXPECT_TRUE(list(check, "errors").empty()) << json::write(check);
    EXPECT_TRUE(list(check, "unrouted").empty()) << json::write(check);

    std::vector<std::string> names;
    for (const auto &part : sample.model().parts)
        names.push_back(part->name);
    EXPECT_EQ(names, (std::vector<std::string>{"Front shell", "Back shell", "Caps", "Display, 5 inch", "Board"}));
    EXPECT_TRUE(std::ranges::any_of(sample.model().parts[1]->features, [](const auto &step) { return step->id == "library_part-1"; })) << "no battery in the back shell";

    // Every control has a signal that ends at a pin of the controller or of its converter, and a place on the board.
    const auto &netlist = *sample.model().netlist;
    std::vector<std::string> controls;
    for (const auto &part : netlist.parts) {
        if (part.library != "tactile-button" && part.library != "analog-stick")
            continue;
        controls.push_back(part.designator);
        const auto holds = [](const core::electronics::Net &net, const std::string &designator) {
            return std::ranges::any_of(net.pins, [&](const std::string &pin) { return pin.starts_with(designator + "."); });
        };
        EXPECT_TRUE(std::ranges::any_of(netlist.nets, [&](const auto &net) {
            return net.role == "signal" && holds(net, part.designator) && (holds(net, "U1") || holds(net, "U2"));
        })) << part.designator << " has no pin";
        const auto shown = sample.shown(part.designator);
        EXPECT_FALSE(list(shown, "pads").empty()) << part.designator << " is not on the board";
    }
    EXPECT_EQ(controls.size(), 11u);
    EXPECT_EQ(list(sample.view("board_case"), "links").size(), 11u);
}

// R-ELEC-030 TC-1, C3, V1
TEST(handheld, a_wider_face_widens_the_board_and_both_shells) {
    Handheld sample;
    const auto front = sample.wide(FRONT), back = sample.wide(BACK), board = sample.board();
    sample.set("face_width", "screen_width + 130 mm");
    EXPECT_NEAR(sample.wide(FRONT), front + 10, 1e-6);
    EXPECT_NEAR(sample.wide(BACK), back + 10, 1e-6);
    EXPECT_NEAR(sample.board(), board + 10, 1e-6);
    sample.expect_built();
    sample.expect_no_collision();
}

// R-ELEC-030 TC-1, C3. The traces do not follow the controls: the design check names the connections to draw again.
TEST(handheld, another_face_style_rebuilds_and_the_check_names_what_to_route_again) {
    Handheld sample;
    sample.face("variant-2"); // Deck-like
    sample.expect_built();
    sample.expect_no_collision();
    EXPECT_FALSE(list(sample.view("board_check"), "unrouted").empty());
    sample.face("variant-1"); // Switch-like
    sample.expect_built();
    const auto check = sample.view("board_check");
    EXPECT_TRUE(list(check, "errors").empty()) << json::write(check);
    EXPECT_TRUE(list(check, "unrouted").empty()) << json::write(check);
}

// R-ELEC-030 C3: the size of the screen and the places of the controls drive board and case too.
TEST(handheld, a_larger_screen_and_other_places_of_the_controls_rebuild) {
    Handheld sample;
    sample.set("screen_width", "120 mm");
    sample.set("screen_height", "70 mm");
    sample.set("buttons_y", "15 mm");
    sample.set("cluster_x", "screen_width / 2 + 31 mm");
    EXPECT_NEAR(sample.board(), 233, 1e-6);
    sample.expect_built();
    sample.expect_no_collision();
}
