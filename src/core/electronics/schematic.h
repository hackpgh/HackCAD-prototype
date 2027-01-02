/**
 * @file
 * The schematic of a circuit (R-ELEC-015, R-ELEC-046, SCR-ELEC-03): symbols, lines, dots and names worked out from the netlist each
 * time it is shown, so that it cannot say anything else than the circuit (A-ELEC-1 K1). Kept are only the places of the symbols, once a
 * member moved one, and the style (schematic_kept.h).
 *
 * All is in whole units, STEP to a step of the grid of 2.54 mm, x to the right and y down, and every choice between equals falls by a
 * fixed order: the same circuit gives the same drawing on every system.
 */
#pragma once

#include "core/electronics/netlist.h"

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace library {
struct Electronic;
}

namespace core::electronics::schematic {

/** Pins, lines and dots are on a grid of this many units; two pins on one side of a box are two steps apart. */
inline constexpr int STEP = 10;
/** The most pins that are drawn; a larger circuit gets a sentence. */
inline constexpr std::size_t MOST_DRAWN_PINS = 100000;
/** Nets of more pins get names in place of lines. */
inline constexpr std::size_t MOST_LINE_PINS = 8;
/** A net gets names when one of its lines would cross others more often than this, */
inline constexpr int MOST_CROSSINGS = 3;
/** or would be longer than half the drawing is wide and than this: in a small drawing a line round a part is easier to read than names. */
inline constexpr int SHORT_LINE = 30 * STEP;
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
/** Whether two areas are so near that there is no room for the lines between them, which takes three steps. */
bool too_close(const Box &a, const Box &b);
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
    std::string kind; ///< `label` of a part, `pin` for its name, `number` of a pin, `mark` in a symbol, `group` over pins of one group, or `net` for the name beside a line.
    bool operator==(const Text &) const = default;
};

struct DrawnPin {
    std::string number, name;
    At at;                 ///< The outer end of its lead.
    Way way = Way::right;  ///< Outward.
    std::string net;       ///< The ID; empty for a pin on none.
    std::string group;     ///< Of a controller: one of `power`, `ground`, `analog`, `digital`, `bus` and `other` (R-ELEC-046 C2); empty for other parts.
    bool bent = false;     ///< To the side, with room for the sign of a supply above it or of a ground below it.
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
    At at;                  ///< Where the middle of its symbol is.
    int turn = 0;           ///< Quarters clockwise.
    std::vector<int> turns; ///< Those it can be drawn in; a box stands one way only, so that its names can be read.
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
    std::string controller; ///< The designator of the part in the middle; empty when none is.
    std::string problem; ///< Why nothing is drawn; empty else.
    bool operator==(const Drawing &) const = default;
};

/** The symbols there are, as a library file names them in `electronic.symbol`. */
bool is_symbol(std::string_view name);

/** Gives what the library knows of a part; null for nothing, and the part is a box. */
using LooksOf = std::function<std::shared_ptr<const library::Electronic>(const Part &)>;

/** The place that a member gave a symbol, and its turn (R-ELEC-046 C4). */
struct Kept {
    At at;
    int turn = 0;
    bool operator==(const Kept &) const = default;
};
/** By designator. */
using Places = std::map<std::string, Kept, std::less<>>;

/** How a circuit is to be drawn. */
struct Wish {
    bool iec = false;     ///< The symbols of IEC 60617 in place of the American ones (R-ELEC-046 C6).
    Places places = {};   ///< They win over the places worked out.
    bool lines = true;    ///< Without them only the symbols get their places.
    bool tidy = false;    ///< Each part after those it is connected to, for a fresh layout; else in the order of the netlist, which keeps the others in place when one is added.
    bool operator==(const Wish &) const = default;
};

/** Draws a circuit; `stop` ends it early with an empty drawing. */
Drawing draw(const Netlist &netlist, const LooksOf &looks_of, const Wish &wish = {}, const std::function<bool()> &stop = {});

} // namespace core::electronics::schematic
