/**
 * @file
 * The symbols of the schematic, each round its middle at 0, 0, and the room a part takes with its names.
 *
 * Drawn after IEEE Std 315-1975 (ANSI Y32.2-1975, reaffirmed 1993; DOI 10.1109/IEEESTD.1993.93397), by way of the redrawings by Michel
 * Bakni on Wikimedia Commons, which name clause and page (checked 2026-12-30): resistor 2.1.1.a, resistor with adjustable contact
 * 2.1.3.a, photoconductive transducer 2.1.13 (two arrows towards a resistor, no circle), photoemissive diode 8.5.4.2, momentary
 * contact (57) p. 59, double-throw contact (50) p. 58, ground (75) p. 50. Not confirmed there: the circle with an M for a motor, the bar
 * of a supply, the flag round the name of a net, and the dashed frame of the housing of a potentiometer.
 *
 * The other style is that of IEC 60617, which was not read itself. Its shapes are after the symbol library of KiCad 10.0.9
 * (`Device.kicad_symdir`, gitlab.com/kicad/libraries/kicad-symbols: R, R_Photo, R_Potentiometer, LED) with the numbers that the German
 * Wikipedia lists (`Liste der Schaltzeichen (Elektrik/Elektronik)`): resistor 04-01-01, with sliding contact 04-01-07, photoresistor
 * 05-06-01, light emitting diode 05-03-02; the contacts after `Symbol closing-switch.svg` and `Symbol change-over switch` on Wikimedia
 * Commons (all checked 2027-01-01). Not confirmed: the sign for pushing at a button, the number of the motor, and the second contact
 * of the switch, which is drawn beside the first as in the other style, so that the leads stay where they are.
 */
#pragma once

#include "core/electronics/netlist.h"
#include "core/electronics/schematic.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace core::electronics::schematic {

/** How wide words are, in cells; the letters of East Asia take two. */
int cells(std::string_view text);
/** How wide words of the usual size are, in units. */
int width_of(std::string_view text);

inline constexpr int TEXT_HEIGHT = 12, NUMBER_HEIGHT = 9, NUMBER_WIDTH = 5;
/** What the sign of a ground or a supply takes beside a pin that points to the side, in the way of the sign. */
inline constexpr int BENT_ROOM = 40;

/** A place moved by another, and what is made of places. */
At moved(At one, At by);
Box moved(Box box, At by);
void move(Stroke &stroke, At by);

/** The box round strokes; the first one has a point. */
Box box_of(const std::vector<Stroke> &strokes);

/** A part round 0, 0 in one of its turns. */
struct Shape {
    std::string symbol;
    At at = {};   ///< Where its middle was put.
    int turn = 0; ///< Quarters clockwise.
    Box body, area;
    std::vector<DrawnPin> pins;
    std::vector<Stroke> strokes;
    std::vector<Text> texts;
};

/** What is at a pin: the name and the role of its net, both empty for none. */
struct PinNet {
    std::string name, role;
};

/** The sides of a box that its pins are on, each from top to bottom or from left to right, and what the pins of a controller are for. */
struct BoxSides {
    std::vector<std::size_t> left, right, top, bottom;
    std::vector<std::string> groups = {}; ///< By pin; empty for a part that is no controller.
};

/** The ways to draw a part, the usual one first: a box has one. Both styles take the same room and have the same leads. */
std::vector<Shape> shapes_of(const Part &part, const std::string &symbol, const std::vector<PinNet> &nets, const BoxSides &sides, bool iec);

/** A box with the names of its pins inside, and their numbers outside where these say something else. */
Shape box_shape(const Part &part, const std::vector<PinNet> &nets, const BoxSides &sides);

/** What the symbols and the boxes are made with. */
Stroke line(std::vector<At> points, bool dashed = false);
DrawnPin pin_at(const Pin &pin, At at, Way way);
Text number_text(const DrawnPin &pin);
int up_to_step(int value);
bool is_level(Way way);

/** Puts the designator and the value beside the body, or into `inside`, and works out the room of all. */
void finish(Shape &shape, const Part &part, const std::vector<PinNet> &nets, const Box *inside = nullptr);

/** The room beside a pin for the name of its net, which no line but its own enters. */
Box apron(const DrawnPin &pin, const PinNet &net);

/** The name of a net at a pin, drawn within its apron. */
NetLabel label_at(const DrawnPin &pin, const std::string &designator, const std::string &name, std::string_view role);

/** The name of a net beside the line that leaves a pin, within its apron. */
Text caption_at(const DrawnPin &pin, const std::string &name);

} // namespace core::electronics::schematic
