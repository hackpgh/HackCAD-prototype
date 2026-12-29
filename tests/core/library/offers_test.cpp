// Where a part of the library may sit on another placed part, and taking one of the offers (R-ASM-006).
#include "core/assembly/offers.h"

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "core/assembly/mate.h"
#include "core/attach/attachment.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"
#include "core/model.h"
#include "core/schema.h"

#include "../drawing_parts.h"
#include "../mate_work.h"
#include "insert_work.h"

namespace {

using insert_work::Array;
using insert_work::Value;
using insert_work::text;

struct Shelf : mate_work::Bench {
    /** Places a library part as a part of its own in the assembly; the ID of the instance. */
    std::string bring(const std::string &file, const std::string &more, const std::string &at) {
        act("insert_part", R"({"file":)" + json::write(text(file)) + more + "}");
        return place(model().parts.back()->id, at);
    }
    kernel::Shape shape(const std::string &body) const { return core::attach::bodies_of(model())(body)->shape(); }
    double volume(const std::string &body) const { return kernel::measure(shape(body))->volume; }
    /** The number of the face of a body with this form that looks this way, the largest. */
    std::size_t face(const std::string &body, kernel::Form form, double x, double y, double z) const {
        const auto its = shape(body);
        std::vector<std::uint32_t> all;
        for (std::uint32_t i = 1; i <= kernel::face_count(its); ++i)
            all.push_back(i);
        const auto looks = kernel::looks(its, kernel::Part::face, all);
        std::size_t best = 0;
        double size = 0;
        for (std::size_t i = 0; i < looks->size(); ++i) {
            const auto &one = (*looks)[i];
            if (one.form == form && one.direction && std::abs(one.direction->x * x + one.direction->y * y + one.direction->z * z) > 0.999 && one.size > size &&
                (form != kernel::Form::flat || one.direction->x * x + one.direction->y * y + one.direction->z * z > 0)) {
                best = i + 1;
                size = one.size;
            }
        }
        return best;
    }
    Value ask(const std::string &instance, const std::string &on, const std::string &body, std::size_t face, const std::string &more) const {
        const auto args = R"({"instance":")" + instance + R"(","place":")" + on + R"(","body":")" + body + R"(","face":)" + std::to_string(face) + more + "}";
        EXPECT_EQ(schema::check(*json::parse(args), *schema::definition("query:mate_offers")).value_or(""), "");
        for (const auto &view : assembly::offer_apart_views()) {
            auto result = view.read(model(), *json::parse(args), [] { return false; });
            EXPECT_EQ(schema::check(result, *schema::definition("view:mate_offers")).value_or(""), "") << json::write(result);
            return result;
        }
        throw std::runtime_error("no view");
    }
    void accept(const Value &offers, std::size_t which) { act("accept_offer", json::write(*offers.member("offers")->as<Array>()->at(which).member("accept"))); }
    bool behind() const { return *apart("mate_upkeep").member("behind")->as<bool>(); }
};

std::vector<std::string> words(const Value &offers) {
    std::vector<std::string> all;
    for (const auto &one : *offers.member("offers")->as<Array>())
        all.push_back(*one.member("words")->as<std::string>());
    return all;
}

/** A circuit board of 70 x 50 with a screw hole at 30,0 and a Pico of 8 mm on its left; it is part-1, placed as inst-1. */
struct OnABoard : Shelf {
    std::string board;

    OnABoard() {
        act("add_layout", R"({"type":"milled","width":70,"height":50})");
        act("add_board_hole", R"({"layout":"layout-1","x":30,"y":0,"diameter":3})");
        act("place_on_board", R"({"layout":"layout-1","library":"raspberry-pi-pico","x":-10,"y":0,"height":8})");
        board = place("part-1", mate_work::shifted(0, 0, 0));
    }
    /** The upper side of the board, or of the Pico on it, as a click on it is told. */
    std::string top(const std::string &body) const {
        const auto name = core::attach::bodies_of(model())(body)->name_of(kernel::Part::face, std::uint32_t(face(body, kernel::Form::flat, 0, 0, 1)), body);
        return R"({"place":")" + board + R"(","on":"face","name":{"feature":")" + name->feature + R"(","path":")" + name->path + R"("}})";
    }
    std::vector<std::pair<std::string, std::string>> loose() const {
        const auto answer = apart("mate_upkeep");
        std::vector<std::pair<std::string, std::string>> all;
        for (const auto &one : *answer.member("pairs")->as<Array>())
            all.emplace_back(*one.member("still")->as<std::string>(), *one.member("moving")->as<std::string>());
        return all;
    }
};

/** A bracket 80 x 80 x 6 with a hole through its middle, placed at x = 100. */
std::string bored(Shelf &shelf, double diameter) {
    shelf.box("Bracket", 80, 80, 6);
    if (diameter > 0)
        mate_work::run(shelf, insert_work::hole(diameter, R"({"x":40,"y":40})"));
    return shelf.place("part-1", mate_work::shifted(100, 0, 0));
}

} // namespace

// R-ASM-006 TC-1
TEST(offers, a_motor_in_a_bore_at_each_quarter_turn_cuts_its_screw_holes) {
    for (const double bore : {22.0, 22.5}) {
        Shelf shelf;
        const auto bracket = bored(shelf, bore);
        const auto motor = shelf.bring(insert_work::nema17(), "", mate_work::shifted(300, 0, 0));
        const double before = shelf.volume("extrude-1");
        const auto top = shelf.face("extrude-1", kernel::Form::flat, 0, 0, 1);
        const auto offers = shelf.ask(motor, bracket, "extrude-1", top, R"(,"at":[142,41,6],"reach":20)");
        EXPECT_EQ(words(offers), (std::vector<std::string>{"1 of 5 holes fits", "1 of 5 holes fits, turned by 90\xC2\xB0", "1 of 5 holes fits, turned by 180\xC2\xB0",
                                                           "1 of 5 holes fits, turned by 270\xC2\xB0"}));
        shelf.accept(offers, 1);
        ASSERT_EQ(shelf.model().mates.size(), 1U);
        EXPECT_EQ(shelf.mate("mate-1").type, assembly::solver::Type::fastened);
        EXPECT_FALSE(shelf.mate("mate-1").automatic);
        const auto at = shelf.origin(motor);
        EXPECT_NEAR(at.x, 140, 1e-6);
        EXPECT_NEAR(at.y, 40, 1e-6);
        EXPECT_NEAR(at.z, 6, 1e-6);
        EXPECT_NEAR(std::abs(shelf.at(motor).turn[1]), 1, 1e-9) << "a quarter turn";
        EXPECT_NEAR(before - shelf.volume("extrude-1"), 4 * insert_work::PI * 1.7 * 1.7 * 6, 0.5) << "four screw holes, no second bore";
        EXPECT_FALSE(shelf.behind()) << "the picks are found again after the cut";
        const auto holes = kernel::bores(shelf.shape("extrude-1"));
        int screws = 0;
        for (const auto &hole : *holes)
            if (std::abs(hole.diameter - 3.4) < 1e-6) {
                ++screws;
                EXPECT_NEAR(std::abs(hole.start.x - 40), 15.5, 1e-6);
                EXPECT_NEAR(std::abs(hole.start.y - 40), 15.5, 1e-6);
            }
        EXPECT_EQ(screws, 4);
        ASSERT_TRUE(shelf.undo());
        EXPECT_TRUE(shelf.model().mates.empty());
        EXPECT_NEAR(shelf.volume("extrude-1"), before, 1e-6);
        EXPECT_NEAR(shelf.origin(motor).x, 300, 1e-9);
        ASSERT_TRUE(shelf.redo());
        EXPECT_NEAR(shelf.origin(motor).x, 140, 1e-6);
    }
}

// R-ASM-006 C1: how far a hole is counts from its rim, which is what one sees.
TEST(offers, a_large_bore_is_as_close_as_its_rim) {
    Shelf shelf;
    const auto bracket = bored(shelf, 22);
    const auto motor = shelf.bring(insert_work::nema17(), "", mate_work::shifted(300, 0, 0));
    const auto top = shelf.face("extrude-1", kernel::Form::flat, 0, 0, 1);
    EXPECT_EQ(words(shelf.ask(motor, bracket, "extrude-1", top, R"(,"at":[128,40,6],"reach":2)")).front(), "1 of 5 holes fits");
    EXPECT_EQ(words(shelf.ask(motor, bracket, "extrude-1", top, R"(,"at":[128,40,6],"reach":0.5)")).front(), "On the face");
}

// R-ASM-006 C5
TEST(offers, nothing_is_cut_for_a_part_that_is_not_a_footprint) {
    Shelf shelf;
    const auto bracket = bored(shelf, 22.5);
    const auto motor = shelf.bring(insert_work::nema17(), R"(,"as":"part")", mate_work::shifted(300, 0, 0));
    const double before = shelf.volume("extrude-1");
    shelf.accept(shelf.ask(motor, bracket, "extrude-1", shelf.face("extrude-1", kernel::Form::flat, 0, 0, 1), ""), 0);
    EXPECT_EQ(shelf.model().mates.size(), 1U);
    EXPECT_NEAR(shelf.volume("extrude-1"), before, 1e-9);
}

// R-ASM-006 C1, C2: with no hole near, it sits where it was dropped; a round part is not turned.
TEST(offers, a_plain_face_seats_the_part_and_a_round_one_is_offered_once) {
    Shelf shelf;
    const auto bracket = bored(shelf, 0);
    const auto top = shelf.face("extrude-1", kernel::Form::flat, 0, 0, 1);
    const auto motor = shelf.bring(insert_work::nema17(), R"(,"as":"part")", mate_work::shifted(300, 0, 0));
    auto offers = shelf.ask(motor, bracket, "extrude-1", top, R"(,"at":[120,30,6],"reach":5)");
    EXPECT_EQ(words(offers).size(), 4U);
    EXPECT_EQ(words(offers).front(), "On the face");
    shelf.accept(offers, 0);
    EXPECT_NEAR(shelf.origin(motor).x, 120, 1e-6);
    EXPECT_NEAR(shelf.origin(motor).y, 30, 1e-6);
    const auto gear = shelf.bring(insert_work::gear(), R"(,"as":"part")", mate_work::shifted(300, 0, 0));
    offers = shelf.ask(gear, bracket, "extrude-1", top, R"(,"at":[120,30,6],"reach":5)");
    EXPECT_EQ(words(offers), (std::vector<std::string>{"On the face"}));
}

// R-ASM-006 C1, C2: a gear goes on a shaft of its bore, with its middle where it was dropped.
TEST(offers, a_bore_goes_on_a_shaft_of_its_size) {
    Shelf shelf;
    mate_work::run(shelf, commands::part("Shaft"));
    mate_work::run(shelf, commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" + drawings::circle("circle-1", 0, 0, 4) +
                                                           R"(],"constraints":[]})"));
    mate_work::run(shelf, commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":100})"));
    const auto shaft = shelf.place("part-1");
    const auto gear = shelf.bring(insert_work::gear(), R"(,"as":"part")", mate_work::shifted(300, 0, 0));
    const auto body = shelf.model().parts.front()->features.back()->id;
    const auto round = shelf.face(body, kernel::Form::cylinder, 0, 0, 1);
    ASSERT_NE(round, 0U);
    const auto offers = shelf.ask(gear, shaft, body, round, R"(,"at":[4,0,60])");
    EXPECT_EQ(words(offers), (std::vector<std::string>{"On the shaft", "On the shaft, the other way round"}));
    shelf.accept(offers, 1);
    const auto parts = shelf.model().parts;
    const auto box = kernel::bounding_box(kernel::placed(shelf.shape(parts.back()->features.front()->id), shelf.at(gear))->shape);
    EXPECT_NEAR((box->low.z + box->high.z) / 2, 60, 1e-6);
    EXPECT_NEAR(box->low.x + box->high.x, 0, 1e-6);
    EXPECT_FALSE(shelf.behind());
}

TEST(offers, says_why_there_are_none) {
    Shelf shelf;
    const auto bracket = bored(shelf, 22);
    const auto second = shelf.place(shelf.box("Drawn here", 10, 10, 10));
    const auto top = shelf.face("extrude-1", kernel::Form::flat, 0, 0, 1);
    const auto why = [](const Value &answer) { return *answer.member("problem")->as<std::string>(); };
    EXPECT_NE(why(shelf.ask(second, bracket, "extrude-1", top, "")).find("Only parts from the library"), std::string::npos);
    const auto motor = shelf.bring(insert_work::nema17(), "", mate_work::shifted(300, 0, 0));
    EXPECT_EQ(why(shelf.ask(motor, motor, "library_part-1", 1, "")), "A part cannot be joined to itself.");
    EXPECT_EQ(why(shelf.ask(motor, bracket, "extrude-1", shelf.face("extrude-1", kernel::Form::cylinder, 0, 0, 1), "")), "Drop it on the flat face around the hole.");
}

// R-ASM-004 C1, C3: a circuit board is a part like any other; what is joined to it, or to a component on it, follows its drawing.
TEST(offers, joints_hold_on_a_circuit_board_and_its_components) {
    OnABoard shelf;
    const auto post = shelf.box("Post", 10, 10, 10);
    const auto on_board = shelf.place(post, mate_work::shifted(100, 0, 0)), on_pico = shelf.place(post, mate_work::shifted(200, 0, 0));
    shelf.join("fastened", shelf.top("board-1"), shelf.side(on_board, "start"), R"(,"align":true)");
    shelf.join("planar", shelf.top("board_component-1"), shelf.side(on_pico, "start"), R"(,"align":true)");
    const auto lowest = [&](const std::string &instance) { return kernel::bounding_box(kernel::placed(shelf.shape("extrude-1"), shelf.at(instance))->shape)->low.z; };
    EXPECT_NEAR(lowest(on_board), 1.6, 1e-6);
    EXPECT_NEAR(lowest(on_pico), 9.6, 1e-6);
    EXPECT_FALSE(shelf.behind());
    shelf.act("set_board", R"({"layout":"layout-1","thickness":3.2})");
    EXPECT_TRUE(shelf.behind());
    shelf.act("settle_mates", "{}");
    EXPECT_NEAR(lowest(on_board), 3.2, 1e-6);
    EXPECT_NEAR(lowest(on_pico), 11.2, 1e-6);
    shelf.act("delete_feature", R"({"feature":"board_component-1"})"); // the joint stays and says what it lacks
    shelf.act("settle_mates", "{}");
    EXPECT_EQ(shelf.model().mates.size(), 2U);
    EXPECT_NE(shelf.shown("mate-2").member("problem"), nullptr) << json::write(shelf.shown("mate-2"));
    EXPECT_EQ(shelf.shown("mate-1").member("problem"), nullptr) << json::write(shelf.shown("mate-1"));
}

// R-ASM-006 C6: a part that is put on the board, or on a component, is held there.
TEST(offers, what_touches_a_circuit_board_is_held) {
    OnABoard shelf;
    const auto post = shelf.box("Post", 10, 10, 10);
    const auto on_board = shelf.place(post, mate_work::shifted(20, 10, 1.6)), on_pico = shelf.place(post, mate_work::shifted(-15, -5, 9.6));
    EXPECT_EQ(shelf.loose(), (std::vector<std::pair<std::string, std::string>>{{shelf.board, on_board}, {shelf.board, on_pico}}));
}

// R-ASM-006 C4, C5: a footprint is cut into the plate of a circuit board, as Insert does in Model, and never into a bought component.
TEST(offers, a_component_of_a_circuit_board_is_not_cut) {
    OnABoard shelf;
    const auto motor = shelf.bring(insert_work::nema17(), "", mate_work::shifted(300, 0, 0));
    const auto offers = [&](const std::string &body) {
        return shelf.ask(motor, shelf.board, body, shelf.face(body, kernel::Form::flat, 0, 0, 1), R"(,"at":[0,0,5],"reach":1)");
    };
    const auto cuts = [](const Value &answer) { return answer.member("offers")->as<Array>()->front().member("accept")->member("cut") != nullptr; };
    EXPECT_TRUE(cuts(offers("board-1")));
    const auto on_pico = offers("board_component-1");
    EXPECT_FALSE(cuts(on_pico));
    const double plate = shelf.volume("board-1"), pico = shelf.volume("board_component-1");
    shelf.accept(on_pico, 0);
    EXPECT_EQ(shelf.model().mates.size(), 1U);
    EXPECT_NEAR(shelf.origin(motor).z, 9.6, 1e-6);
    EXPECT_NEAR(shelf.volume("board-1"), plate, 1e-9);
    EXPECT_NEAR(shelf.volume("board_component-1"), pico, 1e-9);
}
