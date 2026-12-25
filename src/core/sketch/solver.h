/**
 * @file
 * The sketch solver (A-SOLV-1): solving, what is still free, and dragging (R-SKT-001 to R-SKT-004). PlaneGCS does the
 * work; none of its types leave solver.cpp, gcs_model.h and gcs_rules.* (A-SOLV-1 K4).
 */
#pragma once

#include "core/sketch/figures.h"
#include "core/sketch/sketch.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace sketch {

/** How a solve ended. */
enum class Status {
    solved,   ///< Every driving constraint is met within 1e-6 mm and 1e-6 rad.
    failed,   ///< No solution within 100 iterations; the geometry is as it was.
    rejected, ///< problem() found something wrong before solving; the geometry is as it was.
};

/** What a solve gives. */
struct Solution {
    Status status = Status::failed;
    Sketch sketch;      ///< The new positions, or the old ones when it did not solve.
    std::string reason; ///< Why not, when it did not.
    std::vector<std::string> fighting = {}; ///< Of solve_patiently(), when it did not: IDs of the constraints that contradict each other.
};

/** Solves a sketch. The same sketch gives the same numbers, to the bit. */
Solution solve(const Sketch &sketch);

/** The same much faster for a large sketch, but from further away it finds a solution less often. */
Solution solve_quick(const Sketch &sketch);

/** Like solve_quick(), but from further away and with more steps. */
Solution solve_patiently(const Sketch &sketch);

/**
 * IDs of the constraints that contradict each other where the geometry is now. Much sooner known than Analysis::conflicting, but only
 * a guess: empty when the contradiction shows only further on, and some of them may have no part in it.
 */
std::vector<std::string> contradicting(const Sketch &sketch);

/** How much was solved. Unlike the time it does not depend on the machine. */
struct Effort {
    std::size_t solves = 0;  ///< Calls of solve(), solve_quick(), contradicting() and analyse().
    std::size_t largest = 0; ///< Entities of the largest sketch for solve() or analyse(), whose time grows with the cube of them.
};

/** What this thread has solved since it was last set back, for the tests that keep it small. */
Effort &effort();

/** A way in which an entity can still move. */
struct Freedom {
    enum class Kind {
        move,   ///< Along a unit vector (x, y).
        rotate, ///< About the point (x, y).
        resize, ///< Changes size or shape, such as a radius, a length or the end of an arc.
    };
    Kind kind = Kind::move;
    double x = 0, y = 0;
};

/** What is still free of one entity. */
struct EntityFreedom {
    std::string entity;
    bool free = false;               ///< False for a fully defined entity, and for reference geometry.
    std::vector<Freedom> directions; ///< Independent ones; empty when it is not free.
};

/** The state of a whole sketch. */
enum class State { free, defined, conflict };

/** What is still free of a sketch, measured where its geometry is now. */
struct Analysis {
    State state = State::free;
    int freedoms = 0;                    ///< Degrees of freedom left.
    std::vector<EntityFreedom> entities; ///< In the order of the sketch.
    std::vector<std::string> conflicting; ///< IDs of constraints that disagree.
    std::vector<std::string> redundant;   ///< IDs of constraints that say again what others say.
    std::string reason;                   ///< What problem() found; then the rest is empty.
};

/** Analyses a sketch. Reference geometry is fixed, and construction geometry counts as any other (R-SKT-002 C5). */
Analysis analyse(const Sketch &sketch);

/** The freedoms that analyse() counts, alone and so quicker; 0 for a sketch that analyse() gives a reason for. */
int freedoms(const Sketch &sketch);

/**
 * The IDs of the driving constraints that the geometry does not meet where it is. None after a solve; a source of projected
 * geometry can move to where the constraints cannot follow, which analyse() does not tell (R-SKT-026 C4).
 */
std::vector<std::string> unmet(const Sketch &sketch);

/**
 * Chooses rules that say nothing twice: the IDs of the driving constraints, in the order of the sketch, that each take freedoms away
 * from what those before them left, with all that they say. It stops as soon as only `leave` freedoms are left. The geometry must
 * meet the constraints where it is. For a sketch that problem() finds fault with, none.
 */
std::vector<std::string> independent(const Sketch &sketch, int leave = 0);

/** What a member would fix to define a shape, in the order in which the sentence names it (R-SKT-021 C1). */
enum class Quantity { width, height, length, diameter, radius, angle, position, horizontal_position, vertical_position };

/** A quantity that is free: fixing it, after those before it in the list, would leave fewer freedoms. */
struct Missing {
    Quantity what = Quantity::position;
    std::size_t figure = 0; ///< Its place in the list of figures.
    std::string entity;     ///< The one whose quantity it is; empty for the figure's own.
};

/** How a shape can move as a whole. */
struct FigureFreedom {
    std::vector<Freedom> directions; ///< Moves and turns only; empty when it is in place, even when its sizes are free.
};

/** An analysis with what is free of the shapes of the sketch. */
struct Report {
    Analysis analysis;
    std::vector<FigureFreedom> figures; ///< In the order that was given.
    std::vector<Missing> missing;       ///< Position last.
};

/** Analyses a sketch with its figures(); the report says what the status text and the arrows need (R-SKT-020, R-SKT-021). */
Report analyse(const Sketch &sketch, const std::vector<Figure> &figures);

/**
 * One drag of a point, from press to release: each step moves the point as close to where it is asked to be as the
 * constraints allow, and every other entity only as far as it must.
 */
class Drag {
  public:
    Drag(const Sketch &sketch, const Ref &point);
    ~Drag();
    Drag(const Drag &) = delete;
    Drag &operator=(const Drag &) = delete;

    /** One step. When it does not solve, or would turn an arc round, the geometry stays where the last step left it. */
    Solution to(double x, double y);

    /** Where the geometry is after the last step that solved. */
    const Sketch &sketch() const;

  private:
    struct Inside;
    std::unique_ptr<Inside> inside_;
};

} // namespace sketch
