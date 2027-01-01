// What the recipes of finished boards share: their pins, how such a board is drawn, and what holds it (R-ELEC-023, R-LIB-017).
#pragma once

#include "recipes_electronic_parts.h"

#include "core/electronics/standoffs.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace recipes {

/** One hole of a module: the number of its pin, its name, its role and what its maker states of it. */
struct Hole {
    std::string number, name, role;
    Object facts = {};
};

/** The pins and pads of a module with straight rows of holes. */
struct Rows {
    Array pins, pads;

    /** A row from a place on, `step` from hole to hole. */
    void add(const std::vector<Hole> &row, Place from, Place step, double hole, double copper) {
        for (std::size_t i = 0; i < row.size(); ++i) {
            const auto &[number, name, role, facts] = row[i];
            pins.push_back(pin(number, name.empty() ? number : name, role, facts));
            pads.push_back(ring(number, {from[0] + step[0] * static_cast<double>(i), from[1] + step[1] * static_cast<double>(i)}, hole, copper));
        }
    }
};

/** A pin of an ESP32 of any kind: every output goes to every pin through its switch matrix, I²C and light pulses too. */
inline Hole gpio(int number, const std::string &note = {}, bool analog = false) {
    const auto code = std::to_string(number);
    return {"GPIO" + code, {}, "io", can(std::string("in out ") + (analog ? "analog " : "") + "pwm interrupt sda scl", code, note)};
}

inline Hole ground(const std::string &number) { return {number, "GND", "ground"}; }
inline Hole supply(const std::string &number, const std::string &name) { return {number, name, "supply"}; }
/** The supply of the motors of a driver, and an output that passes it on to a motor. */
inline Hole motor_supply(const std::string &number) { return {number, number, "supply", power("motor")}; }
inline Hole motor_output(const std::string &number, const std::string &name = {}) { return {number, name, {}, power("switched")}; }

inline const std::string AT_START = "it is read when the board starts";
inline const std::string USB_USES_IT = "the USB connection uses it for programs and messages";

/** A part that is wired to a board: its pins and where their wires begin. */
struct Lead {
    Hole pin;
    Place3 at;
};

/** The pins of such a part. */
inline Object wired(const std::string &prefix, const std::string &word, const std::vector<Lead> &leads) {
    Array pins, ends;
    for (const auto &[hole, at] : leads) {
        pins.push_back(pin(hole.number, hole.name.empty() ? hole.number : hole.name, hole.role, hole.facts));
        ends.push_back(wire_end(hole.number, at));
    }
    return {{"prefix", text(prefix)}, {"word", text(word)}, {"pins", Value{std::move(pins)}}, {"offboard", Value{std::move(ends)}}};
}

/** A block that stands on a board or hangs under it: its middle, its sizes along x and y, and how high it is. */
struct Block {
    double x = 0, y = 0, width = 0, length = 0, height = 0;
};

/** An opening for a plug: `up` is the height of its middle above the upper face of the board. */
struct Opening {
    std::string name;
    Place at, way;
    double width = 0, height = 0, up = 0;
    bool card = false; ///< A card is pushed in and taken out by hand.
};

/** A finished board: a plate with holes, its middle at the origin, on blocks of plastic when it has rows of pins. */
struct Board {
    std::string name; ///< One that a formula can use.
    double width = 0, length = 0, thickness = 1.6;
    double underside = 0;       ///< How high its lower face is: that of the plastic below it.
    std::vector<Block> below = {};   ///< The plastic of its rows of pins, from 0 to the lower face.
    std::vector<Block> parts = {};   ///< What stands on it; the tallest makes its height.
    std::vector<Place> holes = {};
    double hole = 0;            ///< Their diameter.
    std::string version = {};
    std::vector<Opening> ports = {};
    bool warm = false;
    std::vector<std::pair<std::string, Value>> keep_out = {};
};

/** The blocks of two rows of pins along y, `apart` from each other. */
inline std::vector<Block> two_rows(double apart, double row, double y = 0) { return {{-apart / 2, y, 2.54, row, 2.5}, {apart / 2, y, 2.54, row, 2.5}}; }

/** A piece of a mount, a block from `top` down. */
inline Value held_block(const Block &block, const std::string &top, const std::string &depth) {
    return Value{Object{{"shape", text("slot")}, {"diameter", text(mm(block.width))}, {"length", text(mm(block.length))}, {"top", text(top)}, {"depth", text(depth)},
                        {"x", text(mm(block.x))}, {"y", text(mm(block.y))}}};
}

inline Value held_disc(Place at, const std::string &diameter, const std::string &top, const std::string &depth) {
    return Value{Object{{"shape", text("cylinder")}, {"diameter", text(diameter)}, {"top", text(top)}, {"depth", text(depth)}, {"x", text(mm(at[0]))}, {"y", text(mm(at[1]))}}};
}

/** What holds a board on a face: a standoff under each of its holes, or a support at each corner that reaches under it and around its edges. */
inline Object standoffs(const Board &board) {
    namespace held = core::electronics;
    const auto under = mm(board.underside);
    Array add, cut;
    for (const auto &at : board.holes) {
        const auto fixing = held::fixing_for(board.hole);
        add.push_back(held_disc(at, mm(fixing ? fixing->outside : board.hole + 2), under, "standoff"));
        if (fixing)
            cut.push_back(held_disc(at, "pilot", under, "standoff"));
    }
    if (board.holes.empty()) {
        for (const double y : {-board.length / 2, board.length / 2})
            for (const double x : {-board.width / 2, board.width / 2})
                add.push_back(held_block({x, y, held::SUPPORT, held::SUPPORT}, mm(board.underside + board.thickness), "standoff + " + mm(board.underside + board.thickness)));
        const double room = 2 * held::SUPPORT_GAP;
        cut.push_back(held_block({0, 0, board.width + room, board.length + room}, mm(board.underside + board.thickness), mm(board.thickness)));
        for (const auto &[x, y, width, length, height] : board.below)
            cut.push_back(held_block({x, y, width + room, length + room}, under, under));
    }
    Object mount{{"name", text("Standoffs")}, {"add", Value{std::move(add)}}, {"foot", text(board.holes.empty() ? "0 mm - standoff" : under + " - standoff")}};
    if (!cut.empty())
        mount["cut"] = Value{std::move(cut)};
    return mount;
}

/** The file of a finished board: its body, its holes and ports, and its standoffs. */
inline File module_file(Facts facts, const Board &board) {
    Drawing drawing(board.name);
    const double top = board.underside + board.thickness;
    drawing.block_at(0, 0, board.width, board.length, board.thickness, board.underside > 0 ? Way{.offset = mm(board.underside)} : Way{});
    for (const auto &block : board.below)
        drawing.block_at(block.x, block.y, block.width, block.length, block.height, join());
    double height = top;
    for (const auto &block : board.parts) {
        drawing.block_at(block.x, block.y, block.width, block.length, block.height, join(top));
        height = std::max(height, top + block.height);
    }
    for (const auto &at : board.holes)
        drawing.disc_at(at, mm(board.hole), mm(board.thickness), {.operation = "cut", .offset = board.underside > 0 ? mm(board.underside) : ""});
    drawing.setting("standoff", mm(core::electronics::STANDOFF), true);
    facts.exposed.push_back("standoff");
    facts.settings["standoff"] = Value{Object{{"label", text("Height of the standoffs")}, {"smallest", text("1 mm")}, {"largest", text("60 mm")}}};
    if (const auto fixing = board.holes.empty() ? std::nullopt : core::electronics::fixing_for(board.hole)) {
        drawing.setting("pilot", mm(fixing->pilot), true);
        facts.exposed.push_back("pilot");
        facts.settings["pilot"] = Value{Object{{"label", text("Hole in the standoffs: " + mm(fixing->pilot) + " for an " + fixing->size + " screw, " + mm(fixing->insert) +
                                                              " for its heat-set insert")},
                                               {"smallest", text("0.5 mm")}, {"largest", text(mm(fixing->insert))}}};
    }
    facts.mount = standoffs(board);

    auto &electronic = *facts.electronic;
    Object plate{{"thickness", Value{board.thickness}}, {"underside", Value{board.underside}}, {"version", text(board.version)}};
    if (electronic.count("outline"))
        plate["corners"] = rectangle(board.width, board.length);
    else
        electronic["outline"] = rectangle(board.width, board.length);
    if (!board.keep_out.empty()) {
        Array zones;
        for (const auto &[name, around] : board.keep_out)
            zones.push_back(Value{Object{{"name", text(name)}, {"outline", around}}});
        plate["keepOut"] = Value{std::move(zones)};
    }
    electronic["board"] = Value{std::move(plate)};
    electronic["height"] = Value{height};
    if (board.warm)
        electronic["warm"] = Value{true};
    facts.connectors = axis_and_seat();
    const auto at = [](double x, double y, double z) { return Array{Value{x}, Value{y}, Value{z}}; };
    facts.connectors.push_back(connector("underside", "seat", at(0, 0, board.underside), {0, 0, -1}));
    Array holes, ports;
    for (const auto &hole : board.holes) {
        holes.push_back(bore(hole, board.hole));
        facts.connectors.push_back(connector("hole " + std::to_string(holes.size()), "axis", at(hole[0], hole[1], board.underside), {0, 0, -1}));
    }
    for (const auto &[name, place, way, width, high, up, card] : board.ports) {
        auto one = port(name, place, way, width, high);
        std::get<Object>(one.content)["up"] = Value{top + up};
        if (card)
            std::get<Object>(one.content)["card"] = Value{true};
        ports.push_back(std::move(one));
        facts.connectors.push_back(connector(name, "axis", at(place[0], place[1], top + up), {way[0], way[1], 0}));
    }
    if (!holes.empty())
        electronic["holes"] = Value{std::move(holes)};
    if (!ports.empty())
        electronic["ports"] = Value{std::move(ports)};
    return file(facts, drawing);
}

} // namespace recipes
