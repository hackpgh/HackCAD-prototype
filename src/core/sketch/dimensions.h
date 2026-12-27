/**
 * @file
 * The dimensions of a sketch: where each of them measures, so that it can be drawn like one on a drawing, and what a member
 * gets who points at some items with the Dimension tool (R-SKT-028 to R-SKT-030).
 */
#pragma once

#include "core/sketch/curves.h"
#include "core/sketch/sketch.h"

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {

/** Where a dimension measures. */
struct Measure {
    enum class Form { straight, radius, diameter, angle, arc };
    Form form = Form::straight;
    Vec from, to;       ///< Straight: the two places.
    Vec way;            ///< Straight: along its line, of length 1. It is level or points up, so that a label keeps its side.
    Vec middle;         ///< Otherwise: the centre, or the corner of an angle.
    double radius = 0;  ///< Of a circle or arc.
    double start = 0, sweep = full_turn; ///< Of an arc or angle: from where it runs, counter-clockwise, and how far.
    /** Of an angle: from where to where its two lines are drawn, as distances from the corner along each side. */
    std::vector<std::pair<double, double>> sides;

    /** The place from which its label is counted. */
    Vec base() const { return form == Form::straight ? (from + to) * 0.5 : middle; }
    /** Where a label stands whose place is kept as Constraint::label. */
    Vec place(const std::array<double, 2> &label) const;
    /** What to keep as Constraint::label for a place. */
    std::array<double, 2> label(Vec place) const;
};

/** Where a dimension measures; nothing for a rule without a size and for one whose items are gone. */
std::optional<Measure> measure_of(const Sketch &sketch, const Constraint &rule);

/**
 * The four angles at two lines, as rules without an ID and counter-clockwise; none when the lines are parallel (R-SKT-029 C1).
 * The lines are counted from where they meet, or would meet if they went on.
 */
std::vector<Constraint> angles(const Sketch &sketch, const Ref &first, const Ref &second);

/** The other values that the angle of a dimension could have; each of them once. */
std::vector<Constraint> other_angles(const Sketch &sketch, const Constraint &rule);

/** What a member has pointed at. */
struct Picked {
    Ref item;
    bool edge = false; ///< The edge itself, and not the centre line of the slot that it is part of (R-SKT-030 C3).
};

/** A pointing with the Dimension tool. */
struct Pointing {
    std::vector<Picked> picks;
    Vec at;                ///< Where the pointer is.
    bool other = false;    ///< The radius of a circle, or the diameter of an arc (R-SKT-028 C4).
    std::string want = {}; ///< `angle` or `arc_length` when that was asked for (R-SKT-028 C3), `station` of a turned part.
    bool origin = false;   ///< The sketch's origin is one of the picks (R-SKT-056 C6).
    Vec face = {};         ///< The width and height of the face that it lies on; 0 without one.
    std::string turning = {}; ///< The centre line of a turning sketch, to which a point has a diameter (R-WOOD-013 C2).
};

/** An item of a new dimension. */
struct Item {
    Ref ref;
    bool centre = false; ///< The reference is to the centre line of the slot that the named side is part of.

    bool operator==(const Item &) const = default;
};

/** What the tool would add. */
struct Offer {
    std::vector<Item> items;
    Constraint rule;               ///< Without an ID, for `sketch`; its value is the present size, and its label stands at the pointer.
    std::vector<Constraint> turns; ///< All four angles, the rule among them.
    Sketch sketch;                 ///< With the centre lines that it needs.
    std::vector<std::string> middles; ///< The centre lines that it measures to.
};

/** What the picks give, or what to pick, as the key of a sentence in words.h. */
std::variant<Offer, std::string> offered(const Sketch &sketch, const Pointing &pointing);

/**
 * The dimension that the sketch has already of the kind of a rule, on the same items in either order: the same type, a radius for
 * a diameter and the other way round, and an angle between the same two lines whichever of the four (R-SKT-049 C1). None when
 * there is no such one.
 */
const Constraint *sized_already(const Sketch &sketch, const Constraint &rule);

/** A slot: two long sides and what closes them. */
struct Slot {
    Vec from, to;                     ///< The ends of its centre line.
    std::array<std::string, 2> sides; ///< The long ones.
    std::array<Ref, 2> ends;          ///< What its centre line ends on: the centres of two arcs, or the two short sides.
};

/**
 * The slot that an entity is part of: one with round ends, or a rectangle that reaches from one edge of its face to the
 * opposite one (R-SKT-030 C2). The face lies around the origin of the sketch.
 */
std::optional<Slot> slot_of(const Sketch &sketch, const std::string &entity, Vec face);

/**
 * The line in the middle between a straight side of a slot or rectangle and the side across from it; drawn as a construction
 * line when the sketch has none. Empty when the entity is no such side.
 */
std::string add_middle(Sketch &sketch, const std::string &side);

/** The items as references, with the centre lines that they name; nothing when there is no such centre line. */
std::optional<std::vector<Ref>> with_middles(Sketch &sketch, const std::vector<Item> &items);

} // namespace sketch
