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
        if (*done == plan.size() || step.number <= 300 || !step.types.count(replaced) || waits(replaced))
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
    // Among the last steps a jumper on a board of its own, and a breadboard made into a milled board (R-ELEC-017, R-ELEC-018). What is
    // next follows from the model, as a step can be given to another change.
    walk.waiting.emplace_back([](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        const auto replaced = *json::parse(chosen)->member("type")->as<std::string>();
        if (step.types.count("promote_board") || step.number <= 500 || !step.model.netlist || step.model.netlist->nets.empty() || !step.types.count(replaced) || waits(replaced))
            return std::nullopt;
        const core::electronics::Layout *board = nullptr, *breadboard = nullptr;
        for (const auto &layout : step.model.layouts) {
            if (layout->type == "milled" && layout->width == 61)
                board = layout.get();
            if (layout->type == "breadboard-half")
                breadboard = layout.get();
        }
        const auto on = [](const core::electronics::Layout &layout, const char *type, const std::string &rest) {
            return commands::make(type, R"({"layout":")" + layout.id + "\"," + rest + "}");
        };
        const auto net = R"("net":")" + step.model.netlist->nets.back().id + "\"";
        const std::string nothing = R"("change":{"remove":[],"traces":[],"vias":[],"moved":[]})";
        if (!board)
            return commands::make("add_layout", R"({"type":"milled","width":61,"height":40})");
        if (!step.types.count("add_jumper"))
            return on(*board, "add_jumper", R"("x":0,"y":0,)" + net);
        if (!step.types.count("make_trace"))
            return on(*board, "make_trace", R"("jumper":")" + board->board.jumpers.back().id + "\"," + nothing);
        if (!step.types.count("make_jumper"))
            return on(*board, "make_jumper", R"("jumper":{"points":[[0,0],[5.08,0]],"drill":0.9,"size":2,)" + net + "}," + nothing);
        if (!step.types.count("change_jumper"))
            return on(*board, "change_jumper", R"("part":"resistor","jumper":")" + board->board.jumpers.back().id + "\"");
        if (!breadboard)
            return commands::make("add_layout", R"({"type":"breadboard-half"})");
        if (breadboard->placements.empty())
            return on(*breadboard, "place_in_holes", R"("library":"resistor","value":"1 kΩ","hole":"b2","to_hole":"b6")");
        return on(*breadboard, "promote_board", R"("type":"milled","copper":1,"side":"top","bit":{"kind":"v","angle":30,"tip":0.1,"depth":0.1},"priority":"jumpers")");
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
    // After the plate, the board and the case of below, a battery and what a member confirms of it (R-ELEC-036).
    const auto confirmed = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([confirmed](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        const auto replaced = *json::parse(chosen)->member("type")->as<std::string>();
        if (*confirmed > 1 || step.number <= 350 || step.model.parts.empty() || !step.types.count(replaced) || waits(replaced))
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
    // A module of the library on a plate, and a board from measurements with a case that gets its port later, each a part more (R-ELEC-024 to R-ELEC-027).
    const auto mounted = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([mounted](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        static constexpr std::array<const char *, 8> LATER = {"add_mounting_plate", "edit_mounting_plate", "add_reference_board", "edit_reference_board", "add_board_enclosure", "edit_board_enclosure", "add_board_cutouts", "edit_board_cutouts"};
        const auto replaced = *json::parse(chosen)->member("type")->as<std::string>();
        if (*mounted > LATER.size() || step.number <= 280 || step.model.parts.empty() || !step.types.count(replaced) || waits(replaced))
            return std::nullopt;
        if (*mounted == 0) {
            ++*mounted;
            return commands::make("insert_part", examples::inserted("buck-converter-5v", R"("as":"part")"));
        }
        const std::string type = LATER[*mounted - 1];
        if (type == "add_reference_board") {
            ++*mounted;
            return commands::make(type, R"({"length":50,"width":30,"holes":[{"x":5,"y":5,"diameter":3}],"ports":[{"name":"USB","edge":"left","distance":15,"width":9,"height":3.5,"above":0}]})");
        }
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                const auto text = [&](const char *field) {
                    const auto found = feature->params.find(field);
                    const auto *value = found == feature->params.end() ? nullptr : found->second.as<std::string>();
                    return value ? *value : std::string();
                };
                const bool is_module = feature->type == "library_part" && !feature->suppressed && !feature->condition && !part->marker && text("part") == "buck-converter-5v" && !feature->params.contains("into") && part->features.front() == feature;
                if (type == "add_mounting_plate" && is_module) {
                    ++*mounted;
                    return commands::make(type, R"({"modules":[")" + feature->id + "\"]}");
                }
                if (type == "add_board_enclosure" && feature->type == "reference_board") {
                    ++*mounted;
                    return commands::make(type, R"({"board":")" + feature->id + R"(","lid":"screws","off":[")" + feature->id + R"(/USB"]})");
                }
                if (type == "add_board_cutouts" && feature->type == "board_enclosure") {
                    ++*mounted;
                    const auto board = *feature->params.at("board").as<std::string>();
                    return commands::make(type, R"({"part":")" + part->id + R"(","body":")" + feature->id + R"(","board":")" + board + R"(","from":"ports"})");
                }
                if (type == "edit_" + feature->type) {
                    ++*mounted;
                    return commands::make(type, R"({"feature":")" + feature->id + "\",\"" + (feature->type == "board_enclosure" ? "wall" : feature->type == "board_cutouts" ? "clearance" : "thickness") + "\":2.5}");
                }
            }
        return std::nullopt;
    });
    // A plate with a round hole over the board of the template, from which the first part takes its place, and then the other way round (R-ELEC-029).
    // What it draws first can lose its place to another walk, so it goes by what is there,
    // and it leaves the steps of tolerance.h alone.
    const auto cased = std::make_shared<int>(0);
    walk.waiting.emplace_back([cased](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        const auto replaced = *json::parse(chosen)->member("type")->as<std::string>();
        if (*cased > 3 || step.number <= 300 || (step.number > 428 && step.number < 435) || !step.types.count(replaced) || waits(replaced))
            return std::nullopt;
        const auto plate = std::ranges::find(step.model.parts, "Front with a hole", [](const auto &part) { return part->name; });
        if (plate == step.model.parts.end())
            return commands::part("Front with a hole");
        const auto &features = (*plate)->features;
        const auto of_plate = R"({"part":")" + (*plate)->id + "\"";
        const auto sketch = [&](const std::string &x, const std::string &radius) {
            return commands::make("add_sketch", of_plate + R"(,"attachment":{"plane":"top","offset":9},"entities":[{"id":"circle-1","kind":"circle","center":[)" + x + R"(,0],"radius":)" + radius +
                                                    R"(}],"constraints":[]})");
        };
        const auto extrude = [&](const std::string &more) { return commands::make("add_extrude", of_plate + R"(,"sketch":")" + features.back()->id + R"(","regions":["circle-1"],"distance":2)" + more + "}"); };
        switch (features.size()) {
        case 0:
            return sketch("0", "150");
        case 1:
            return extrude("");
        case 2:
            return sketch("12", "5");
        case 3:
            return extrude(R"(,"operation":"cut","body":")" + features[1]->id + "\"");
        default:
            break;
        }
        if (!step.types.count("insert_board_template") || step.model.layouts.empty() || step.model.layouts.back()->placements.empty())
            return std::nullopt;
        static constexpr std::array<const char *, 4> LINKS = {"place_from_case", "reverse_case_link", "settle_case_links", "drop_case_link"};
        const std::string type = LINKS[static_cast<std::size_t>((*cased)++)];
        const auto on_board = R"({"layout":")" + step.model.layouts.back()->id + R"(","part":")" + step.model.layouts.back()->placements.front().part + "\"";
        const auto &body = features[1]->id;
        if (type == "place_from_case")
            return commands::make(type, on_board + R"(,"opening":{"feature":")" + body + R"(","path":")" + body + "/region(circle-1)/end+" + features[3]->id + R"(/circle-1/side"}})");
        return commands::make(type, type == "settle_case_links" ? "{}" : on_board + "}");
    });
    // The circuit as a breadboard and the places of its symbols, after all that goes by the last board.
    const auto shown = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([cased, shown](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        static constexpr std::array<const char *, 4> VIEWS = {"show_as_breadboard", "move_symbol", "tidy_schematic", "set_symbol_style"};
        const auto replaced = *json::parse(chosen)->member("type")->as<std::string>();
        if (*cased < 4 || *shown == VIEWS.size() || !step.types.count(replaced) || waits(replaced))
            return std::nullopt;
        const std::string type = VIEWS[(*shown)++];
        if (type == "move_symbol")
            return commands::make(type, R"({"part":")" + step.model.netlist->parts.front().designator + R"(","at":[400,400]})");
        // The template brought a breadboard, which is then drawn again.
        const auto there = std::ranges::find_if(step.model.layouts, [](const auto &layout) { return layout->type.starts_with("breadboard"); });
        if (type == "show_as_breadboard" && there != step.model.layouts.end())
            return commands::make(type, R"({"layout":")" + (*there)->id + "\"}");
        return commands::make(type, type == "set_symbol_style" ? R"({"style":"iec"})" : "{}");
    });
    return walk;
}

} // namespace walks
