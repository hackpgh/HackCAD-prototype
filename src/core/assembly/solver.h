/**
 * @file
 * The solver for the joints of an assembly (R-ASM-004, R-ASM-005, A-ASM-1 P2): rigid bodies, what holds them together, and where they
 * go. It knows no model, no instance and no shape. Lengths are in mm and turns in degrees.
 *
 * The bodies that hang together make a tree from the one that stays still: what a body can do is what the joint to the one
 * before it lets it do, so a joint of the tree is held exactly and costs only its free movements. A joint that closes a loop
 * gives equations between those movements. They are solved by steps of least change from where the bodies stand, in small turns,
 * so that a mechanism goes on on the side on which it is and never jumps to a mirrored solution.
 */
#pragma once

#include "core/kernel/motion.h"

#include <array>
#include <cstddef>
#include <limits>
#include <optional>
#include <string_view>
#include <vector>

namespace assembly::solver {

enum class Type { fastened, revolute, slider, cylindrical, planar, ball };

/** The names of the free movements of a type, in the order of their values: `travel`, `turn`, `x`, `y`, `tilt_x`, `tilt_y`. */
const std::vector<std::string_view> &freedoms(Type type);
/** Whether a free movement is a turn, in degrees; else it is a way, in mm. */
bool is_turn(std::string_view freedom);

using Values = std::array<double, 3>;

/** The smallest and the largest value of a free movement. */
struct Range {
    double lowest = -std::numeric_limits<double>::infinity();
    double highest = std::numeric_limits<double>::infinity();
};

/**
 * A joint. Its frame has the axis or the normal along z. With all values at 0 the frame of the moving body lies on that of the
 * still one.
 */
struct Link {
    std::size_t still = 0, moving = 0; ///< Two different bodies.
    Type type = Type::fastened;
    kernel::Motion on_still, on_moving; ///< From the frame to the axes of the body.
    kernel::Vec3 pivot;                 ///< Of a planar joint: where in the frame of the moving body it turns.
    std::array<Range, 3> ranges;
    Values values{};                    ///< Where it stands.
};

/** The motion from the frame of the moving body to that of the still one. */
kernel::Motion motion_at(const Link &link, const Values &values);
/** The values that come closest to a motion between the two frames; turns as close to `before` as whole turns allow. */
Values values_at(const Link &link, const kernel::Motion &motion, const Values &before);
/** How far a motion between the two frames is from one that the joint allows: mm, and degrees. */
struct Miss {
    double way = 0, turn = 0;
};
Miss miss_at(const Link &link, const kernel::Motion &motion);

/** One free movement of one joint. */
struct Way {
    std::size_t link = 0, freedom = 0;

    bool operator==(const Way &) const = default;
};

/** Two free movements that go together (R-MOT-001): `driven` is `per` times `driver`, and `offset` more; in mm and degrees. */
struct Ratio {
    Way driver, driven;
    double per = 1, offset = 0;
};

/** A point or a way of a body, and how much it counts for in an equation. */
struct Term {
    std::size_t body = 0;
    kernel::Vec3 at; ///< In the axes of the body.
    double weight = 1;
};
/** What an equation is about: how far points are along a line, how far two are apart, or how much ways are turned. */
enum class Asks { along, apart, turned };

/** One equation of a rule (R-ASM-011), on a plane that goes along with a body. */
struct Equation {
    Asks asks = Asks::along;
    std::vector<Term> terms;    ///< The weights of points add up to 0. Of `apart` there are two.
    std::size_t on = 0;         ///< The body of the plane.
    kernel::Vec3 x{1, 0, 0}, z{0, 0, 1}; ///< In its axes: the way that is measured along, or turns are counted from, and the normal.
    double value = 0;           ///< In mm or degrees.
    double again = 360;         ///< Degrees after which a turn is the same: 180 for lines, which have no front.
};
/** What a part is held by beside its joints. */
struct Rule {
    std::vector<Equation> equations;
};
/** What an equation gives as the bodies stand, in mm or degrees. */
double measured(const std::vector<kernel::Motion> &bodies, const Equation &equation);

struct Assembly {
    std::vector<kernel::Motion> bodies; ///< Where each one stands.
    std::vector<Link> links;
    std::vector<Ratio> ratios = {};
    std::size_t still = 0;              ///< The body that never moves.
    std::vector<Rule> rules = {};
};

/** Draws a point of a body towards a place. */
struct Pull {
    std::size_t body = 0;
    kernel::Vec3 point; ///< In the axes of the body.
    kernel::Vec3 to;
};
/** Brings a free movement to a value. */
struct Drive {
    std::size_t link = 0, freedom = 0;
    double value = 0;
};

/** An end of what a free movement may reach. */
struct Stop {
    Way way;
    bool highest = false;
};

struct Solved {
    bool holds = true;    ///< Whether every joint is held. If not, the bodies and the values are those before.
    bool arrived = true;  ///< Whether every drive reached its value, or the limit before it.
    std::optional<Stop> stop = {}; ///< The limit that ends a drive before its value: of the driven movement, or of one that goes with it.
    std::vector<kernel::Motion> bodies;
    std::vector<Values> values; ///< Of each link.
};

/** Puts the bodies where their joints hold them, as close to the values of the links as limits and loops allow. */
Solved settle(const Assembly &assembly);
/** The same, and then pulls; each body goes as far as its joints allow. Of bodies that do not hang on the still one, the one of roots() stays. */
Solved pull(const Assembly &assembly, const std::vector<Pull> &pulls);
/** The same, and then brings free movements to values, as far as limits and loops allow. */
Solved drive(const Assembly &assembly, const std::vector<Drive> &drives);

/** A free movement as another one carries it: at `per` times its value, and `offset` more. */
struct Carried {
    Way way;
    double per = 1, offset = 0;
};
/** All that goes with a free movement by ratios, whichever side of them it is on, itself first. */
std::vector<Carried> carried_by(const Assembly &assembly, const Way &way);

/**
 * The smallest set of links and rules found that cannot hold together: none can be left out. Rules are numbered on from the links.
 * Empty when all hold. `first` is tried first.
 */
std::vector<std::size_t> contradiction(const Assembly &assembly, std::size_t first);

/** In how many ways each body can move while all joints, ratios and rules hold, from 0 to 6; limits count for nothing. */
std::vector<std::size_t> free_movements(const Assembly &assembly);

/** One way in which a body can move: along `way`, or a turn about it. */
struct FreeWay {
    bool turns = false;
    kernel::Vec3 way;     ///< Of length 1.
    kernel::Vec3 through; ///< Of a turn: a point of its axis.
};
/** How people see a body: ways along `axes` are named rather than others as good, and turns about its centre. */
struct Seen {
    kernel::Vec3 centre;
    std::array<kernel::Vec3, 3> axes{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
};
/** The ways in which each body can move against the one of roots(), as many as there are, ways before turns; none for a root. */
std::vector<std::vector<FreeWay>> free_ways(const Assembly &assembly, const std::vector<Seen> &seen);

/** The bodies that have to do with some bodies through links and rules, those of roots() left out as ways between others. In rising order. */
std::vector<std::size_t> together_with(const Assembly &assembly, const std::vector<std::size_t> &bodies);

/** The links that close a loop and take no movement away that others have not taken; one with limits is never among them. */
std::vector<std::size_t> not_needed(const Assembly &assembly);

/**
 * For each body the one that its joints are reckoned from: the still one where they lead there, else the first that moves on no
 * other. It keeps its place, itself when nothing joins it.
 */
std::vector<std::size_t> roots(const Assembly &assembly);

/** The bodies that hang together with a body by any joint, or by `fastened` ones only, itself included, in rising order. */
std::vector<std::size_t> joined_to(const Assembly &assembly, std::size_t body, bool fastened_only);

} // namespace assembly::solver
