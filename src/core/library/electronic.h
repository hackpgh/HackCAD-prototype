/**
 * @file
 * What a circuit board needs of a library part (R-ELEC-008 C4): its pins and ratings for the netlist, and its footprint on the
 * board, which is not the `footprint` that a part cuts into its host.
 *
 * In a file it is the member `electronic`: `prefix` (such as `R`), `pins` (`number`, `name`, `role`), `ratings` as the netlist
 * keeps them, `pads`, `outline` (the corners of the body seen from above, drawn on the silkscreen), `marks` (lines that show which
 * way round it goes), `holes` (drilled without copper: `at` and `size`), `height` above the board, `travel`, how far
 * the button of a switch goes down before it switches, when its top is over the middle of the frame (R-MOT-010 C6), `ports` (`name`, `at`,
 * `direction` outward, `width`, `height`, `up` for the height of its middle above the seat of the part when it is known, and `card` true
 * for a socket whose card is taken out by hand), `edge` true for a connector whose first port belongs on the edge of a board, and `warm`
 * true for a part that gets warm; `leads` with the `shortest` and `longest` way between the holes of a part whose two leads are bent
 * by hand (R-ELEC-004 C4). `picture` is where the picture of a display is on the part (R-ELEC-038 C1): its `width` and `height`, and how
 * far its middle is to the `right` of and `up` from the middle of the rectangle around the outline, below 0 to the left and down. A part that is wired to the board and not mounted on it, such as a motor, has `offboard` in place of pads and
 * outline: for each `pin` the place `at`, three numbers, where its wire begins. `word` is what a program calls the part, such as `MOTOR`, and
 * `symbol` how a schematic draws it, one of `schematic::is_symbol`, such as `resistor`; a part without one is a box with named pins.
 *
 * A pin may also say what its maker states of it (R-ELEC-032 C1): `can`, a list of the words of ABILITIES, for a pin of a controller;
 * `called`, the number that a program uses for it; `note`, what to know before using it; `reserved`, why nothing may be connected to it;
 * and for a pin of any other part `needs`, the one ability it wants of a controller, and `signal`, its word in a program. `power` is what
 * the pin does with the current that drives a motor, one of the words of POWERS (R-ELEC-035 C1), and `rules` of the part is a list of the
 * words of RULES: what the design check asks of a project that has such a part. A pad has the `pin` it belongs to, `at`, `size` along x and y, `shape` round, oval or rect, and
 * `hole`, two numbers, the same for a round hole and different for a slot; a surface pad has none. All in mm in the frame of the
 * part: seen from the side it is on, x to the right, y up.
 */
#pragma once

#include "core/electronics/netlist.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/refusal.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace library {

/** The most pads, holes, marks or corners that a part may have on a board. */
inline constexpr std::size_t MOST_PADS = 1000;

/** A place of copper to which a pin is soldered. */
struct Pad {
    std::string pin; ///< The number of its pin; several pads may belong to one.
    kernel::Point2 at;
    double width = 0, height = 0;           ///< Along x and y.
    std::string shape = "round";            ///< `round`, `oval` (its ends half circles) or `rect`.
    double hole_width = 0, hole_height = 0; ///< The hole through it, the same for a round one; 0 for a surface pad.
};

/** A round hole without copper, as for a peg. */
struct Bore {
    kernel::Point2 at;
    double size = 0;
};

/** Where something plugs in: the middle of the opening on the outline of the part, and the way out. */
struct Port {
    std::string name;
    kernel::Point2 at, direction{0, -1};
    double width = 0, height = 0; ///< Of the opening.
    std::optional<double> up;     ///< The height of the middle of the opening in the frame of the part; nothing when it is not stated.
    bool card = false;            ///< Whether a card goes into it, which a finger has to reach (R-ELEC-027 C6).
};

/** Where the picture of a display is on it (R-ELEC-038 C1). */
struct Picture {
    double width = 0, height = 0;
    double right = 0, up = 0; ///< Its middle, from the middle of the display.
};

/** A part of a module that has to stay free, such as in front of its antenna. */
struct KeepOut {
    std::string name;
    std::vector<kernel::Point2> outline;
};

/** What the file says of a finished circuit board, a module, as the part to be held (R-LIB-017 C2). */
struct ModuleBoard {
    double thickness = 0;
    double underside = 0;                ///< The height of the lower face of the board in the frame of the part.
    std::string version;                 ///< Such as `v2.0`: the one that was measured.
    std::vector<kernel::Point2> corners; ///< Where corner supports go when it has no holes; empty: the corners of its outline.
    std::vector<KeepOut> keep_out;
};

/** How far apart the holes can be that the two leads of a part reach, in mm. */
struct Leads {
    double shortest = 0, longest = 0;
};

/** What a pin of a controller can do: read, drive, measure a voltage, drive with pulses, wake the program, and the two wires of I²C. */
inline constexpr std::array<std::string_view, 7> ABILITIES = {"in", "out", "analog", "pwm", "interrupt", "sda", "scl"};

/**
 * What a pin does with the current of a motor (R-ELEC-035 C1): it gives it (`source`), takes it for a motor (`motor`), passes it on from
 * there to a motor under the control of a program (`switched`), is one end of the contact of an emergency stop (`contact`), or belongs to
 * a relay: the moving contact (`common`), the one that is closed while the coil has current (`open`), the other one (`closed`), and the
 * two ends from which the coil gets its current (`coil`).
 */
inline constexpr std::array<std::string_view, 8> POWERS = {"source", "motor", "switched", "contact", "common", "open", "closed", "coil"};

/** The rule of an emergency stop: its contact has to break the current of every motor (R-ELEC-035 C1). */
inline constexpr std::string_view BREAKS_MOTOR_POWER = "breaks_motor_power";
/** The rule of a battery: its place and its list of points are checked (R-ELEC-036). */
inline constexpr std::string_view BATTERY = "battery";
inline constexpr std::array<std::string_view, 2> RULES = {BREAKS_MOTOR_POWER, BATTERY};

/** What the maker states of one pin beyond its name (R-ELEC-032 C1); all empty when nothing is known. */
struct PinFacts {
    std::vector<std::string> can; ///< Of ABILITIES; only pins of a controller have any.
    std::string code;             ///< Such as `8` or `A6`: what a program calls it.
    std::string note;             ///< Such as that it is read when the board starts; it may be used.
    std::string reserved;         ///< Why it must stay free, such as that the memory of the board uses it.
    std::string needs;            ///< One of ABILITIES, for a pin that is to be connected to a controller.
    std::string signal;           ///< Such as `IN1`, for names in a program.
    std::string power;            ///< One of POWERS; empty for a pin of which nothing is said.

    bool can_do(std::string_view ability) const { return std::ranges::find(can, ability) != can.end(); }
    /** A digital input that can be no output, as GPIO 34 of an ESP32. */
    bool input_only() const { return can_do("in") && !can_do("out"); }
};

/** Where the wire of a pin begins on a part that is wired to the board, in the frame of the part. */
struct WireEnd {
    std::string pin;
    kernel::Vec3 at;
};

/** What the file says of a part as an electronic one. */
struct Electronic {
    std::string prefix;
    std::vector<core::electronics::Pin> pins;
    core::electronics::Ratings ratings;
    std::vector<Pad> pads;
    std::vector<Bore> holes;
    std::vector<kernel::Point2> outline;
    std::vector<std::vector<kernel::Point2>> marks;
    std::optional<double> height; ///< Nothing when nobody stated it (R-ELEC-011 C4).
    std::optional<double> travel; ///< Of a button, along z from `height` down; nothing when nobody stated it, or for a part without one.
    std::vector<Port> ports;
    bool at_edge = false; ///< A connector: near the edge of a board it turns outward and sits on it (R-ELEC-008 C6).
    bool warm = false;
    bool bare = false; ///< On a board without being connected, as a heat sink; such a part may have neither pins nor pads.
    std::optional<Leads> leads; ///< Nothing for a part whose legs are stiff.
    std::vector<PinFacts> facts; ///< One for each of `pins`, in their order.
    std::vector<WireEnd> offboard; ///< Of a part that is wired to the board (M-ELEC-1 F6), which has no pads then; empty for all others.
    std::string word;              ///< Such as `MOTOR`; empty for a part without one.
    std::string symbol;            ///< In a schematic (R-ELEC-015 C2); empty for a box.
    std::optional<ModuleBoard> board; ///< Of a module; nothing for a single component.
    std::vector<std::string> rules;   ///< Of RULES; empty for most parts.
    std::optional<Picture> picture;   ///< Of a display; nothing for any other part, and for a display of which nobody knows it.

    /** The middle of the picture in the frame of the part, which has one. */
    kernel::Point2 picture_middle() const;

    /** What is known of the pin with a number; null when the part has no such pin. */
    const PinFacts *facts_of(std::string_view number) const;
    /** Whether a program runs on it: its maker states what its pins can do. */
    bool is_controller() const;
    /** Whether the design check has a rule for it, one of RULES. */
    bool has_rule(std::string_view rule) const { return std::ranges::find(rules, rule) != rules.end(); }
};

/** What is wrong with the place of a picture on a display of a width and height; empty when all of it is on the display. */
std::string off_the_display(const Picture &picture, double width, double height);

/** Reads the member `electronic` of a library file; refused with the fault named. */
std::variant<Electronic, core::Refusal> read_electronic(const json::Value &value);

} // namespace library
