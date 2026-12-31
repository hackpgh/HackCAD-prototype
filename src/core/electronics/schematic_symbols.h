/**
 * @file
 * The symbols of the schematic, each round its middle at 0, 0, and the room a part takes with its names.
 *
 * Drawn after IEEE Std 315-1975 (ANSI Y32.2-1975, reaffirmed 1993; DOI 10.1109/IEEESTD.1993.93397), by way of the redrawings by Michel
 * Bakni on Wikimedia Commons, which name clause and page (checked 2026-12-30): resistor 2.1.1.a, resistor with adjustable contact
 * 2.1.3.a, photoconductive transducer 2.1.13 (two arrows towards a resistor, no circle), photoemissive diode 8.5.4.2, momentary
 * contact (57) p. 59, double-throw contact (50) p. 58, ground (75) p. 50. Not confirmed there: the circle with an M for a motor, the bar
 * of a supply, the flag round the name of a net, and the dashed frame of the housing of a potentiometer.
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

/** A place moved by another, and what is made of places. */
At moved(At one, At by);
Box moved(Box box, At by);
void move(Stroke &stroke, At by);

/** The box round strokes; the first one has a point. */
Box box_of(const std::vector<Stroke> &strokes);

/** A part round 0, 0 in one of its turns. */
struct Shape {
    std::string symbol;
    int turn = 0; ///< Quarters clockwise.
    Box body, area;
    std::vector<DrawnPin> pins;
    std::vector<Stroke> strokes;
    std::vector<Text> texts;
};

/** The ways to draw a part, the usual one first: a box has one. `names` has what is shown for the net of each pin, empty for none. */
std::vector<Shape> shapes_of(const Part &part, const std::string &symbol, const std::vector<std::string> &names);

/** The room beside a pin for the name of its net, which no line but its own enters. */
Box apron(const DrawnPin &pin, std::string_view name);

/** The name of a net at a pin, drawn within its apron. */
NetLabel label_at(const DrawnPin &pin, const std::string &designator, const std::string &name, std::string_view role);

/** The name of a net beside the line that leaves a pin, within its apron. */
Text caption_at(const DrawnPin &pin, const std::string &name);

} // namespace core::electronics::schematic
