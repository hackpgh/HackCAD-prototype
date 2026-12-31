// Packing bodies on plates (R-PRT-008).
#include "core/print/pack.h"
#include "core/print/plates.h"

#include "core/printers.h"
#include "core/schema.h"
#include "core/session.h"

#include <algorithm>
#include <cstdint>
#include <random>
#include <set>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"

namespace {

using core::print::Packing;
using core::print::Piece;
using core::print::PLATE_GAP;

const core::print::Size MK4{.x = 250, .y = 210, .z = 220};

Piece piece(const std::string &body, double x, double y, double z, int copy = 1, const std::string &group = "PLA") {
    return {.body = body, .copy = copy, .size = {.x = x, .y = y, .z = z}, .group = group};
}

// Every body inside the bed by its plate's edge, and any two on one plate at least the gap apart.
void well_placed(const Packing &packing, const core::print::Size &bed) {
    for (const auto &plate : packing.plates) {
        for (const auto &one : plate.placed) {
            EXPECT_GE(one.x, plate.edge - 1e-9) << one.body;
            EXPECT_GE(one.y, plate.edge - 1e-9) << one.body;
            EXPECT_LE(one.x + one.width, bed.x - plate.edge + 1e-9) << one.body;
            EXPECT_LE(one.y + one.depth, bed.y - plate.edge + 1e-9) << one.body;
        }
        for (std::size_t i = 0; i < plate.placed.size(); ++i)
            for (std::size_t k = i + 1; k < plate.placed.size(); ++k) {
                const auto &a = plate.placed[i], &b = plate.placed[k];
                const bool apart = a.x + a.width + PLATE_GAP <= b.x + 1e-9 || b.x + b.width + PLATE_GAP <= a.x + 1e-9 ||
                                   a.y + a.depth + PLATE_GAP <= b.y + 1e-9 || b.y + b.depth + PLATE_GAP <= a.y + 1e-9;
                EXPECT_TRUE(apart) << a.body << " " << a.copy << " and " << b.body << " " << b.copy;
            }
    }
}

std::size_t placed_count(const Packing &packing) {
    std::size_t count = 0;
    for (const auto &plate : packing.plates)
        count += plate.placed.size();
    return count;
}

void run(core::Session &session, const std::string &command) {
    ASSERT_TRUE(std::holds_alternative<std::uint64_t>(session.execute(command))) << command;
}

std::string refused(core::Session &session, const std::string &command) {
    const auto done = session.execute(command);
    const auto *refusal = std::get_if<core::Refusal>(&done);
    return refusal ? refusal->reason : "ok";
}

std::string choose(const std::string &printer) {
    const auto &found = *core::find_printer(core::builtin_printers(), printer);
    return commands::make("set_printer", json::write(json::Value{json::Object{{"printer", core::source_json(found)}}}));
}

json::Value view(const core::Session &session, const char *name) {
    const json::Value args{json::Object{}};
    auto result = core::print::read_pack(*session.document().snapshot(), args, {});
    if (std::string(name) == "print_pack") {
        EXPECT_EQ(schema::check(result, *schema::definition("view:print_pack")).value_or(""), "") << json::write(result);
        return result;
    }
    for (const auto &one : core::print::plate_views())
        if (one.name == name) {
            auto read = one.read(session, args);
            EXPECT_EQ(schema::check(read, *schema::definition(std::string("view:") + name)).value_or(""), "") << json::write(read);
            return read;
        }
    ADD_FAILURE() << name;
    return {};
}

const json::Array &plates_of(const json::Value &value) { return *value.member("plates")->as<json::Array>(); }

// Pack, keep and read the plates, as the window does.
json::Value packed(core::Session &session) {
    const auto found = view(session, "print_pack");
    run(session, commands::make("set_plates", json::write(json::Value{json::Object{{"packing", *found.member("packing")}}})));
    return view(session, "print_plates");
}

// Boxes as bodies of their own parts, in the document.
void boxes(core::Session &session, const std::vector<double> &sides) {
    int n = 0;
    for (const double side : sides) {
        ++n;
        run(session, commands::part("Box " + std::to_string(n)));
        run(session, commands::extrude("part-" + std::to_string(n), side, side, side));
    }
}

} // namespace

// R-PRT-008 TC-1: a baseplate and its bins, as they lie.
TEST(print_pack, a_baseplate_and_bins) {
    const std::vector<Piece> pieces{piece("baseplate", 126, 84, 5),       piece("small", 41.5, 41.5, 40, 1),
                                    piece("small", 41.5, 41.5, 40, 2),    piece("double", 83.5, 41.5, 40, 1),
                                    piece("double", 83.5, 41.5, 40, 2),   piece("triple", 125.5, 41.5, 40),
                                    piece("big", 125.5, 83.5, 40)};
    const auto packing = core::print::pack(pieces, MK4);
    EXPECT_EQ(placed_count(packing), 7u);
    EXPECT_LE(packing.plates.size(), 3u);
    EXPECT_TRUE(packing.left_off.empty());
    for (const auto &plate : packing.plates)
        EXPECT_DOUBLE_EQ(plate.edge, PLATE_GAP);
    well_placed(packing, MK4);
}

// R-PRT-008 TC-3 (and C7): an oversized plate alone on its bed, a bar left off, the same plates twice.
TEST(print_pack, too_big_and_the_same_twice) {
    std::vector<Piece> pieces{piece("plate", 250, 210, 5), piece("bar", 300, 20, 5)};
    for (int i = 1; i <= 10; ++i)
        pieces.push_back(piece("cube" + std::to_string(i), 30, 30, 30));
    const auto first = core::print::pack(pieces, MK4);
    std::ranges::reverse(pieces);
    const auto second = core::print::pack(pieces, MK4);
    ASSERT_EQ(first.plates.size(), second.plates.size());
    for (std::size_t p = 0; p < first.plates.size(); ++p) {
        ASSERT_EQ(first.plates[p].placed.size(), second.plates[p].placed.size());
        for (std::size_t i = 0; i < first.plates[p].placed.size(); ++i) {
            const auto &a = first.plates[p].placed[i], &b = second.plates[p].placed[i];
            EXPECT_EQ(a.body, b.body);
            EXPECT_EQ(a.x, b.x);
            EXPECT_EQ(a.y, b.y);
            EXPECT_EQ(a.turned, b.turned);
        }
    }
    const auto alone = std::ranges::find_if(first.plates, [](const auto &plate) {
        return std::ranges::any_of(plate.placed, [](const auto &one) { return one.body == "plate"; });
    });
    ASSERT_NE(alone, first.plates.end());
    EXPECT_EQ(alone->placed.size(), 1u);
    EXPECT_DOUBLE_EQ(alone->edge, 0);
    ASSERT_EQ(first.left_off.size(), 1u);
    EXPECT_EQ(first.left_off.front().body, "bar");
    ASSERT_EQ(first.left_off.front().fit.over.size(), 1u);
    EXPECT_EQ(first.left_off.front().fit.over.front().axis, 'x');
    EXPECT_NEAR(first.left_off.front().fit.over.front().by, 50, 1e-9);
    EXPECT_EQ(placed_count(first), 11u);
    well_placed(first, MK4);
}

// C2: the edge is made smaller only for what needs it, and the body sits in the middle.
TEST(print_pack, a_smaller_edge) {
    const auto packing = core::print::pack({piece("wide", 245, 100, 5), piece("cube", 30, 30, 30)}, MK4);
    ASSERT_EQ(packing.plates.size(), 2u);
    const auto &own = packing.plates.front().placed.front().body == "wide" ? packing.plates.front() : packing.plates.back();
    EXPECT_NEAR(own.edge, 2.5, 1e-9);
    EXPECT_NEAR(own.placed.front().x, 2.5, 1e-9);
    EXPECT_NEAR(own.placed.front().y, 55, 1e-9);
}

// R-PRT-008 TC-2: three PETG boxes and three PLA ones, two white and one black.
TEST(print_pack, materials_and_colours) {
    const auto setup = [](core::Session &session, const std::string &printer) {
        boxes(session, {50, 50, 50, 50, 50, 50});
        run(session, choose(printer));
        run(session, commands::make("set_filament", R"({"slot":1,"material":"PETG","colour":"#FFFFFF"})"));
        run(session, commands::make("set_filament", R"({"slot":2,"material":"PLA","colour":"#FFFFFF"})"));
        run(session, commands::make("set_filament", R"({"slot":3,"material":"PLA","colour":"#000000"})"));
        for (const auto &[body, slot] : {std::pair{"extrude-4", 2}, {"extrude-5", 2}, {"extrude-6", 3}})
            run(session, commands::make("set_slot", std::string(R"({"body":")") + body + R"(","slot":)" + std::to_string(slot) + "}"));
    };
    core::Session ams;
    setup(ams, "bambu-p1s-ams");
    const auto many = packed(ams);
    ASSERT_EQ(plates_of(many).size(), 2u) << json::write(many);
    std::set<std::string> materials;
    for (const auto &plate : plates_of(many))
        materials.insert(*plate.member("material")->as<std::string>());
    EXPECT_EQ(materials, (std::set<std::string>{"PETG", "PLA"}));

    core::Session one;
    setup(one, "prusa-mk4");
    EXPECT_EQ(plates_of(packed(one)).size(), 3u);
}

// R-PRT-008 C10: the plates are kept, out of date when the model changes, valid again after undo, gone after the next.
TEST(print_pack, kept_and_out_of_date) {
    core::Session session;
    boxes(session, {20, 30});
    run(session, choose("prusa-mk4"));
    EXPECT_FALSE(*view(session, "print_plates").member("packed")->as<bool>());
    const auto plates = packed(session);
    EXPECT_TRUE(*plates.member("packed")->as<bool>());
    EXPECT_FALSE(*plates.member("outOfDate")->as<bool>());
    EXPECT_EQ(plates_of(plates).size(), 1u);
    run(session, commands::distance("extrude-1", 25));
    EXPECT_TRUE(*view(session, "print_plates").member("outOfDate")->as<bool>());
    session.undo();
    EXPECT_FALSE(*view(session, "print_plates").member("outOfDate")->as<bool>());
    session.undo();
    EXPECT_FALSE(*view(session, "print_plates").member("packed")->as<bool>());
}

// R-PRT-008 C1, C10: as many copies as are placed, and one more placing makes the plates out of date.
TEST(print_pack, copies_follow_the_assembly) {
    core::Session session;
    boxes(session, {20, 30});
    run(session, choose("prusa-mk4"));
    packed(session);
    const auto put = [&] { run(session, commands::make("insert_instance", R"({"part":"part-1"})")); };
    put();
    EXPECT_FALSE(*view(session, "print_plates").member("outOfDate")->as<bool>()) << "it is still printed once";
    put();
    EXPECT_TRUE(*view(session, "print_plates").member("outOfDate")->as<bool>());
    const auto plates = packed(session);
    EXPECT_FALSE(*plates.member("outOfDate")->as<bool>());
    EXPECT_EQ(plates_of(plates).front().member("bodies")->as<json::Array>()->size(), 3u) << "two of the first and the one that is not placed";
}

// R-TYPE-010 TC-2 and SCR-PRINT-01 I5: a body moved on its plate keeps its place; it cannot leave the bed or lie on another.
TEST(print_pack, moved_on_a_plate) {
    core::Session session;
    boxes(session, {20, 30});
    run(session, choose("prusa-mk4"));
    packed(session);
    run(session, commands::make("move_on_plate", R"({"body":"extrude-1","copy":1,"x":50,"y":60})"));
    EXPECT_EQ(refused(session, commands::make("move_on_plate", R"({"body":"extrude-1","copy":1,"x":240,"y":60})")), "That is off the bed.");
    run(session, commands::make("set_process", R"({"bodies":["extrude-1"],"process":"cut"})"));
    run(session, commands::make("set_process", R"({"bodies":["extrude-1"],"process":"print"})"));
    const auto plates = view(session, "print_plates");
    for (const auto &body : *plates_of(plates).front().member("bodies")->as<json::Array>())
        if (*body.member("body")->as<std::string>() == "extrude-1") {
            EXPECT_DOUBLE_EQ(*body.member("x")->as<double>(), 50);
            EXPECT_DOUBLE_EQ(*body.member("y")->as<double>(), 60);
            return;
        }
    ADD_FAILURE() << json::write(plates);
}

// C8: what fails the bed check of the printer is listed with by how much.
TEST(print_pack, left_off_in_the_document) {
    core::Session session;
    boxes(session, {20});
    run(session, commands::part("Long"));
    run(session, commands::extrude("part-2", 300, 20, 5));
    run(session, choose("prusa-mk4"));
    const auto found = view(session, "print_pack");
    const auto &left = *found.member("packing")->member("leftOff")->as<json::Array>();
    ASSERT_EQ(left.size(), 1u) << json::write(found);
    EXPECT_EQ(*left.front().member("body")->as<std::string>(), "extrude-2");
    EXPECT_EQ(*left.front().member("over")->as<json::Array>()->front().member("axis")->as<std::string>(), "x");
    EXPECT_NEAR(*left.front().member("over")->as<json::Array>()->front().member("by")->as<double>(), 50, 1e-6);
}
