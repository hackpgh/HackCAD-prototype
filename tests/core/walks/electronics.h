// The changes of the module electronics in the random walk: after step 320 a breadboard, two parts, a net, a pin added to it, a
// connection, another value, a part in the holes of the board, a second board that goes again, a part deleted and a milled board
// with all that goes on it, each in the place of a change of a type the walk has made already, so the rest of the walk stays.
// It leaves the changes of the module drawing, which wait as well, in their place.
#pragma once

#include "core/json.h"
#include "core/modules.h"

#include "../examples/library.h"
#include "../kicad/kicad_board.h"
#include "../kicad/linked_text.h"
#include "walk.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace walks {

/** Whether a command type is one of a module whose changes wait for their turn, which another must not take the place of: also a
    sketch, as the one that the module edge_profiles draws once and then counts on. */
inline bool waits(const std::string &type) {
    if (type == "add_sketch")
        return true;
    for (const auto &module : core::modules())
        if (std::string_view(module.name) == "drawing" || std::string_view(module.name) == "electronics")
            for (const auto &command : module.commands)
                if (command.name == type)
                    return true;
    return false;
}

inline Walk electronics() {
    Walk walk{.module = "electronics", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        static const std::array<std::pair<const char *, const char *>, 37> plan{{
            {"add_layout", R"({"type":"stripboard","columns":24,"rows":10})"},
            {"add_electronic_part", R"({"library":"resistor","prefix":"R","value":"10 kΩ","pins":[{"number":"1"},{"number":"2"}]})"},
            {"add_electronic_part", R"({"library":"button","prefix":"S","pins":[{"number":"1"},{"number":"2"}]})"},
            {"add_net", R"({"name":"EARTH","role":"ground","pins":["R1.2"]})"},
            {"add_to_net", nullptr},
            {"connect_pins", R"({"from":"R1.1","to":"S1.1"})"},
            {"set_part_value", R"({"part":"R1","value":"220 Ω"})"},
            {"place_in_holes", R"({"layout":"layout-1","part":"R1","hole":"c4","to_hole":"d8"})"},
            {"add_wire", R"("from":"a1","to":"e3","bends":["a3"])"},
            {"cut_strip", R"("hole":"b5")"},
            {"delete_wire", R"("from":"a1","to":"e3")"},
            {"add_layout", R"({"type":"buspattern","columns":12})"}, // the changes below are of this one
            {"solder_bridge", R"("holes":["a1","a2"])"},
            {"set_rail_net", nullptr},
            {"place_in_holes", R"("part":"R1","hole":"c2","to_hole":"c6")"},
            {"remove_connection", R"("from":"+","to":"R1.2")"},
            {"delete_layout", nullptr},
            {"delete_electronic_part", R"({"part":"S1"})"},
            {"add_layout", R"({"type":"milled","width":80,"height":60})"}, // the changes below are of this layout
            {"place_on_board", R"("part":"R1","x":0,"y":5)"},
            {"add_trace", R"("points":[[-5.08,5],[0,-10]],"via":true,"connect":true)"},
            {"change_trace", R"("trace":"trace-1","width":1.2)"},
            {"lock_traces", R"("traces":["trace-1"],"locked":false)"},
            {"apply_routes", R"("change":{"remove":[],"traces":[],"vias":[],"moved":[{"trace":"trace-1","points":[[-5.08,5],[-4,-4],[0,-10]]}]})"},
            {"add_board_hole", R"("x":30,"y":20,"diameter":3)"},
            {"change_board_hole", R"("hole":"drill-1","diameter":3.2)"},
            {"add_keep_out", R"("points":[[-30,-20],[-20,-20],[-20,-10]])"},
            {"set_board_rules", R"("bit":{"kind":"end","diameter":0.8,"depth":0.1})"},
            {"set_board", R"("corner":5)"},
            {"add_via", nullptr},
            {"delete_board_items", R"("items":["trace-1"])"},
            {"take_off_board", R"("part":"R1")"},
            {"decline_kicad", nullptr},
            {"insert_board_template", R"({"template":"game-controller"})"},
            {"link_board", nullptr},
            {"reload_board", nullptr},
            {"copy_linked_board", nullptr},
        }};
        const auto replaced = *json::parse(chosen)->member("type")->as<std::string>();
        if (*done == plan.size() || step.number <= 320 || !step.types.count(replaced) || waits(replaced))
            return std::nullopt;
        // The board is a part more, after which chance picks other changes: it waits for those that chance brings only
        // once in the walk.
        if (std::string_view(plan[*done].first) == "delete_electronic_part" && (!step.types.count("place_label") || !step.types.count("add_from_sketch")))
            return std::nullopt;
        const auto &[type, args] = plan[(*done)++];
        const auto of_board = [&](const std::string &rest) {
            return commands::make(type, R"({"layout":")" + step.model.layouts.back()->id + "\"," + rest + "}");
        };
        if (std::string_view(type) == "add_via")
            return of_board(R"("x":10,"y":-15,"net":")" + step.model.netlist->nets.back().id + "\"");
        if (std::string_view(type) == "set_rail_net") {
            const auto &nets = step.model.netlist->nets;
            const auto earth = std::ranges::find_if(nets, [](const auto &net) { return net.name == "EARTH"; });
            return of_board(R"("rail":"+","net":")" + earth->id + "\"");
        }
        if (std::string_view(type) == "link_board")
            return commands::make(type, R"({"file":)" + linked_work::kicad(kicad_board::pocket_arcade()) + "}");
        if (std::string_view(type) == "reload_board") {
            auto moved = kicad_board::pocket_arcade();
            moved.part("J1").x += 1;
            return of_board(R"("file":)" + linked_work::kicad(moved));
        }
        if (std::string_view(type) == "delete_layout" || std::string_view(type) == "decline_kicad" || std::string_view(type) == "copy_linked_board")
            return commands::make(type, R"({"layout":")" + step.model.layouts.back()->id + "\"}");
        if (args)
            return *args == '{' ? commands::make(type, args) : of_board(args);
        return commands::make(type, R"({"net":")" + step.model.netlist->nets.back().id + R"(","pin":"S1.2"})");
    });
    // A controller with its pins, wires that are on no board, a preset and a pasted list (R-ELEC-031 to R-ELEC-033). They take the
    // place of changes that nothing later needs, so that they may come early.
    const auto wired = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([wired](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        static const std::array<std::pair<const char *, const char *>, 16> plan{{
            {"add_electronic_part", R"({"library":"arduino-nano","prefix":"U","pins":[{"number":"D2"},{"number":"D3"},{"number":"D4"},{"number":"D5"},{"number":"D6"},{"number":"D7"},{"number":"D8"},{"number":"D9"},{"number":"5V","role":"supply"},{"number":"GND1","role":"ground"}],"ratings":{"logic_voltage":5}})"},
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
            {"add_pin_list", R"({"text":"U1 GND1 -> D1 2 : LAMP_GND"})"},
            {"add_cable", R"({"from":"U1.D2","to":"D1.1","thickness":4,"bend":12})"},
            {"edit_cable", R"({"cable":"cable-1","way":"chain","points":[[10,20,30]]})"},
            {"delete_cable", R"({"cable":"cable-1"})"},
        }};
        static const std::set<std::string> SPARE{"arrange_parameters", "hide_rules", "paste_parameters", "remove_rules", "rename_feature", "rename_part", "set_corners", "set_origin", "set_type", "set_units"};
        const auto replaced = *json::parse(chosen)->member("type")->as<std::string>();
        if (*wired == plan.size() || !step.types.count(replaced) || !SPARE.count(replaced))
            return std::nullopt;
        const auto &[type, args] = plan[(*wired)++];
        return commands::make(type, args);
    });
    // After the plate and the board of below, a battery and what a member confirms of it (R-ELEC-036).
    const auto confirmed = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([confirmed](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        const auto replaced = *json::parse(chosen)->member("type")->as<std::string>();
        if (*confirmed > 1 || !step.types.count("edit_reference_board") || step.model.parts.empty() || !step.types.count(replaced) || waits(replaced))
            return std::nullopt;
        if (*confirmed == 0) {
            ++*confirmed;
            return commands::make("insert_part", examples::inserted("lipo-battery", R"("as":"part")"));
        }
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (const auto id = feature->params.find("part"); feature->type == "library_part" && id != feature->params.end() && id->second.as<std::string>() && *id->second.as<std::string>() == "lipo-battery") {
                    ++*confirmed;
                    return commands::make("confirm_battery", R"({"feature":")" + feature->id + R"(","points":["protected","edges"]})");
                }
        return std::nullopt;
    });
    // A module of the library on a plate, and a board from measurements, each a part more (R-ELEC-024, R-ELEC-025).
    const auto mounted = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([mounted](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        static constexpr std::array<const char *, 4> LATER = {"add_mounting_plate", "edit_mounting_plate", "add_reference_board", "edit_reference_board"};
        const auto replaced = *json::parse(chosen)->member("type")->as<std::string>();
        if (*mounted > LATER.size() || step.number <= 330 || step.model.parts.empty() || !step.types.count(replaced) || waits(replaced))
            return std::nullopt;
        if (*mounted == 0) {
            ++*mounted;
            return commands::make("insert_part", examples::inserted("buck-converter-5v", R"("as":"part")"));
        }
        const std::string type = LATER[*mounted - 1];
        if (type == "add_reference_board") {
            ++*mounted;
            return commands::make(type, R"({"length":50,"width":30,"holes":[{"x":5,"y":5,"diameter":3}]})");
        }
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                const bool is_module = feature->type == "library_part" && !feature->params.contains("into") && part->features.front() == feature;
                if (type == "add_mounting_plate" && is_module) {
                    ++*mounted;
                    return commands::make(type, R"({"modules":[")" + feature->id + "\"]}");
                }
                if (type == "edit_" + feature->type) {
                    ++*mounted;
                    return commands::make(type, R"({"feature":")" + feature->id + R"(","thickness":2.5})");
                }
            }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
