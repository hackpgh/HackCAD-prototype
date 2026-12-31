// The wiring list (R-ELEC-031): which connections need a wire, how long each has to be, what a member draws, types and takes away, and
// the wires in the parts list and in a file.
#include "core/electronics/wire_list.h"
#include "core/library/parts_list.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "circuit_work.h"

namespace {

using circuit_work::Array;
using circuit_work::Circuit;
using circuit_work::number_of;
using circuit_work::text_of;

/** The wires of the parts list: `red 2 x 940`. */
std::string bought(const Circuit &circuit) {
    std::string all;
    const auto list = core::library_commands::parts_list(circuit.model());
    if (const auto *wires = list.member("wires"))
        for (const auto &one : *wires->as<Array>())
            all += (all.empty() ? "" : ", ") + text_of(one, "colour") + " " + std::to_string(int(number_of(one, "count"))) + " x " + std::to_string(int(number_of(one, "length")));
    return all;
}

std::string typing(const std::string &from, const std::string &to, const std::string &length) {
    return Circuit::ends(from, to, R"(,"length":)" + length);
}

} // namespace

// R-ELEC-031 TC-1, the straight wire
TEST(circuit_wiring, straight_wire_has_20_mm_at_each_end) {
    Circuit circuit;
    circuit.insert("led-red");
    circuit.insert("led-red", 380);
    circuit.wire("D1.1", "D2.1");
    const auto rows = circuit.rows();
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_NEAR(number_of(rows[0], "length"), 420, 1e-6);
    EXPECT_NEAR(number_of(rows[0], "with_spare"), 470, 1e-6);
    EXPECT_EQ(text_of(rows[0], "how"), "straight");
    EXPECT_NE(bought(circuit).find("1 x 470"), std::string::npos) << bought(circuit);
}

TEST(circuit_wiring, a_tenth_more_rounded_up) {
    EXPECT_EQ(core::electronics::with_spare(420), 470);
    EXPECT_EQ(core::electronics::with_spare(100), 110);
    EXPECT_EQ(core::electronics::with_spare(100.1), 120);
    EXPECT_EQ(core::electronics::with_spare(700), 770);
}

// R-ELEC-031 TC-1, the wire to a slide and the typed length
TEST(circuit_wiring, longest_over_the_travel_and_typed) {
    Circuit circuit;
    const auto rail = circuit.place(circuit.box("Rail", 1000, 20, 20));
    const auto carriage = circuit.place(circuit.box("Carriage", 1000, 20, 20));
    circuit.join("slider", circuit.edge(rail, "end", "line-1"), circuit.edge(carriage, "end", "line-1"), R"(,"limits":{"travel":{"lowest":0,"highest":500}})");
    const auto parts = circuit.model().parts;
    circuit.insert("led-red", 0, 0, 0, R"(,"into":")" + parts[0]->id + "\"");
    circuit.insert("led-red", 100, 0, 0, R"(,"into":")" + parts[1]->id + "\"");
    circuit.wire("D1.1", "D2.1");
    auto row = circuit.rows().at(0);
    EXPECT_EQ(text_of(row, "how"), "travel");
    EXPECT_NEAR(number_of(row, "length"), 640, 1e-6) << circuit.origin(carriage).x;

    circuit.act("set_wire_length", typing("D1.1", "D2.1", "700"));
    row = circuit.rows().at(0);
    EXPECT_TRUE(*row.member("typed")->as<bool>());
    EXPECT_EQ(number_of(row, "length"), 700);
    EXPECT_NE(bought(circuit).find("1 x 770"), std::string::npos) << bought(circuit);
    circuit.act("set_wire_length", typing("D2.1", "D1.1", "null"));
    row = circuit.rows().at(0);
    EXPECT_FALSE(*row.member("typed")->as<bool>());
    EXPECT_NEAR(number_of(row, "length"), 640, 1e-6);
}

TEST(circuit_wiring, a_slide_without_a_limit_is_named) {
    Circuit circuit;
    const auto rail = circuit.place(circuit.box("Rail", 1000, 20, 20));
    const auto carriage = circuit.place(circuit.box("Carriage", 1000, 20, 20));
    circuit.join("slider", circuit.edge(rail, "end", "line-1"), circuit.edge(carriage, "end", "line-1"));
    const auto parts = circuit.model().parts;
    circuit.insert("led-red", 0, 0, 0, R"(,"into":")" + parts[0]->id + "\"");
    circuit.insert("led-red", 100, 0, 0, R"(,"into":")" + parts[1]->id + "\"");
    circuit.wire("D1.1", "D2.1");
    const auto row = circuit.rows().at(0);
    EXPECT_EQ(row.member("open_ended")->as<Array>()->size(), 1u) << json::write(row);
}

TEST(circuit_wiring, along_the_faces_of_the_body_that_holds_both) {
    Circuit circuit;
    const auto part = circuit.box("Case", 400, 100, 50);
    const auto feature = circuit.model().parts[0]->features[0]->id;
    const auto on = [&](const std::string &face) {
        return R"(,"joint":{"body":")" + feature + R"(","face":")" + feature + "/region(line-1,line-2,line-3,line-4)/" + face + "\"}";
    };
    circuit.insert("ws2812b-strip", 50, 50, 50, on("end"));
    circuit.insert("ws2812b-strip", 350, 50, 50, on("end"));
    circuit.wire("LS1.5V", "LS2.5V");
    const auto row = circuit.rows().at(0);
    EXPECT_EQ(text_of(row, "how"), "faces");
    EXPECT_GE(number_of(row, "length"), 340);
    EXPECT_LT(number_of(row, "length"), 350);
}

// R-ELEC-031 TC-2
TEST(circuit_wiring, a_row_is_a_connection) {
    Circuit circuit;
    circuit.insert("esp32-devkitc-v4");
    circuit.insert("relay-module", 100);
    ASSERT_TRUE(circuit.rows().empty());
    circuit.wire("U1.GPIO5", "K1.IN");
    EXPECT_EQ(circuit.rows().size(), 1u);
    EXPECT_EQ(circuit.with("U1.GPIO5"), "K1.IN");
    EXPECT_EQ(core::electronics::connections(circuit.netlist()), 1u);
    EXPECT_NE(circuit.refused("connect_wire", Circuit::ends("K1.IN", "U1.GPIO5")).find("already"), std::string::npos);
    circuit.act("delete_loose_wire", Circuit::ends("K1.IN", "U1.GPIO5"));
    EXPECT_TRUE(circuit.rows().empty());
    EXPECT_EQ(core::electronics::connections(circuit.netlist()), 0u);
    EXPECT_EQ(circuit.with("U1.GPIO5"), "");
}

TEST(circuit_wiring, what_a_board_makes_is_not_in_the_list) {
    Circuit circuit;
    circuit.act("add_layout", R"({"type":"milled","width":70,"height":50})");
    circuit.act("place_on_board", R"({"layout":"layout-1","library":"resistor","x":-10,"y":0})");
    circuit.act("place_on_board", R"({"layout":"layout-1","library":"resistor","x":10,"y":0})");
    circuit.act("connect_pins", Circuit::ends("R1.2", "R2.1"));
    EXPECT_TRUE(circuit.rows().empty());
    circuit.act("add_trace", R"({"layout":"layout-1","layer":"bottom","points":[[-4.92,0],[4.92,0]],"width":0.8})");
    EXPECT_TRUE(circuit.rows().empty());
    // From the board to a part beside it there is a wire again.
    circuit.insert("led-red", 100);
    circuit.wire("R2.2", "D1.1");
    EXPECT_EQ(circuit.rows().size(), 1u);
}

TEST(circuit_wiring, the_other_wires_of_a_net_stay) {
    Circuit circuit;
    for (int i = 0; i < 4; ++i)
        circuit.insert("led-red", 100 * i);
    circuit.act("add_net", R"({"name":"GND","role":"ground","pins":["D1.2","D2.2","D3.2","D4.2"]})");
    ASSERT_EQ(circuit.rows().size(), 3u) << "the shortest wires, from each to the next";
    for (const auto &row : circuit.rows())
        EXPECT_NEAR(number_of(row, "length"), 140, 1e-6);
    circuit.act("delete_loose_wire", Circuit::ends("D3.2", "D4.2"));
    ASSERT_EQ(circuit.rows().size(), 2u);
    EXPECT_EQ(circuit.with("D4.2"), "");
    EXPECT_EQ(circuit.with("D1.2"), "D2.2 D3.2");
    // Deleting a part takes its wires with it.
    circuit.act("delete_feature", R"({"feature":")" + circuit.model().parts.at(2)->features.at(0)->id + "\"}");
    EXPECT_EQ(circuit.rows().size(), 1u);
}

TEST(circuit_wiring, a_part_of_the_model_does_not_go_on_a_board_too) {
    Circuit circuit;
    circuit.insert("led-red");
    circuit.insert("led-red", 100);
    circuit.wire("D1.1", "D2.1");
    circuit.act("add_layout", R"({"type":"milled","width":70,"height":50})");
    EXPECT_NE(circuit.refused("place_on_board", R"({"layout":"layout-1","part":"D1","x":0,"y":0})").find("so it cannot be on a board too"), std::string::npos);
    EXPECT_NE(circuit.refused("place_on_board", R"({"layout":"layout-1","library":"ws2812b-strip","x":0,"y":0})").find("is not mounted on a board"), std::string::npos);
    circuit.act("place_on_board", R"({"layout":"layout-1","library":"led-red","x":0,"y":0})");
    EXPECT_EQ(circuit.netlist().parts.size(), 3u);
}

TEST(circuit_wiring, a_part_that_is_not_in_the_model_has_no_length) {
    Circuit circuit;
    circuit.act("add_electronic_part", R"({"library":"thing","prefix":"X","pins":[{"number":"1"},{"number":"2"}]})");
    circuit.insert("led-red");
    circuit.wire("X1.1", "D1.1");
    const auto list = circuit.read("wiring_list");
    ASSERT_EQ(list.member("rows")->as<Array>()->size(), 1u);
    EXPECT_FALSE(circuit.rows()[0].member("length")->as<double>());
    EXPECT_EQ(number_of(list, "unknown"), 1);
}

// R-ELEC-031 C6 with R-ASM-010 C7: the wires stand in the bill of materials and its file, by colour, once.
TEST(circuit_wiring, wires_in_the_bill_of_materials) {
    using core::library_commands::parts_list;
    using core::library_commands::parts_list_csv;
    Circuit circuit;
    circuit.insert("led-red");
    EXPECT_EQ(parts_list(circuit.model()).member("wires"), nullptr);
    circuit.insert("led-red", 380);
    circuit.act("add_electronic_part", R"({"library":"thing","prefix":"X","pins":[{"number":"1"}]})");
    circuit.wire("D1.1", "D2.1");
    circuit.wire("D1.2", "X1.1");
    const auto list = parts_list(circuit.model());
    EXPECT_EQ(schema::check(list, *schema::definition("view:parts_list")).value_or(""), "") << json::write(list);
    const auto wires = circuit_work::list_of(list, "wires");
    ASSERT_EQ(wires.size(), 2u);
    double unknown = 0;
    for (const auto &one : wires) {
        EXPECT_EQ(number_of(one, "count"), 1);
        EXPECT_EQ(text_of(one, "shown"), number_of(one, "unknown") > 0 ? "" : "470 mm");
        unknown += number_of(one, "unknown");
    }
    EXPECT_EQ(unknown, 1);
    for (const auto &row : circuit_work::list_of(list, "rows"))
        EXPECT_EQ(text_of(row, "name").find("wire"), std::string::npos);
    const auto file = parts_list_csv(circuit.model());
    EXPECT_NE(file.find(" wire,,,,,470 mm,10 % spare included\r\n"), std::string::npos) << file;
    EXPECT_NE(file.find(" wire,,,,,,1 without a length\r\n"), std::string::npos) << file;
    std::size_t lines = 0;
    for (auto at = file.find(" wire,"); at != std::string::npos; at = file.find(" wire,", at + 1))
        ++lines;
    EXPECT_EQ(lines, 2u) << file;
    circuit.act("set_units", R"({"units":"in_decimals"})");
    EXPECT_NE(parts_list_csv(circuit.model()).find(",18.6 in,"), std::string::npos) << "18.504 in, never less";
}

// R-ASM-010 TC-6: the circuit has a part once, so a sub-assembly that is placed twice does not double its wires; the list names its parts.
TEST(circuit_wiring, wires_of_a_part_that_is_placed_twice) {
    Circuit circuit;
    circuit.act("create_part", R"({"name":"Lamp"})");
    circuit.act("create_part", R"({"name":"Base"})");
    const auto lamp = circuit.model().parts.at(0)->id, base = circuit.model().parts.at(1)->id;
    circuit.insert("led-red", 0, 0, 0, R"(,"into":")" + lamp + "\"");
    circuit.insert("led-red", 380, 0, 0, R"(,"into":")" + base + "\"");
    circuit.wire("D1.1", "D2.1");
    const auto first = circuit.place(lamp), second = circuit.place(base);
    const auto before = bought(circuit);
    EXPECT_NE(before.find("1 x 470"), std::string::npos) << before;
    EXPECT_EQ(core::library_commands::parts_list(circuit.model()).member("wiredOnce"), nullptr);
    circuit.act("create_assembly", R"({"name":"Head","instances":[")" + first + "\"]}");
    circuit.act("insert_instance", R"({"assembly":"assembly-1"})");
    EXPECT_EQ(bought(circuit), before);
    const auto list = core::library_commands::parts_list(circuit.model());
    const auto once = circuit_work::list_of(list, "wiredOnce");
    ASSERT_EQ(once.size(), 1u) << json::write(list);
    EXPECT_EQ(*once[0].as<std::string>(), "Lamp");
    EXPECT_EQ(number_of(circuit_work::list_of(list, "rows").at(0), "count"), 3) << "two lamps and a base";
}

/** What the window needs to pick two pins in the view: where each is, as the Model tab and as the assembly shows it. */
TEST(circuit_wiring, each_pin_has_its_place) {
    Circuit circuit;
    circuit.act("add_electronic_part", R"({"library":"thing","prefix":"X","pins":[{"number":"1"}]})");
    circuit.insert("led-red", 100);
    const auto place = [&](const std::string &pin, const std::string &which) {
        for (const auto &one : circuit_work::list_of(circuit.read("wiring_list"), "pins"))
            if (text_of(one, "pin") == pin)
                return *one.member(which)->as<Array>();
        throw std::runtime_error("no pin " + pin);
    };
    EXPECT_TRUE(place("X1.1", "at").empty());
    const auto drawn = place("D1.1", "model_at");
    ASSERT_EQ(drawn.size(), 3u);
    EXPECT_NEAR(*drawn[0].as<double>(), 100, 5);
    EXPECT_EQ(json::write(json::Value{place("D1.1", "at")}), json::write(json::Value{drawn}));
    circuit.insert("led-red");
    circuit.wire("D1.1", "D2.1");
    const auto row = circuit.rows().at(0);
    EXPECT_EQ(json::write(*row.member("points")), json::write(*row.member("model_points")));
}

TEST(circuit_wiring, the_file_for_a_spreadsheet) {
    Circuit circuit;
    circuit.insert("led-red");
    circuit.insert("led-red", 380);
    circuit.wire("D1.1", "D2.1");
    const auto text = core::electronics::wiring_csv(circuit.model());
    EXPECT_EQ(text.substr(0, text.find('\r')), "From,To,Net,Colour,Length (mm),With spare (mm),Notes") << text;
    EXPECT_NE(text.find("D1.1 (anode),D2.1 (anode)"), std::string::npos) << text;
    EXPECT_NE(text.find("420,470"), std::string::npos) << text;
}
