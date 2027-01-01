/**
 * @file
 * What a layout of the type `milled` keeps beside where its parts sit (M-ELEC-2 F3 to F6, F10): the form of the board, its copper,
 * holes and keep-out areas, and the bit it is milled with. All in mm from the middle of the board, seen from above, x to the
 * right and y up, the bottom side too.
 */
#pragma once

#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/refusal.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::electronics {

/** The most copper, holes and areas on one board, and corners of one of them, that a file may have. */
inline constexpr std::size_t MOST_ON_BOARD = 20000, MOST_CORNERS = 1000;
/** The thickness of a board unless people type another (R-ELEC-008 C1). */
inline constexpr double BOARD_THICKNESS = 1.6;
/** Of a new via: as wide as the hole and ring for a wire link (R-ELEC-018). */
inline constexpr double VIA_DRILL = 0.9, VIA_SIZE = 2;
/** How far a hole stays from an edge and from another hole (R-ELEC-010 C4). */
inline constexpr double HOLE_TO_EDGE = 1, HOLE_TO_HOLE = 0.5;

/** A trace: straight pieces on one side, with one width (R-ELEC-010 C1). */
struct Trace {
    std::string id;  ///< Such as `trace-4`.
    std::string net; ///< The ID of its net.
    bool top = false; ///< On the top copper; else on the bottom.
    double width = 0;
    std::vector<kernel::Point2> points;
    bool locked = true; ///< Drawn by hand: nothing moves it but the member (C2).
    json::Object unknown = {};
};

/** A plated or wired hole that joins the two sides. */
struct Via {
    std::string id;
    std::string net;
    kernel::Point2 at;
    double drill = 0, size = 0; ///< Of the hole and of its ring of copper.
    bool locked = true;
    json::Object unknown = {};
};

/** A wire on the side of the parts that joins two pads of its own (R-ELEC-018); or a 0 Ω resistor in its place. */
struct Jumper {
    std::string id;  ///< Its designator, such as `J1`; of a resistor `R3`.
    std::string net;
    kernel::Point2 from, to;    ///< The middles of its two holes.
    double drill = 0, size = 0; ///< Of each hole and of its ring of copper.
    bool resistor = false;      ///< A 0 Ω resistor is soldered in instead of a wire.
    json::Object unknown = {};
};

/** A mounting hole, without copper. */
struct BoardHole {
    std::string id;
    kernel::Point2 at;
    double diameter = 0;
    json::Object unknown = {};
};

/** An area that stays free of copper on both sides (R-ELEC-008 C8). */
struct KeepOut {
    std::string id;
    std::vector<kernel::Point2> points;
    json::Object unknown = {};
};

/** The bit that the copper is milled with. */
struct Bit {
    bool pointed = true;                 ///< A V-bit; else an end mill.
    double angle = 30, tip = 0.1;        ///< Of a V-bit: the whole angle in degrees, and the width of its flat tip.
    double diameter = 0;                 ///< Of an end mill.
    double depth = 0.1;                  ///< How deep it goes into the copper.
};

struct Linked;

/** What only a milled board has. */
struct Board {
    double corner = 0;       ///< The radius of its corners, when it is a rectangle.
    std::string outline;     ///< The ID of the sketch with its outline; empty for a rectangle.
    int copper = 2;          ///< Copper layers: 1 is the bottom alone.
    double thickness = BOARD_THICKNESS;
    std::vector<Trace> traces;
    std::vector<Via> vias;
    std::vector<Jumper> jumpers;
    std::vector<BoardHole> holes;
    std::vector<KeepOut> keep_outs;
    std::optional<Bit> bit;                 ///< Nothing until one is chosen (R-ELEC-009 C6).
    std::optional<double> width, clearance; ///< Typed by the member; nothing when they come from the bit.
    bool stays_here = false;                ///< The member said "Not now" to KiCad (R-ELEC-013 C4).
    std::shared_ptr<const Linked> link = {}; ///< The file of KiCad it comes from (linked.h); such a board has nothing of its own, and nothing edits it.
    json::Object unknown = {};
};

/** The board as the document writes it: `board` in the schema. */
json::Value to_json(const Board &board);

/** Reads what to_json() gave, which the schema has checked already; everything missing as a new board has it. */
std::variant<Board, Refusal> board_of(const json::Value *value);

/** How many traces, vias, jumpers, holes and areas a board has. */
std::size_t count_on(const Board &board);

/** A point as two numbers, and points as a list of them. */
json::Value point_json(kernel::Point2 point);
json::Value points_json(const std::vector<kernel::Point2> &points);
/** The points of such a list. */
std::vector<kernel::Point2> points_of(const json::Value *value);

} // namespace core::electronics
