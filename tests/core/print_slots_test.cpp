// Filament slots per body and face (R-PRT-004) and the filament list with grams (R-PRT-005).
#include "core/print/slots.h"

#include "core/bodies.h"
#include "core/files.h"
#include "core/kernel/kernel.h"
#include "core/printers.h"
#include "core/schema.h"
#include "core/session.h"

#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "slot_work.h"

namespace {

using slot_work::choose;
using slot_work::raise_block;
using slot_work::run;
using slot_work::slot;

json::Value slot_map(const core::Session &session) {
    const json::Value args{json::Object{}};
    EXPECT_EQ(schema::check(args, *schema::definition("query:slot_map")).value_or(""), "");
    auto result = core::print::read_slot_map(session, args);
    EXPECT_EQ(schema::check(result, *schema::definition("view:slot_map")).value_or(""), "") << json::write(result);
    return result;
}

std::string refused(core::Session &session, const std::string &command) {
    const auto done = session.execute(command);
    const auto *refusal = std::get_if<core::Refusal>(&done);
    return refusal ? refusal->reason : "ok";
}

const json::Value *body_of(const json::Value &map, const std::string &id) {
    for (const auto &body : *map.member("bodies")->as<json::Array>())
        if (*body.member("id")->as<std::string>() == id)
            return &body;
    return nullptr;
}

const json::Value &filament(const json::Value &map, int number) {
    for (const auto &one : *map.member("filaments")->as<json::Array>())
        if (*one.member("slot")->as<double>() == number)
            return one;
    static const json::Value none;
    ADD_FAILURE() << "no slot " << number;
    return none;
}

double grams(const json::Value &map, int number) {
    const auto *value = filament(map, number).member("grams");
    return value ? *value->as<double>() : -1;
}

using FaceSlots = std::vector<std::pair<std::uint32_t, int>>;

// The faces of the body that have a slot of their own, and that slot, as the map says.
FaceSlots face_slots(const json::Value &map, const std::string &id) {
    FaceSlots result;
    if (const auto *body = body_of(map, id))
        for (const auto &face : *body->member("faces")->as<json::Array>())
            for (const auto &number : *face.member("numbers")->as<json::Array>())
                result.emplace_back(static_cast<std::uint32_t>(*number.as<double>()),
                                    static_cast<int>(*face.member("slot")->as<double>()));
    return result;
}

// The number of the one face of a body with this area.
std::uint32_t face_with_area(const core::Session &session, const std::string &body, double area) {
    const auto made = core::shape(*session.document().snapshot(), body);
    EXPECT_TRUE(made && *made);
    if (!made || !*made)
        return 0;
    std::uint32_t found = 0;
    for (std::uint32_t face = 1; face <= kernel::face_count(**made); ++face)
        if (const auto measures = kernel::measure_face(**made, face); measures && std::abs(measures->area - area) < 1e-6) {
            EXPECT_EQ(found, 0u) << "two faces of " << area << " mm²";
            found = face;
        }
    return found;
}

core::Session reopened(const core::Session &session) {
    auto read = core::read(core::write(*session.document().snapshot()));
    EXPECT_TRUE(std::holds_alternative<core::Model>(read));
    return core::Session(core::Project{std::get<core::Model>(std::move(read)), nullptr});
}

} // namespace

// R-PRT-004 TC-1. HackCAD has no text yet, so a block raised 0.6 mm stands for the letters.
TEST(print_slots, a_face_keeps_its_own_slot_through_an_edit) {
    core::Session session;
    run(session, commands::part("Box"));
    run(session, commands::extrude("part-1", 40, 20, 10));
    raise_block(session);
    const auto top = face_with_area(session, "extrude-1", 50);
    ASSERT_NE(top, 0u);
    run(session, commands::make("set_slot", R"({"body":"extrude-1","face":)" + std::to_string(top) + R"(,"slot":3})"));
    auto map = slot_map(session);
    ASSERT_NE(body_of(map, "extrude-1"), nullptr);
    EXPECT_EQ(*body_of(map, "extrude-1")->member("slot")->as<double>(), 1) << "C1: a new body has slot 1";
    EXPECT_EQ(face_slots(map, "extrude-1"), (FaceSlots{{top, 3}}));

    run(session, commands::make("edit_extrude", R"({"feature":"extrude-1","width":60})"));
    map = slot_map(session);
    EXPECT_EQ(face_slots(map, "extrude-1"), (FaceSlots{{face_with_area(session, "extrude-1", 50), 3}}))
        << "C3: the same face, whatever its number is now";
    EXPECT_TRUE(map.member("notes")->as<json::Array>()->empty());

    run(session, commands::make("delete_feature", R"({"feature":"extrude-2"})"));
    map = slot_map(session);
    EXPECT_TRUE(face_slots(map, "extrude-1").empty());
    const auto &notes = *map.member("notes")->as<json::Array>();
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_NE(notes[0].as<std::string>()->find("Box"), std::string::npos) << *notes[0].as<std::string>();
}

// R-PRT-004 TC-2
TEST(print_slots, fewer_slots_lose_nothing) {
    core::Session session;
    run(session, commands::part("Clip"));
    run(session, commands::extrude("part-1", 20, 20, 20));
    run(session, choose("bambu-p1s-ams"));
    run(session, slot("extrude-1", 3));
    run(session, choose("prusa-mk4"));
    auto map = slot_map(session);
    EXPECT_EQ(*body_of(map, "extrude-1")->member("message")->as<std::string>(), "slot 3 is not on this printer");
    EXPECT_EQ(*body_of(map, "extrude-1")->member("slot")->as<double>(), 3);

    auto again = reopened(session);
    EXPECT_EQ(core::write(*again.document().snapshot()), core::write(*session.document().snapshot())) << "C7";
    run(again, choose("bambu-p1s-ams"));
    map = slot_map(again);
    EXPECT_EQ(*body_of(map, "extrude-1")->member("slot")->as<double>(), 3);
    EXPECT_EQ(body_of(map, "extrude-1")->member("message"), nullptr);
}

// R-PRT-004 C6, C7: a face's slot is saved with its name, and a slot of 0 gives the face back to its body.
TEST(print_slots, face_slots_are_saved_and_can_be_taken_back) {
    core::Session session;
    run(session, commands::part("Box"));
    run(session, commands::extrude("part-1", 40, 20, 10));
    run(session, commands::make("set_slot", R"({"body":"extrude-1","face":2,"slot":2})"));
    auto again = reopened(session);
    EXPECT_EQ(face_slots(slot_map(again), "extrude-1"), (FaceSlots{{2, 2}}));
    run(again, commands::make("set_slot", R"({"body":"extrude-1","face":2,"slot":0})"));
    EXPECT_TRUE(face_slots(slot_map(again), "extrude-1").empty());
    EXPECT_EQ(refused(again, slot("extrude-1", 0)), "A body needs a slot from 1 to 99.");
    EXPECT_EQ(refused(again, slot("extrude-9", 2)), "There is no body extrude-9.");
    EXPECT_TRUE(again.undo());
    EXPECT_EQ(face_slots(slot_map(again), "extrude-1").size(), 1u) << "one undo step";
}

// R-PRT-005 TC-1
TEST(print_slots, grams_of_a_cube_and_a_thin_plate) {
    const auto *pla = core::print::find_material("PLA");
    ASSERT_NE(pla, nullptr);
    EXPECT_DOUBLE_EQ(pla->density, 1.24);
    EXPECT_NEAR(core::print::printed_volume(8000, 2400), 2880 + 768, 1e-9);
    EXPECT_NEAR(core::print::grams(8000, 2400, pla->density), 4.52, 0.01);
    EXPECT_NEAR(core::print::grams(10000, 20400, pla->density), 12.40, 0.01);
    for (const char *name : {"PLA", "PETG", "ABS", "ASA", "TPU"}) {
        const auto *material = core::print::find_material(name);
        ASSERT_NE(material, nullptr) << name;
        EXPECT_GT(material->density, 0.9) << name;
        EXPECT_FALSE(std::string(material->source).empty()) << name;
    }
}

// R-PRT-005 TC-2
TEST(print_slots, totals_follow_slots_and_quantity) {
    core::Session session;
    run(session, commands::part("Cubes"));
    run(session, commands::extrude("part-1", 20, 20, 20));
    run(session, commands::extrude("part-1", 20, 20, 20));
    run(session, choose("bambu-p1s-ams"));
    run(session, commands::make("set_quantity", R"({"body":"extrude-2","quantity":3})"));
    auto map = slot_map(session);
    EXPECT_EQ(*filament(map, 1).member("material")->as<std::string>(), "PLA") << "C1: PLA";
    EXPECT_EQ(*filament(map, 1).member("colour")->as<std::string>(), "#FFFFFF") << "C1: in white";
    EXPECT_NEAR(grams(map, 1), 18.09, 0.02);
    EXPECT_NEAR(grams(map, 2), 0, 1e-9);

    run(session, commands::make("set_filament", R"({"slot":2,"material":"PETG"})"));
    run(session, slot("extrude-2", 2));
    map = slot_map(session);
    EXPECT_NEAR(grams(map, 1), 4.52, 0.02);
    EXPECT_NEAR(grams(map, 2), 13.90, 0.02);
    EXPECT_EQ(refused(session, commands::make("set_quantity", R"({"body":"extrude-2","quantity":0})")),
              "A body is printed at least once. To leave it out, change its process.");
}

// R-PRT-005 C4, C7: a body is printed as often as its part is placed, until somebody chooses a number.
TEST(print_slots, the_quantity_follows_the_assembly) {
    core::Session session;
    run(session, commands::part("Foot"));
    run(session, commands::extrude("part-1", 20, 20, 20));
    run(session, commands::part("Knob"));
    run(session, commands::extrude("part-2", 10, 10, 10));
    run(session, choose("prusa-mk4"));
    const auto count = [&](const char *body, const char *name) {
        const auto map = slot_map(session);
        const auto *value = body_of(map, body)->member(name);
        return value ? *value->as<double>() : -1;
    };
    EXPECT_EQ(count("extrude-1", "placed"), -1) << "nothing is placed";
    const auto once = grams(slot_map(session), 1);
    for (int i = 0; i < 4; ++i)
        run(session, commands::make("insert_instance", R"({"part":"part-1"})"));
    EXPECT_EQ(count("extrude-1", "quantity"), 4);
    EXPECT_EQ(count("extrude-1", "placed"), 4);
    EXPECT_EQ(count("extrude-2", "quantity"), 1) << "somebody marked it for printing, so it is not left out";
    EXPECT_EQ(count("extrude-2", "placed"), 0);
    EXPECT_GT(grams(slot_map(session), 1), 3 * once);

    run(session, commands::make("set_quantity", R"({"body":"extrude-1","quantity":1})"));
    EXPECT_EQ(count("extrude-1", "quantity"), 1) << "a test piece";
    run(session, commands::make("insert_instance", R"({"part":"part-1"})"));
    EXPECT_EQ(count("extrude-1", "quantity"), 1) << "a chosen number stays";
    EXPECT_EQ(count("extrude-1", "placed"), 5);
    run(session, commands::make("set_quantity", R"({"body":"extrude-1","quantity":5})"));
    run(session, commands::make("delete_instances", R"({"instances":["inst-1"]})"));
    EXPECT_EQ(count("extrude-1", "quantity"), 4) << "the number of the assembly follows it again";
}

// R-PRT-005 C5, C6: what the list says in words.
TEST(print_slots, words_of_the_list) {
    EXPECT_EQ(core::print::about_grams(4.68), "about 5 g");
    EXPECT_EQ(core::print::about_grams(34.4), "about 34 g");
    EXPECT_EQ(core::print::about_grams(0.99), "under 1 g");
    EXPECT_EQ(core::print::about_grams(0), "under 1 g");

    core::Session session;
    run(session, commands::part("Cubes"));
    run(session, commands::extrude("part-1", 20, 20, 20));
    run(session, commands::extrude("part-1", 5, 5, 5));
    run(session, choose("prusa-mk4"));
    EXPECT_FALSE(*slot_map(session).member("oneColour")->as<bool>());
    run(session, slot("extrude-2", 2));
    const auto map = slot_map(session);
    EXPECT_TRUE(*map.member("oneColour")->as<bool>());
    EXPECT_EQ(*map.member("slots")->as<double>(), 1);
    EXPECT_FALSE(*filament(map, 2).member("onPrinter")->as<bool>()) << "listed, as a body uses it";
}
