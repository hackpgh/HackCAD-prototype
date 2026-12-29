/**
 * @file
 * A sketch as the document keeps it: entities with permanent IDs and the constraints between them (M-SKT-1, R-SKT-001).
 * Plain data, without the solver; `solver.h` solves it.
 */
#pragma once

#include "core/json.h"

#include <array>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace naming {
struct Fingerprint;
}
namespace kernel {
struct Profile;
}

namespace sketch {

/** The sorts of entity. */
enum class Kind { point, line, circle, arc, ellipse, spline };

/**
 * How many numbers an entity of a kind has, in this order: a point x, y; a line x1, y1, x2, y2; a circle centre x, y and
 * radius; an arc centre x, y, radius, start and end angle, counter-clockwise from start to end; an ellipse centre x, y,
 * one focus x, y and the minor radius. A spline has none: it goes through points that are entities of their own. Lengths in
 * mm, angles in radians.
 */
std::size_t size_of(Kind kind);

/** `point`, `line`, `circle`, `arc`, `ellipse` or `spline`. */
const char *name_of(Kind kind);

/** The edge of a body that a projected entity follows (R-SKT-026 C3). Holds no number of the kernel and no coordinate. */
struct Source {
    std::string feature; ///< The ID of the step that made the body, such as `extrude-1`.
    std::string path;    ///< The names of the two faces that meet in the edge, sorted and joined with `+` (R-HIST-004 C5).
    bool hole = false;   ///< Whether it is the edge of a hole, which has a name of its own.
    bool lost = false;   ///< Nothing has that name now; the entity stays where it was (R-SKT-027 C1).
    /** What the part is called. Files have it only of a lost source, whose part may be gone; otherwise who reads a sketch of a
     * model fills it in. */
    std::string part = {};
    /** What the edge looked like when it was there last, for finding it again (R-HIST-005 C1); null when nobody noted it. */
    std::shared_ptr<const naming::Fingerprint> seen = {};
    /** The ID of the named feature that put it there with all its edges (R-SKT-037 C5); empty when it was clicked. */
    std::string named = {};

    /** Whether both mean the same edge. Two pieces of a divided one have one path and are told apart by what is around them. */
    bool same(const Source &other) const;
};

/** Which shape of another sketch a line of a reference overlay shows (R-SKT-041). */
struct Overlaid {
    std::string overlay;       ///< The ID of the Overlay in this sketch that it belongs to.
    std::string entity;        ///< The ID of the shape in the other sketch; `arc-3.1` for a point that only the view of it needs.
    bool construction = false; ///< Whether it only helps to draw there; a copy of it does too.
    bool lost = false;         ///< The other sketch has no such shape any more; it stays for the rules on it.
};

/** Which copy of a pattern an entity is (R-SKT-014). Its numbers are its original's, put in its place: no rule and no drag moves it. */
struct Copied {
    std::string pattern;             ///< The ID of the Pattern.
    std::string of;                  ///< The ID of the original.
    std::array<int, 2> place = {0, 0}; ///< How many steps in the first and in the second direction, or around the centre. 0, 0 is the original.
};

/** One piece of geometry. */
struct Entity {
    std::string id; ///< Given once and never changed, such as `line-3`.
    Kind kind = Kind::point;
    std::vector<double> numbers; ///< As size_of() says.
    bool construction = false;   ///< Helps to draw, but makes no edge.
    bool reference = false;      ///< Projected from elsewhere: it is never moved, and has no freedom.
    /** Of a spline: the IDs of its points in their order; the first one again at the end when it is closed (R-SKT-012). */
    std::vector<std::string> through = {};
    /** Of reference geometry, what it follows. The points of a projected spline have none: the spline has it. */
    std::optional<Source> source = {};
    /** Of a line of a reference overlay, what it shows. It is reference and construction geometry too: fixed, and in no region. */
    std::optional<Overlaid> overlay = {};
    /** Of a copy in a pattern, which one. */
    std::optional<Copied> copied = {};

    /** Whether the solver leaves it where it is: it follows something else. */
    bool fixed() const { return reference || copied; }
};

/** Which part of an entity a constraint or a drag means. */
enum class Spot { whole, start, end, center };

/** `start`, `end` or `center`; empty for the whole entity. */
const char *name_of(Spot spot);

/** An entity, or one of its points. */
struct Ref {
    std::string entity;
    Spot spot = Spot::whole;

    bool operator==(const Ref &) const = default;
};

/**
 * A rule. Types: `coincident`, `horizontal`, `vertical`, `parallel`, `perpendicular`, `tangent`, `equal`, `symmetric`,
 * `midpoint`, `concentric`, `collinear`, `on`, `lock`, and with a value `length`, `horizontal_distance`,
 * `vertical_distance`, `distance`, `radius`, `diameter`, `angle`, `arc_length`, `overall_length`, `major_diameter` and
 * `minor_diameter`, and `offset`. The distances along an axis are signed: the second point less the first, or the end of a line less
 * its start; of one point alone they are its place from the sketch's origin. An angle is from the first line to the second,
 * counter-clockwise; of one line, of an ellipse's long axis, or from one point to another it is from the x axis. `symmetric` is about its line, or else
 * about the last of its three points. `overall_length` is from the far side of one arc to that of the other, the length
 * of a slot; the two diameters are the full axes of an ellipse. `symmetric` also takes two circles, two arcs or two ellipses
 * and the line. `offset` names pairs of a line, circle or arc and its copy, at the value's distance (R-SKT-013):
 * above 0 outside, below 0 inside. The order in a pair says which side that is: with a value above 0 the second one is on the
 * left of the first, which runs the same way, or it is the larger circle or arc. It also names ends of them in the same order,
 * which stay beside each other: those that no corner holds. `turning_diameter` is of a point and the centre line of a turned
 * part: twice the distance between them (R-WOOD-013).
 */
struct Constraint {
    std::string id;
    std::string type;
    std::vector<Ref> refs;
    std::optional<double> value; ///< Of the types with a value.
    std::vector<double> locked;  ///< Of `lock`: the numbers of what it holds, as they were when it was locked.
    bool driving = true;         ///< False for a dimension that only measures.
    bool hidden = false;         ///< Whether its mark is hidden; the rule holds all the same (R-SKT-018 C5).
    /** Of the rules that Lock position added in one action: the ID of the first. They are one rule to a member (R-SKT-022 C6). */
    std::string position = {};
    /**
     * Of an `angle` at one or two lines: which of them are taken from their end to their start, 1 for the first, 2 for the second
     * and 3 for both. This is what tells the four angles at two lines apart (R-SKT-029).
     */
    int turned = 0;
    /**
     * Of a dimension: where its label stands, in mm from the middle of what it measures; of a circle or arc from the centre, and
     * of an angle from its corner. A straight dimension has it along its line and across that, so that the label goes with it.
     * Without one, whoever draws it finds a place.
     */
    std::optional<std::array<double, 2>> label = {};
    /**
     * Of a distance of one item alone and of the locks of Lock position: the place on the plane from which it counts, which is the
     * sketch's origin when the rule was made. It stays with the rule for life (R-SKT-056 C6). Without one it is the plane's 0,0.
     */
    std::optional<std::array<double, 2>> from = {};
};

/** What a corner of a closed shape is made into (R-SKT-034 C2): Sharp is the same as nothing. */
enum class Finish { round, chamfer, sharp };

/** One corner of a shape that the Corners panel set (R-SKT-034). */
struct Corner {
    std::string point; ///< The construction point where the sides would meet, which dimensions measure to (C8).
    Ref in, out;       ///< The ends of the two lines at the corner, the line before it and the one after it.
    std::string piece = {}; ///< The arc of a round corner or the line of a chamfer; none of a sharp one.
    std::string help = {};  ///< Of a chamfer: the construction arc about the point that holds its distance.
    std::string group = {}; ///< The letter of its group.
};

/** A group of corners that have one finish and one size (R-SKT-034 C1). */
struct CornerGroup {
    std::string letter;
    Finish finish = Finish::sharp;
    double size = 0;               ///< The radius or the chamfer distance asked for, in mm; also kept while Sharp.
    std::string rule = {};         ///< The ID of the dimension that holds it, kept while the group exists.
    std::optional<double> largest = {}; ///< When a later change left too little room: the largest that fits, which the corners have now (R-SKT-036 C5).
};

/** The corners of one closed shape, clockwise from the top left one, and their groups. */
struct Corners {
    std::vector<Corner> corners;
    std::vector<CornerGroup> groups;
};

/**
 * A polygon that the Polygon tool drew (R-SKT-052 C1): its construction circle, whose centre is the polygon's, and its lines in
 * order, the first one from the first corner.
 */
struct Polygon {
    std::string circle;
    std::vector<std::string> sides;
};

/** What library part a reference shows, and how it was made, so that it needs no library any more (R-LIB-019 C6). */
struct OverlaidPart {
    std::string part, version, size;
    std::map<std::string, std::string, std::less<>> settings = {}; ///< The ones that differ from the size, as what they came to.
    std::string side;                                              ///< `top`, `front` or `side`.
    bool inner = false;                                            ///< With the edges inside its outline.
};

/**
 * Another sketch shown in this one, to line up with (R-SKT-041). It lies where that sketch lies in the project, seen square to the
 * plane of this one; from there it is mirrored left to right and turned about the centre of its outline, and then moved. It may
 * show the shape of a library part instead (R-LIB-019 C5): that has its middle at 0,0, is turned about it, and follows nothing.
 */
struct Overlay {
    std::string id;
    std::string sketch;                   ///< The ID of the other sketch; empty when it shows a library part.
    int turns = 0;                        ///< Quarter turns anticlockwise, 0 to 3.
    bool mirrored = false;                ///< Left to right, before it is turned.
    std::array<double, 2> shift = {0, 0}; ///< In mm.
    bool hidden = false;                  ///< Not drawn and not snapped to; the rules on it hold all the same.
    bool lost = false;                    ///< The other sketch is gone; the lines stay where they were.
    bool flipped = false;                 ///< Whether it is seen the other way round, so that its arcs run from their end to their start.
    std::vector<std::string> taken = {};  ///< The shapes that were copied into this sketch one by one, which it shows no more.
    std::optional<OverlaidPart> part = {}; ///< The library part that it shows.
    /**
     * What the other sketch is called. Files have it only when that sketch is gone or there is none, as for a library part;
     * otherwise who reads a sketch of a model fills it in.
     */
    std::string name = {};
};

/**
 * A line of text, which is one thing to rules and to a member (R-SKT-042 C3): a construction line that starts at its anchor, on the
 * line that letters stand on, runs the way the text does, and is as long as a capital letter is high.
 */
struct Text {
    std::string line;                ///< The ID of that line. A text whose line is gone is gone with it.
    std::string words, font;
    std::string align;               ///< `left`, `centre` or `right`: which part of the text lies at its anchor.
    std::vector<std::string> missing = {}; ///< The characters that the font does not have (C8).
    /** Its closed outlines, for a capital letter of height 1 and the anchor at 0,0. Never null. Copies share them. */
    std::shared_ptr<const std::vector<kernel::Profile>> shapes = {};
};

/** One direction of a pattern. */
struct Steps {
    std::string line = {};  ///< The ID of the line that it runs along, from its start to its end; empty when only the angle says it.
    double angle = 0;       ///< From the x axis, anticlockwise, in degrees; that of the line when there is one, as it was last.
    int count = 1;          ///< The original included.
    double spacing = 0;     ///< From one to the next, in mm; below 0 it runs the other way.
};

/** Shapes that are repeated along one or two directions, or around a centre (R-SKT-014 C2, C3). Its copies are entities with Copied. */
struct Pattern {
    std::string id;
    bool circular = false;
    std::vector<std::string> originals; ///< The points of a spline among them too.
    Steps first = {};                   ///< Of a circular pattern only its count.
    Steps second = {};                  ///< With a count of 1 there is none.
    Ref centre = {};                    ///< The point it goes around; without one it is `about`.
    std::array<double, 2> about = {0, 0}; ///< Where the centre is, as it was last.
    bool clockwise = false;             ///< Which way it goes around: that of a sketch that was mirrored.
    double total = 360;                 ///< In degrees; 360 spaces the copies evenly around, less puts the last one at its end.
    std::vector<std::array<int, 2>> out = {}; ///< The places without a copy: broken out or removed.
};

/** Entities and constraints. */
struct Sketch {
    std::vector<Entity> entities;
    std::vector<Constraint> constraints;
    /** The highest numbers that were given to an entity and to a constraint, also to ones that are gone since. */
    long last_entity = 0, last_rule = 0;
    /** The shapes whose corners are set in groups. */
    std::vector<Corners> corners = {};
    /** The polygons that keep their number of sides. One whose entities are gone is no polygon any more. */
    std::vector<Polygon> polygons = {};
    /** The point that the member set as the origin, in mm in the plane's axes; without one it is the plane's 0,0 (R-SKT-056). */
    std::optional<std::array<double, 2>> origin = {};
    /** The other sketches that are shown in it. */
    std::vector<Overlay> overlays = {};
    /** The highest number that was given to an overlay, also to one that is gone since. */
    long last_overlay = 0;
    /** The lines of text. */
    std::vector<Text> texts = {};
    /** The patterns. */
    std::vector<Pattern> patterns = {};
    /** The highest number that was given to a pattern, also to one that is gone since. */
    long last_pattern = 0;

    /** The entity with an ID; null when there is none. */
    const Entity *find(std::string_view id) const;
};

/** The text whose line an entity is; null when it is none. */
const Text *text_at(const Sketch &sketch, std::string_view line);

/** Whether an entity belongs to a reference overlay that is hidden, so that nothing may snap to it (R-SKT-041 C8). */
bool is_hidden(const Sketch &sketch, const Entity &entity);

/** The names of all constraint types. */
std::vector<std::string_view> rule_types();

/** Where the sketch counts from: its own origin, or the plane's 0,0 (R-SKT-056). */
std::array<double, 2> origin_of(const Sketch &sketch);

/** Where a rule of one item counts from. */
std::array<double, 2> base_of(const Constraint &rule);

/** Whether a rule is a distance of one item from the origin: of a point, or of a line across it. */
bool is_from_origin(const Sketch &sketch, const Constraint &rule);

/** Makes a new rule count from the sketch's origin, when it is one that does. */
void count_from_origin(const Sketch &sketch, Constraint &rule);

/** What a reference stands for, as the constraint types accept it. */
enum class Shape { point, line, circle, arc, ellipse, spline };

/** What a reference stands for; nothing when it names no entity, or a spot that the entity does not have. */
std::optional<Shape> shape_of(const Sketch &sketch, const Ref &ref);

/** Where a point is; nothing when the reference is no point. */
std::optional<std::array<double, 2>> position(const Sketch &sketch, const Ref &ref);

/** The numbers that a lock of a reference holds; nothing when the reference names nothing. */
std::optional<std::vector<double>> lockable(const Sketch &sketch, const Ref &ref);

/** A new ID for an entity, which none in this sketch had before, also none that was deleted: region names are made of them. */
std::string new_entity(Sketch &sketch, Kind kind);
/** The same for a constraint. */
std::string new_rule(Sketch &sketch);

/**
 * Takes out the constraints that are two-point `coincident` ones for which `concerned` says yes and that join a point with
 * itself or say the same as one kept before (in either order of their points). Every other constraint stays.
 */
void drop_repeated_joins(Sketch &sketch, const std::function<bool(const Constraint &)> &concerned);

/** A point with every other one that `coincident` constraints hold in its place. */
std::vector<Ref> joined_with(const Sketch &sketch, const Ref &point);

/**
 * The ends at which two entities that have some are joined, also through a third one: an end of the first and an end of the
 * second. Nothing when they are not.
 */
std::optional<std::pair<Spot, Spot>> joint(const Sketch &sketch, const std::string &first, const std::string &second);

/** The end of a line or arc that an end of a spline is joined to, when a `tangent` constraint holds them together. */
std::optional<Ref> tangent_end(const Sketch &sketch, const Entity &spline, bool at_start);

/** A lock of a reference where it is now. */
Constraint lock(const Sketch &sketch, std::string id, const Ref &ref);

/**
 * What makes a sketch impossible to solve: entities with a doubled ID or wrong numbers, or a constraint whose entity
 * types its type does not accept, such as `concentric: needs arcs or circles, got line, line` (R-SKT-001 C6).
 */
std::optional<std::string> problem(const Sketch &sketch);

/** The same for one constraint in a sketch. */
std::optional<std::string> problem(const Sketch &sketch, const Constraint &constraint);

/**
 * As feature settings: `entities` and `constraints`; and, only when they say something, the numbers `lastEntity` and
 * `lastConstraint`.
 */
json::Object to_json(const Sketch &sketch);

/** The library part of an overlay as it is written. */
json::Value to_json(const OverlaidPart &part);

/** Reads what to_json() gave; the reason when it cannot. */
std::variant<Sketch, std::string> from_json(const json::Object &params);

} // namespace sketch
