/**
 * @file
 * The rules that a member most likely means while drawing (R-SKT-010), each tried before it is added.
 */
#pragma once

#include "core/sketch/curves.h"
#include "core/sketch/shapes.h"

#include <optional>
#include <string>
#include <vector>

namespace sketch {

/** How near to level, upright, parallel, square or tangent counts as meant: 3 degrees. */
extern const double NEARLY;

/** Where a point is put because it was near, and the rule that keeps it there. */
struct Target {
    std::string rule; ///< `coincident`, `midpoint`, `on`, or `lock` for the origin.
    Ref ref;          ///< The other thing in the rule; of a `lock` nothing.
    Vec at;
};

/**
 * The best place within reach of a point: another point, the origin, the middle of a line, or a place on a curve, in this
 * order, and the nearest of each sort.
 */
std::optional<Target> target(const Sketch &sketch, Vec point, double reach);

/** Adds rules to a new shape in a sketch, one at a time, and keeps those that hold. */
class Suggest {
  public:
    /**
     * `drawn` has the new shape with its own rules; `first` is its first point, `size` about how large it is, and `reach`
     * as in Request.
     */
    Suggest(Drawn &drawn, Ref first, double size, double reach);

    /** Solves the new shape together with what it hangs on; false when that has no solution. */
    bool settle();

    /**
     * Adds a rule if it can be met by a small move, leaves less free than before and says nothing that the others say
     * already (C7). Geometry that was there before moves only when the rule cannot be met without.
     */
    bool add(const std::string &type, std::vector<Ref> refs, Vec mark);
    /** Keeps a point at a place, likewise. */
    bool keep(const Ref &point, Vec at);

    /** Level or upright, or else parallel or square to a line that it meets (C1, C4). */
    void straighten(const std::string &line);
    /** Goes on without a corner from what the start of an arc is joined to (C3). */
    void smooth(const std::string &arc, const Ref &start);
    /** Gives a spline the direction of a line or arc that an end of it is joined to, when it nearly has it. */
    void smooth_spline(const std::string &spline);

  private:
    bool offer(Constraint rule, Vec mark);

    /**
     * Solves a part of the sketch with as little of it moving as will do: all but the first point of the new shape, or all
     * of the new shape, or else everything. Nothing when there is no solution without a longer move than allowed.
     */
    std::optional<Sketch> least(const Sketch &part, double allowed) const;

    Drawn &drawn_;
    Ref first_;
    double size_, reach_;
};

/** The way on from an end of a line or arc, with length 1. */
Vec onward(const Sketch &sketch, const Ref &end);

} // namespace sketch
