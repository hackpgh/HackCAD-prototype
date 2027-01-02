// The module electronics (src/core/electronics/commands.cpp): a half breadboard, which makes the netlist, a resistor and an LED, a
// net, a pin added to it, a connection, parts in its holes and a net on its rail, a milled board drawn from end to end, and the LED and the breadboard
// deleted; then a wire, its length, a pin of the controller, its name, a preset and a pasted list.
#pragma once

#include "example.h"
#include "library.h"

#include "../kicad/kicad_board.h"
#include "../kicad/linked_text.h"

namespace examples {

inline Set electronics() {
    return {"electronics",
            {{"add_layout", R"({"type":"breadboard-half"})"},
             {"add_electronic_part", R"({"library":"resistor","prefix":"R","value":"220 Ω","pins":[{"number":"1"},{"number":"2"}]})"},
             {"add_electronic_part", R"({"library":"led-red","prefix":"D","value":"red","pins":[{"number":"1","name":"anode"},)"
                                     R"({"number":"2","name":"cathode"}],"ratings":{"forward_voltage":2.0,"forward_current":0.02}})"},
             {"add_net", R"({"name":"LED_A","role":"signal","pins":["R1.2"]})"},
             {"add_to_net", R"({"net":"net-1","pin":"D1.1"})"},
             {"connect_pins", R"({"from":"R1.1","to":"D1.2"})"},
             {"place_in_holes", R"({"layout":"layout-1","part":"R1","hole":"a5","to_hole":"a9"})"},
             {"place_in_holes", R"({"layout":"layout-1","library":"arduino-nano","value":"Nano","hole":"d12","rotation":90})"},
             {"set_rail_net", R"({"layout":"layout-1","rail":"bottom+","net":"net-1"})"},
             {"add_layout", R"({"type":"milled","width":70,"height":50})"},
             {"set_board", R"({"layout":"layout-2","width":60,"height":40,"corner":3,"copper":2,"thickness":1.6})"},
             {"place_on_board", R"({"layout":"layout-2","part":"R1","x":-10,"y":0})"},
             {"place_on_board", R"({"layout":"layout-2","library":"tactile-button","x":15,"y":8,"rotation":90,"side":"top","height":5})"},
             {"take_off_board", R"({"layout":"layout-2","part":"S1"})"},
             {"place_on_board", R"({"layout":"layout-2","part":"D1","x":10,"y":0})"},
             {"add_board_hole", R"({"layout":"layout-2","x":-25,"y":-15,"diameter":3})"},
             {"change_board_hole", R"({"layout":"layout-2","hole":"drill-1","x":-24,"y":-14,"diameter":3.2})"},
             {"add_keep_out", R"({"layout":"layout-2","points":[[-28,10],[-20,10],[-20,18],[-28,18]]})"},
             {"set_board_rules", R"({"layout":"layout-2","bit":{"kind":"v","angle":30,"tip":0.1,"depth":0.1},"width":0.8,"clearance":0.5})"},
             {"add_via", R"({"layout":"layout-2","net":"net-1","x":0,"y":10,"drill":0.9,"size":2})"},
             {"add_trace", R"({"layout":"layout-2","layer":"bottom","points":[[-4.92,0],[0,10]],"width":0.8})"},
             {"change_trace", R"({"layout":"layout-2","trace":"trace-1","segment":0,"by":{"x":1,"y":0}})"},
             {"lock_traces", R"({"layout":"layout-2","traces":["trace-1"],"locked":false})"},
             {"apply_routes", R"({"layout":"layout-2","net":"net-1","change":{"remove":[],"traces":[],"vias":[],"moved":[{"trace":"trace-1","points":[[-4.92,0],[-2,6],[0,10]]}]}})"},
             {"add_jumper", R"({"layout":"layout-2","net":"net-1","x":0,"y":-12})"},
             {"make_trace", R"({"layout":"layout-2","jumper":"J1","change":{"remove":[],"traces":[],"vias":[],"moved":[]}})"},
             {"make_jumper", R"({"layout":"layout-2","jumper":{"net":"net-1","points":[[0,-12],[5.08,-12]],"drill":0.9,"size":2},"change":{"remove":[],"traces":[],"vias":[],"moved":[]}})"},
             {"change_jumper", R"({"layout":"layout-2","jumper":"J1","part":"resistor","size":2.2})"},
             {"delete_board_items", R"({"layout":"layout-2","items":["via-1","keepout-1"]})"},
             {"decline_kicad", R"({"layout":"layout-2"})"},
             {"set_part_value", R"({"part":"R1","value":"220 Ω"})"},
             {"delete_electronic_part", R"({"part":"D1"})"},
             {"add_wire", R"({"layout":"layout-1","from":"b2","to":"e3","bends":["b3"],"style":"flat"})"},
             {"delete_wire", R"({"layout":"layout-1","from":"b2","to":"e3"})"},
             {"remove_connection", R"({"layout":"layout-1","from":"R1.2","to":"bottom+"})"},
             {"add_layout", R"({"type":"perfboard","columns":24,"rows":18})"},
             {"solder_bridge", R"({"layout":"layout-3","holes":["c3","c4","d4"]})"},
             {"add_layout", R"({"type":"stripboard","columns":24,"rows":10})"},
             {"cut_strip", R"({"layout":"layout-4","hole":"c10"})"},
             {"promote_board", R"({"layout":"layout-1","type":"milled","copper":1,"side":"top","bit":{"kind":"v","angle":30,"tip":0.1,"depth":0.1},"priority":"jumpers","rails":{"-":"GND","+":"5V","bottom-":"GND 2","bottom+":"5V 2"}})"},
             {"delete_layout", R"({"layout":"layout-1"})"},
             {"add_electronic_part", R"({"library":"tmc2209-driver","prefix":"U","pins":[{"number":"STEP"},{"number":"DIR"},{"number":"EN"},{"number":"VIO"},{"number":"VM","role":"supply"},{"number":"GND1","role":"ground"},{"number":"GND2","role":"ground"},{"number":"OA1"},{"number":"OA2"},{"number":"OB1"},{"number":"OB2"}]})"},
             {"add_electronic_part", R"({"library":"tmc2209-driver","prefix":"U","pins":[{"number":"STEP"},{"number":"DIR"},{"number":"EN"},{"number":"VIO"},{"number":"VM","role":"supply"},{"number":"GND1","role":"ground"},{"number":"GND2","role":"ground"},{"number":"OA1"},{"number":"OA2"},{"number":"OB1"},{"number":"OB2"}]})"},
             {"add_electronic_part", R"({"library":"stepper-motor-nema-17","prefix":"M","pins":[{"number":"A1"},{"number":"A2"},{"number":"B1"},{"number":"B2"}]})"},
             {"add_electronic_part", R"({"library":"stepper-motor-nema-17","prefix":"M","pins":[{"number":"A1"},{"number":"A2"},{"number":"B1"},{"number":"B2"}]})"},
             {"add_electronic_part", R"({"library":"led-red","prefix":"D","pins":[{"number":"1"},{"number":"2"}]})"},
             {"connect_wire", R"({"from":"U1.D2","to":"D1.1"})"},
             {"set_wire_length", R"({"from":"U1.D2","to":"D1.1","length":200})"},
             {"delete_loose_wire", R"({"from":"U1.D2","to":"D1.1"})"},
             {"assign_pin", R"({"pin":"D1.1","to":"U1.D3"})"},
             {"name_pin", R"({"pin":"U1.D3","name":"status"})"},
             {"apply_preset", R"({"preset":"stepper-2-axis","controller":"U1"})"},
             {"add_pin_list", R"({"text":"U1 GND1 -> D1 2"})"},
             {"add_cable", R"({"from":"U1.D2","to":"D1.1","thickness":4})"},
             {"edit_cable", R"({"cable":"cable-1","name":"Lamp cable","bend":12})"},
             {"delete_cable", R"({"cable":"cable-1"})"},
             // A module of the library on a plate, and a board from measurements.
             {"insert_part", inserted("buck-converter-5v", R"("as":"part")")},
             {"add_mounting_plate", R"({"modules":["library_part-1"]})"},
             {"edit_mounting_plate", R"({"feature":"mounting_plate-1","thickness":4,"fixing":"screw"})"},
             {"add_reference_board", R"({"length":50,"width":30,"hole":3,"across":40,"along":20,"photo":{"image":"/9j/AA==","trace":{"corners":[]}},"ports":[{"name":"USB","edge":"left","distance":15,"width":9,"height":3.5,"above":0}]})"},
             {"edit_reference_board", R"({"feature":"reference_board-1","length":60})"},
             {"add_board_enclosure", R"({"board":"reference_board-1","fan":0})"},
             {"edit_board_enclosure", R"({"feature":"board_enclosure-1","wall":2.5,"lid":"screws","off":["reference_board-1/USB"]})"},
             {"add_board_cutouts", R"({"part":"part-1","body":"board_enclosure-1","board":"reference_board-1","from":"ports","notches":["reference_board-1/USB"]})"},
             {"edit_board_cutouts", R"({"feature":"board_cutouts-1","clearance":0.5})"},
             {"insert_part", inserted("lipo-battery", R"("as":"part")")},
             {"confirm_battery", R"({"feature":"library_part-2","points":["protected","fuse"]})"},
             // A part takes its place from a round hole in a plate over the board, then the hole from the part.
             {"create_part", R"({"name":"Front"})"},
             {"add_sketch", R"({"part":"part-7","attachment":{"plane":"top","offset":9},"entities":[{"id":"circle-1","kind":"circle","center":[0,0],"radius":30}],"constraints":[]})"},
             {"add_extrude", R"({"part":"part-7","sketch":"sketch-1","regions":["circle-1"],"distance":2})"},
             {"add_sketch", R"({"part":"part-7","attachment":{"plane":"top","offset":9},"entities":[{"id":"circle-1","kind":"circle","center":[12,4],"radius":5}],"constraints":[]})"},
             {"add_extrude", R"({"part":"part-7","sketch":"sketch-2","regions":["circle-1"],"distance":2,"operation":"cut","body":"extrude-1"})"},
             {"place_from_case", R"({"layout":"layout-2","part":"R1","opening":{"feature":"extrude-1","path":"extrude-1/region(circle-1)/end+extrude-2/circle-1/side"}})"},
             {"reverse_case_link", R"({"layout":"layout-2","part":"R1"})"},
             {"settle_case_links", "{}"},
             {"drop_case_link", R"({"layout":"layout-2","part":"R1"})"},
             {"insert_board_template", R"({"template":"game-controller"})"},
             {"link_board", R"({"file":)" + linked_work::kicad(kicad_board::pocket_arcade()) + "}"},
             {"reload_board", R"({"layout":"layout-7","file":)" + linked_work::kicad(kicad_board::pocket_arcade(9)) + "}"},
             {"copy_linked_board", R"({"layout":"layout-7"})"},
             // The circuit as a breadboard, and a symbol of its schematic elsewhere.
             {"show_as_breadboard", "{}"},
             {"move_symbol", R"({"part":"R1","at":[-400,-400],"turn":1})"},
             {"tidy_schematic", "{}"},
             {"set_symbol_style", R"({"style":"iec"})"}}};
}

} // namespace examples
