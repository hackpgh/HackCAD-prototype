/**
 * @file
 * The half profile of a turned part (R-WOOD-013): what is wrong with it, and where its diameters are. The sketch lies on a plane
 * through the axis of a square blank, whose top end is at 0,0; the axis runs down from there along the centre line, so that a
 * distance from the top is -y and a radius is the distance from x = 0. Nothing here changes a model.
 */
#pragma once

#include "core/sketch/curves.h"
#include "core/sketch/sketch.h"
#include "core/units.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace turning {

/** The entity that is the centre line of every turning sketch. */
inline constexpr const char *CENTRE_LINE = "line-1";

/** The centre line for a blank of a length: from its top end down, and never moved by what is drawn. */
sketch::Entity centre_line(double length);

/** Whether a sketch has its centre line still. */
bool has_centre_line(const sketch::Sketch &sketch);

/** Something that keeps a profile from being turned (R-WOOD-013 C6). */
struct Fault {
    /** `open`, `thick`, `crossing`, `curve`, `gap` or `square`. */
    std::string kind;
    std::string says;
    std::vector<std::string> entities = {}; ///< What is marked.
    std::vector<std::string> rules = {};    ///< The dimensions that are marked.
    std::vector<sketch::Vec> at = {};       ///< Of an open outline, its loose ends.
};

/** The blank that a profile is for. */
struct Room {
    double side = 0, length = 0; ///< In mm.
    core::Units units = core::Units::inch_fractions;
};

/** What is wrong with a profile, worst first; `square` is the station above which the blank stays square, nothing for none. */
std::vector<Fault> faults(const sketch::Sketch &sketch, const Room &room, std::optional<double> square);

/** A diameter of a turned part and how far from its top end it is, in mm. */
struct Station {
    double from_top = 0, diameter = 0;
};

/** The stations of a profile from the top down: where it has a diameter dimension, else its corners. Two in one place count once. */
std::vector<Station> stations(const sketch::Sketch &sketch);

/** The entities of the outline: all that is drawn, without the centre line, points and construction geometry. */
std::vector<const sketch::Entity *> outline(const sketch::Sketch &sketch);

/** The least and the greatest x of a curve. */
std::pair<double, double> reach(const sketch::Curve &curve);

} // namespace turning
