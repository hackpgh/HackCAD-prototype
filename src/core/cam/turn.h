/**
 * @file
 * How the blank is turned over between two setups, and the registration pins that bring it back to its place (R-CAM-017, R-CAM-018).
 *
 * A pin stands in the board under the blank and does not move when the blank is turned; its hole is in the blank and does. So a place
 * is counted here from the left front corner of the blank as it lies, which is the same place of the table in every setup: a turn
 * around a centre line of the blank puts the blank back where it was. The words, the picture, the check and the paths all ask turn_between().
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/placement.h"
#include "core/cam/workpiece.h"
#include "core/cutting/pieces.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {

/** What somebody does with the blank between two setups. */
enum class Turn {
    stays,
    over_x, ///< Over, around the line through its middle from left to right: the front edge goes to the back.
    over_y, ///< Over, around the line from front to back: the left edge goes to the right.
    half    ///< Half round on the table; the same side stays up.
};
/** The turn that brings the blank from how it lies with one flip to how it lies with another. */
Turn turn_between(std::string_view from, std::string_view to);
/** Its name in the schema. */
const char *name_of(Turn turn);

/** What a member does before a setup, in one sentence (R-CAM-018 C4); empty before a first setup that is not turned. */
std::string turn_sentence(const Job &job, std::size_t setup);
/** The turn before a setup; that of the first is from how the model is drawn. */
Turn turn_before(const Job &job, std::size_t setup);

/** The blank seen from above in a setup: where its left front corner is from the zero, and its size. */
struct Footprint {
    cutting::Point low;
    double width = 0, height = 0;
};
Footprint footprint_of(const Box &blank, const Zero &zero, std::string_view flip);

/** Where a place of the blank is after a turn, both from its left front corner as it lies. */
cutting::Point turned(cutting::Point place, Turn turn, const Footprint &blank);

/** The least material between a pin hole and the edge of the blank or the part, in mm (R-CAM-017 C2). */
inline constexpr double PIN_WALL = 3;
/** How far a pin hole goes into the board under the blank, in mm (C4). */
inline constexpr double PIN_BELOW = 6;
/** How far a pin may be from its hole, in mm (C5). */
inline constexpr double PIN_OFF = 0.05;
/** How far a cut keeps from a pin, in mm. */
inline constexpr double PIN_CLEAR = 1;
/** The diameter of new pins, in mm: 1/4 in. */
inline constexpr double USUAL_PIN = 6.35;

/** A hole for a pin in one setup, from the zero of that setup. */
struct PinHole {
    cutting::Point at;
    double diameter = 0;
    std::string name = {}; ///< Such as `pin 1`, with its setup when more than one has pins.
};
/** The holes of all pins of a job as they lie in one of its setups, each place once. They are drilled in the first setup. */
std::vector<PinHole> holes_in(const Job &job, std::size_t setup, const Box &blank);
/** The pins that stand in the board during a setup, from its zero; those of the setup before stay when the blank does. */
std::vector<PinHole> standing_pins(const Job &job, std::size_t setup);
/** The name of a pin or a clamp at the start of a sentence. */
std::string first_upper(std::string name);
/** How high a pin that is cut to pin_length_text() stands above the board under a blank, in mm. */
double pin_height(double thickness);

/** New pins for a setup, or in `problem` why there is no room for them. */
struct NewPins {
    std::vector<Pin> pins = {};
    std::string problem = {};
    std::optional<double> margin = {}; ///< The margin that they need, in mm, when that helps.
};
// trace: R-CAM-017.C2, R-CAM-017.C3
/**
 * Puts two pins into the margin, on the line that the blank is turned around. Those of another setup are used again when they fit.
 * @param edges how far each is from the edge of the blank that it is next to; without them they are in the middle of the margin, or
 *              nearer to the edge where the bit of the outline would hit them and there is room for that
 */
NewPins new_pins(const Model &model, const Job &job, std::size_t setup, double diameter, const std::vector<double> &edges = {});

/** Whether the pins of a setup bring the blank to where it has to be. */
struct PinCheck {
    std::string text = {};             ///< `Pin holes line up` or what is wrong; empty where no pins are needed and none are there.
    std::string problem = {};          ///< The same when it is wrong: such a job cannot be posted (C6).
    std::vector<double> off = {};      ///< How far each pin is from its hole, in mm.
    std::vector<std::string> notes = {}; ///< What a member has to know about them: a pin that stands in the part, or is in the way of the outline.
    std::optional<double> margin = {}; ///< The margin that keeps the bit of the outline off the pins, when it does not now.
};
// trace: R-CAM-017.C5, R-CAM-017.C6
/** Only with a body it is known whether a pin stands in the part. */
PinCheck check_pins(const Model &model, const Job &job, std::size_t setup, const Placed &placed, const Workpiece *piece);
/** The margin with which the bit of an outline keeps off a pin, up to the next step that is shown. */
double margin_beside(double diameter, double bit, Units units);
std::string margin_text(double margin, Units units);
/** How long the pins of a blank may be: what stands in the board, and half the blank. */
std::string pin_length_text(double thickness, Units units);
/** The first pin problem of a job with its setup; empty when all are right. */
std::string pin_problem(const Model &model, const Job &job, const Placed &placed);

/** Why pins that somebody typed cannot be there: beside the blank, or with too little material around the hole; empty when they can. */
std::string typed_pins_problem(const Model &model, const Job &job, std::size_t setup, const Placed &placed);

/** Whether the part is somewhere over or under a disc, from the zero of its setup; a part that the kernel cannot tell counts as there. */
bool in_part(const Workpiece &piece, cutting::Point at, double radius);

/** Where a pin is, such as `1/4 in from the left edge`. */
std::string pin_place_text(const Pin &pin, const Footprint &blank, Turn turn, Units units);

/** Keeps the pins at the same place of the blank after its size or the zero changed. */
void carry_pins(Job &job, const Box &before, const Zero &zero_before, const Box &after);

// trace: R-CAM-017.C4, R-CAM-017.C7
/** Puts the drilling of the pin holes first in the first setup, or takes it out when no pins are left. A new one gets `id`; whether it was used. */
bool settle_pin_drilling(Job &job, const std::string &id);
/** Moves the outlines that go through the blank to the end of the last setup, where they are cut. */
void outline_last(const Model &model, Job &job);

/** The place of a setup in its job; that of its count when it is not in it. */
std::size_t place_of(const Job &job, std::string_view setup);

struct Toolpath;
struct Shop;
/** Why the paths of an operation cannot be cut: they come too near to a pin or its hole; empty when they keep off. */
std::string hits_pin(const Shop &shop, const Operation &operation, const Workpiece &piece, const Toolpath &path);
/** Drills the pin holes: `pin_holes`. */
void cut_pin_holes(const Shop &shop, const Operation &operation, const Workpiece &piece, const Bit &bit, Toolpath &result);
/** How deep they go below the top of the blank. */
double pin_hole_depth(const Workpiece &piece);

} // namespace core::cam
