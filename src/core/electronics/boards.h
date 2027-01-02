/**
 * @file
 * The milled boards of a project among its parts and features (R-ELEC-011 C2): the part "Board" has a feature `board`, which makes the
 * solid, and a feature `board_component` for each part on it. The commands are in board_commands.cpp.
 * What a proto board has instead, parts in holes, is in proto_commands.cpp and proto_views.cpp, and its wires in wire_commands.cpp.
 */
#pragma once

#include "core/commands.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::electronics {

/** The layout with an ID; null when there is none. */
const Layout *layout_named(const Model &model, std::string_view id);

/** Fills in a new milled board from the arguments of `add_layout`, and gives the project the part that is its body. */
std::optional<Refusal> begin_board(Model &model, Layout &layout, const json::Value &args);

/**
 * After parts or features were deleted: a board whose body is gone goes with its layout, and a part whose body is gone comes off its
 * board. A layout that had no body before, as one of an older file, stays. A part of the circuit that was a part of the model goes too.
 */
void follow_deleted(const Model &before, Model &model);

/** Takes an electronic part off all boards, and the copper and rails of nets that are not in the netlist any longer. */
void forget_part(Model &model, const Netlist &netlist, const std::string &designator);

/** Takes the copper and rails of nets that are not in the netlist off a layout, and their name off its wires; says whether any was there. */
bool forget_nets(Layout &layout, const Netlist &netlist);

/** The same when pins are taken apart: the traces and vias stay where they are, on no net, as the wires do (R-ELEC-014 C4). */
bool loosen_nets(Layout &layout, const Netlist &netlist);

/** Gives the copper, wires and rails of one net on a layout to another; says whether any was there. */
bool rename_net(Layout &layout, const std::string &from, const std::string &into);

/** Gives the copper, wires and rails of one net to another, which it was merged into. */
void merge_copper(Model &model, const std::string &from, const std::string &into);

/** The part of the netlist that goes on a board: the one `args.part` names, or a new one of the library part `args.library`. */
std::variant<std::string, Refusal> part_to_place(Applied &result, const json::Value &args);

/** Fills in a new proto board from the arguments of `add_layout` (R-ELEC-003 C1, C5, C7). */
std::optional<Refusal> begin_proto(const Model &model, Layout &layout, const json::Value &args);

/** The command `add_layout`, which a board template begins with. */
std::variant<Applied, Refusal> add_layout(const Model &before, const json::Value &args);

/** The commands `place_on_board` and `change_trace`, which the previews try on a copy of the model. */
std::variant<Applied, Refusal> place_on_board(const Model &before, const json::Value &args);
std::variant<Applied, Refusal> change_trace(const Model &before, const json::Value &args);

/** The command `set_board_rules`, which a promoted board begins with too. */
std::variant<Applied, Refusal> set_board_rules(const Model &before, const json::Value &args);

/** The commands of a milled board, and those of a proto board. */
std::vector<Command> board_commands();
/** The command that puts what route assist suggests on a board, and the view that suggests it. */
std::vector<Command> route_commands();
std::vector<NamedView> route_views();
std::vector<ApartView> route_apart_views();
/** The commands and views of the jumpers of a milled board (R-ELEC-018). */
std::vector<Command> jumper_commands();
std::vector<NamedView> jumper_views();
std::vector<ApartView> jumper_apart_views();
/** The command that makes a proto board into another board, and the view of what comes of it (R-ELEC-017). */
std::vector<Command> promote_commands();
std::vector<NamedView> promote_views();
std::vector<ApartView> promote_apart_views();

/** Show as breadboard (R-ELEC-045): `show_as_breadboard` and the view `breadboard_plan`. */
std::vector<Command> breadboard_commands();
std::vector<NamedView> breadboard_views();
std::vector<ApartView> breadboard_apart_views();
/** The command that puts a board on the project that is ready to use (R-ELEC-013). */
std::vector<Command> template_commands();
std::vector<Command> proto_commands();
/** The commands of a board that comes from KiCad (R-ELEC-020 to R-ELEC-022). */
std::vector<Command> linked_commands();

/** The view `linked_boards`, which can be read apart. */
std::vector<NamedView> linked_views();
std::vector<ApartView> linked_apart_views();

/** The commands that connect on a proto board: wires, solder bridges, cuts, and taking a connection out of the circuit. */
std::vector<Command> wire_commands();

/** The commands of the wiring list, `connect_wire`, `delete_loose_wire` and `set_wire_length`, and of the pin map with its presets and pasted lists. */
std::vector<Command> wiring_commands();
std::vector<Command> pin_commands();

/** The views `board`, `board_check`, `trace_preview` and `spot_preview`. */
std::vector<NamedView> board_views();
/** Those that can be read apart. */
std::vector<ApartView> board_apart_views();

/** The views `proto_board`, `joined_holes` and `hole_preview`, and that they can be read apart. */
std::vector<NamedView> proto_views();
std::vector<ApartView> proto_apart_views();

/** The views `wiring_list`, `pin_map`, `presets`, `pin_list_preview` and `pin_header`; all but the last can be read apart. */
std::vector<NamedView> wiring_views();
std::vector<ApartView> wiring_apart_views();

/** The commands of the schematic (R-ELEC-046): `move_symbol`, `tidy_schematic` and `set_symbol_style`. */
std::vector<Command> schematic_commands();
/** The view `schematic`, which can be read apart. */
std::vector<NamedView> schematic_views();
std::vector<ApartView> schematic_apart_views();

} // namespace core::electronics
