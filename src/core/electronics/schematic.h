/**
 * @file
 * The schematic of a circuit (R-ELEC-015, SCR-ELEC-03): symbols, lines, dots and names worked out from the netlist alone each time it
 * is shown, and kept nowhere, so that it cannot say anything else than the circuit (A-ELEC-1 K1).
 *
 * All is in whole units, STEP to a step of the grid, x to the right and y down, and every choice between equals falls by a fixed
 * order: the same circuit gives the same drawing on every system. The place of a part follows from the parts before it alone, so that
 * a part that is added moves none.
 */
#pragma once

#include "core/electronics/netlist.h"

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace core::electronics::schematic {

/** Pins, lines and dots are on a grid of this many units; two pins on one side of a box are two steps apart. */
inline constexpr int STEP = 10;
/** The most pins that are drawn; a larger circuit gets a sentence. */
inline constexpr std::size_t MOST_DRAWN_PINS = 100000;
/** Nets of more pins get names in place of lines. */
inline constexpr std::size_t MOST_LINE_PINS = 8;
/** Parts after this many are put in rows, and nets are names only: a drawing nobody reads at a glance, but every pin is there. */
inline constexpr std::size_t MOST_ARRANGED = 500;

struct At {
    int x = 0, y = 0;
    bool operator==(const At &) const = default;
};

/** Its edges belong to it. */
struct Box {
    int left = 0, top = 0, right = 0, bottom = 0;
    bool operator==(const Box &) const = default;
};
/** Whether two boxes share more than an edge. */
bool overlap(const Box &a, const Box &b);
/** The box round both. */
Box around(const Box &a, const Box &b);

enum class Way { right, down, left, up };
/** One unit in a direction. */
At along(Way way);

/** Something drawn: a line through points, a filled area, or a circle round its only point. */
struct Stroke {
    enum class Kind { line, area, circle } kind = Kind::line;
    std::vector<At> points;
    int radius = 0;
    bool dashed = false;
    bool operator==(const Stroke &) const = default;
};

/** Words, which the window fits into the box. */
struct Text {
    std::string text;
    Box box;
    std::string kind; ///< `label` of a part, `pin` for its name, `number` of a pin, `mark` in a symbol, or `net` for the name beside a line.
    bool operator==(const Text &) const = default;
};

struct DrawnPin {
    std::string number, name;
    At at;                 ///< The outer end of its lead.
    Way way = Way::right;  ///< Outward.
    std::string net;       ///< The ID; empty for a pin on none.
    bool operator==(const DrawnPin &) const = default;
};

struct DrawnPart {
    std::string designator, value, library;
    std::string symbol; ///< One of SYMBOLS, or `box`.
    Box body;           ///< What no line goes through.
    Box area;           ///< The body with its leads, its texts and the room beside its pins; the areas of two parts never meet.
    std::vector<DrawnPin> pins;
    std::vector<Stroke> strokes;
    std::vector<Text> texts;
    bool operator==(const DrawnPart &) const = default;
};

/** The name of a net at one of its pins, in place of a line. */
struct NetLabel {
    std::string pin;     ///< As `<designator>.<number>`; empty for a net without pins.
    At at;               ///< The end of the lead it is on.
    Way way = Way::right;
    std::string style;   ///< `flag`, `supply` (a bar on top), `ground` (three bars) or `loose` (a net without pins).
    std::string text;
    Box box;             ///< Of the text.
    std::vector<Stroke> strokes;
    bool operator==(const NetLabel &) const = default;
};

/** A net, by lines or by names. */
struct DrawnNet {
    std::string id, shown, role;
    bool by_lines = false;
    std::vector<Stroke> lines; ///< Straight and level or upright, each as long as it goes.
    std::vector<At> dots;      ///< Where three ends meet; lines that cross without one are not joined.
    std::vector<NetLabel> labels;
    std::vector<Text> captions; ///< The given name of a net drawn by lines, once.
    bool operator==(const DrawnNet &) const = default;
};

struct Drawing {
    std::vector<DrawnPart> parts; ///< In the order of the netlist.
    std::vector<DrawnNet> nets;   ///< Likewise.
    std::vector<std::string> order; ///< The designators as one reads: from top to bottom, and in a row from left to right.
    Box bounds;
    std::string problem; ///< Why nothing is drawn; empty else.
    bool operator==(const Drawing &) const = default;
};

/** The symbols there are, as a library file names them in `electronic.symbol`. */
bool is_symbol(std::string_view name);

/** Gives the symbol that the library names for a part; empty for a box. */
using SymbolOf = std::function<std::string(const Part &)>;

/** Draws a circuit; `stop` ends it early with an empty drawing. */
Drawing draw(const Netlist &netlist, const SymbolOf &symbol_of, const std::function<bool()> &stop = {});

} // namespace core::electronics::schematic
