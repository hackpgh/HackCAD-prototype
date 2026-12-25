/**
 * @file
 * A sketch as PlaneGCS works on it: the declaration of Model. Its parts are in gcs_model.cpp (the solving, dragging and
 * checks), gcs_rules.cpp (what each constraint type becomes: add_rules) and solver.cpp (the public functions on top).
 * With them the only files that see PlaneGCS and Eigen (A-SOLV-1 K4); no other header may include this one.
 * PlaneGCS works on pointers to numbers: a Model keeps every number in one vector whose room is set aside first, so
 * that none of them moves while PlaneGCS holds it.
 */
#pragma once

#include "core/sketch/curves.h"
#include "core/sketch/sketch.h"
#include "core/sketch/steps.h"

#include <Sketcher/App/planegcs/GCS.h>

#include <Eigen/Dense>
#include <Eigen/SparseCore>

#include <cstddef>
#include <memory>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace sketch::gcs {

inline constexpr double tolerance = 1e-6; // mm and rad (R-SKT-001 C3)
inline constexpr double seen_miss = 1e-4;  // mm and rad: a constraint that misses by more is not met, however the numbers were rounded
inline constexpr int most_iterations = 100; // R-SKT-001 C4
/** So many damped steps Model::patient() takes at the most. */
inline constexpr int patient_steps = 100;
inline constexpr int newton_steps = 8;             // of Model::newton()
inline constexpr int closest_rounds = 40;          // of Model::closest()
inline constexpr double newton_tolerance = 1e-10; // of each rule's error, as PlaneGCS's DogLeg
inline constexpr int arc_rules = 0;          // tag of the rules that tie an arc's end points to its angles

/** One entity as PlaneGCS sees it; only the member of its kind is filled in. */
struct Shape2 {
    GCS::Point point;
    GCS::Line line;
    GCS::Circle circle;
    GCS::Arc arc;
    GCS::Ellipse ellipse;
};

/** A sketch handed to PlaneGCS. */
class Model {
  public:
    /** `extra` numbers are set aside for the caller, such as where a dragged point is wanted. */
    Model(const Sketch &sketch, std::size_t extra);

    Model(const Model &) = delete;
    Model &operator=(const Model &) = delete;

    /** A number of the caller's, with room set aside for it. */
    double *constant(double value) {
        if (values_.size() == values_.capacity())
            throw std::logic_error("sketch solver: more numbers than room was set aside for");
        values_.push_back(value);
        return &values_.back();
    }

    /** Hands the unknowns to PlaneGCS and lets it look at the constraints; false when nothing can move. */
    bool start();

    /** Solves from where the numbers were at start() or the last restart(), and keeps the result when it holds. */
    bool solve(const Sketch *before);

    /**
     * Solves the constraints alone, without PlaneGCS's solvers: Gauss-Newton steps of the least change (J^T (J J^T)^-1),
     * with J sparse. A drag step from where the last one ended needs two or three of them, and each is far cheaper than
     * PlaneGCS's dense DogLeg on a large sketch (R-SKT-004). Keeps the result when it holds, as solve() does.
     */
    bool newton(const Sketch *before);

    /** Solves from further away than newton() does, with damped steps that always lessen the errors, until they lessen no more. Then
     * `fighting` gets the constraints that are still in error, which are those that contradict each other there. */
    bool patient(std::vector<std::string> &fighting);

    /**
     * Brings the point (x, y) as close to (to_x, to_y) as the constraints allow (R-SKT-003 C1), by gradient projection:
     * a step along the constraints, the least-squares one of min |p + d - pull|^2 + e |d|^2 with J d = 0, whose KKT
     * system is quasi-definite and solved by a sparse LDL^T; then newton() back onto them. A step that does not bring
     * the point nearer is halved; it stops when the point no longer comes nearer. For a step newton() cannot make.
     */
    bool closest(const Sketch *before, double *x, double *y, double to_x, double to_y);

    /** Takes where the numbers are now as the place the next solve() starts from. */
    void restart();

    /** Adds a rule of the caller's: tags below 0 are wishes that give way to the constraints. */
    void add(GCS::Constraint *rule, int tag);

    /** The sketch with the numbers as they are now. Arcs keep their start angle in [-pi, pi). */
    Sketch result() const;

    /** Copies the numbers of a sketch with the same entities in. */
    void take(const Sketch &now);

    /** Why a solve did not hold: the constraints that disagree, or the limit. */
    std::string why_not() const;

    /** Constraint IDs for PlaneGCS tags, in the order of the sketch. */
    std::vector<std::string> ids_of(GCS::VEC_I tags) const;
    std::vector<std::string> conflicting() const;
    /** The constraints that the numbers do not meet as they are: after a source moved to where they cannot follow. */
    std::vector<std::string> unmet() const;
    std::vector<std::string> redundant() const;

    /**
     * The constraints that contradict each other where the numbers are now, by J alone, and those between projected geometry only that
     * do not hold. It needs no start(). Empty when neither shows any.
     */
    std::vector<std::string> contradicting();

    /**
     * The changes of the unknowns that keep every constraint met to first order: the null space of the constraints'
     * Jacobian. One row an unknown; the column count is the freedoms left.
     */
    Eigen::MatrixXd motions();
    /** The column count of motions() alone, which is quicker: the freedoms left. It needs no start(). */
    int freedoms() const;

    /** The constraints that are left when each that says something again is left out, until `leave` freedoms are left (independent() in solver.h). */
    std::vector<std::string> independent(int leave) const;

    /** The rows of `motions` that belong to the numbers of entity i; none for reference geometry. */
    std::optional<Eigen::MatrixXd> motions_of(std::size_t i, const Eigen::MatrixXd &all) const;

    /** The row of the first number of entity i in motions(); an arc's rows are its numbers and then its two ends, x and y. */
    Eigen::Index row_of(std::size_t i) const { return static_cast<Eigen::Index>(first_unknown_[i]); }

    const Sketch &sketch() const { return sketch_; }

    /** Whether an entity can move at all. */
    bool movable(const std::string &id) const { return !sketch_.entities[index_of(id)].reference; }

    // What the translation of a constraint (gcs_rules.cpp) reads: the entity a reference names, as PlaneGCS sees it.

    /** The point that a reference stands for. */
    GCS::Point point_of(const Ref &ref);
    /** Entity i's shape as a line, circle (an arc is one too) or ellipse. */
    GCS::Line &line(const Ref &r) { return shapes_[index_of(r.entity)].line; }
    GCS::Circle &circle(const Ref &r) {
        auto &s = shapes_[index_of(r.entity)];
        return sketch_.find(r.entity)->kind == Kind::arc ? static_cast<GCS::Circle &>(s.arc) : s.circle;
    }
    GCS::Ellipse &ellipse(const Ref &r) { return shapes_[index_of(r.entity)].ellipse; }
    GCS::Arc &arc(const Ref &r) { return shapes_[index_of(r.entity)].arc; }
    /** The numbers of an arc's angle at one of its ends. */
    double *angle(const Ref &end) {
        auto &a = arc(end);
        return end.spot == Spot::start ? a.startAngle : a.endAngle;
    }
    /** Every number of an entity, in the order of Entity::numbers. */
    std::vector<double *> numbers_of(const Ref &r) {
        const auto i = index_of(r.entity);
        std::vector<double *> out;
        for (std::size_t k = 0; k < sketch_.entities[i].numbers.size(); ++k)
            out.push_back(values_.data() + offsets_[i] + k);
        return out;
    }
    /** Says that a number held by a `lock` goes back to `value` exactly once a solve is done, if it can move at all. */
    void pin(double *number, double value) {
        if (unknown_.contains(number))
            pinned_.emplace_back(number, value);
    }

  private:
    std::size_t index_of(const std::string &id) const;
    /** The transposed Jacobian of the constraints with tags of 0 and above: one row an unknown, one column an equation. */
    Eigen::MatrixXd slopes() const;
    /** The QR decomposition of the transposed Jacobian of the constraints (tags of 0 and above), for motions() and freedoms(). */
    Eigen::ColPivHouseholderQR<Eigen::MatrixXd> gradients() const;
    void add_entity(const Entity &e);
    /** PlaneGCS points the rules at its own copies while it solves; this points them back at the numbers. */
    void revert();
    /** Every constraint met, every number finite, every circle, arc and ellipse still a shape. */
    bool met() const;
    /** No arc turned round: it still goes counter-clockwise, less than a turn, and its sweep did not jump. */
    bool arcs_hold(const Sketch *before) const;
    /** The column of an unknown in J; -1 for a number that is not one. */
    Eigen::Index column_of(const double *param);
    /** J, the sparse Jacobian of the constraints (tags of 0 and above) over the unknowns, and r, their errors. */
    void linearise(Eigen::SparseMatrix<double> &jacobian, Eigen::VectorXd &residual);
    /**
     * Steps of `next(J, r, change)` until it says it is done (true), at most `newton_steps` of them; J is the sparse
     * Jacobian of the constraints (tags of 0 and above) over the unknowns, r their errors. The result is kept when it
     * holds, and otherwise every number goes back. Defined in gcs_model.cpp, the only place that calls it.
     */
    template <typename Next> bool iterate(const Sketch *before, Next next);

    Sketch sketch_;
    std::unordered_map<std::string_view, std::size_t> places_; // of the entities, by their IDs in sketch_
    std::vector<double> values_;
    std::vector<std::size_t> offsets_;
    std::vector<std::size_t> first_unknown_;
    std::vector<Shape2> shapes_;
    std::vector<double *> unknowns_;
    std::unordered_set<const double *> unknown_;
    std::unordered_map<const double *, Eigen::Index> column_; // of each unknown, for newton()
    std::vector<std::pair<double *, double>> pinned_;         // the locked numbers and their values
    std::vector<GCS::Constraint *> rules_; // owned by system_
    std::vector<std::unique_ptr<GCS::Constraint>> fixed_;
    GCS::System system_;
};

} // namespace sketch::gcs
