// With gcs_rules.cpp the only file that sees PlaneGCS (A-SOLV-1 K4). PlaneGCS works on pointers to numbers: a Model keeps every number in
// one vector whose room is set aside first, so that none of them moves while PlaneGCS holds it.
#include "core/sketch/solver.h"

#include "core/sketch/freedom.h"
#include "core/sketch/gcs_rules.h"
#include "core/sketch/steps.h"

#include <Sketcher/App/planegcs/GCS.h>

#include <Eigen/Dense>
#include <Eigen/SparseCore>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <memory>
#include <unordered_map>
#include <unordered_set>

namespace sketch {
namespace {

constexpr double tolerance = 1e-6; // mm and rad (R-SKT-001 C3)
constexpr int most_iterations = 100; // R-SKT-001 C4
constexpr int newton_steps = 8;             // of Model::newton()
constexpr int closest_rounds = 40;          // of Model::closest()
constexpr double newton_tolerance = 1e-10; // of each rule's error, as PlaneGCS's DogLeg
constexpr int arc_rules = 0;          // tag of the rules that tie an arc's end points to its angles
constexpr double two_pi = 2 * std::numbers::pi;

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
    Model(const Sketch &sketch, std::size_t extra) : sketch_(sketch) {
        std::size_t room = extra;
        for (const auto &e : sketch.entities)
            room += e.numbers.size() + (e.kind == Kind::arc ? 4 : 0);
        room += 6 * sketch.constraints.size();
        values_.reserve(room);
        offsets_.reserve(sketch.entities.size());
        shapes_.reserve(sketch.entities.size());
        for (const auto &e : sketch.entities)
            add_entity(e);
        for (std::size_t i = 0; i < sketch.constraints.size(); ++i)
            if (sketch.constraints[i].driving)
                add_rule(sketch.constraints[i], static_cast<int>(i) + 1);
        system_.maxIter = most_iterations;
        system_.sketchSizeMultiplier = false;
        system_.debugMode = GCS::NoDebug;
        system_.dogLegGaussStep = GCS::LeastNormLdlt; // the smallest change that meets the rules, and fast
    }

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
    bool start() {
        if (unknowns_.empty())
            return false;
        system_.declareUnknowns(unknowns_);
        system_.initSolution(GCS::DogLeg);
        revert();
        return true;
    }

    /** Solves from where the numbers were at start() or the last restart(), and keeps the result when it holds. */
    bool solve(const Sketch *before) {
        if (unknowns_.empty())
            return met();
        system_.solve(GCS::DogLeg);
        system_.applySolution();
        revert();
        if (met() && arcs_hold(before))
            return true;
        system_.undoSolution();
        revert();
        return false;
    }

    /**
     * Solves the constraints alone, without PlaneGCS's solvers: Gauss-Newton steps of the least change (J^T (J J^T)^-1),
     * with J sparse. A drag step from where the last one ended needs two or three of them, and each is far cheaper than
     * PlaneGCS's dense DogLeg on a large sketch (R-SKT-004). Keeps the result when it holds, as solve() does.
     */
    bool newton(const Sketch *before) {
        return iterate(before, [&](const Eigen::SparseMatrix<double> &jacobian, const Eigen::VectorXd &residual,
                                   Eigen::VectorXd &change) {
            if (residual.lpNorm<Eigen::Infinity>() <= newton_tolerance)
                return true;
            if (auto least = detail::least_change(jacobian, residual))
                change = std::move(*least);
            return false;
        });
    }

    /**
     * Brings the point (x, y) as close to (to_x, to_y) as the constraints allow (R-SKT-003 C1), by gradient projection:
     * a step along the constraints, the least-squares one of min |p + d - pull|^2 + e |d|^2 with J d = 0, whose KKT
     * system is quasi-definite and solved by a sparse LDL^T; then newton() back onto them. A step that does not bring
     * the point nearer is halved; it stops when the point no longer comes nearer. For a step newton() cannot make.
     */
    bool closest(const Sketch *before, double *x, double *y, double to_x, double to_y) {
        const auto px = column_of(x), py = column_of(y);
        if (px < 0 || py < 0)
            return false;
        const auto now = [&] {
            std::vector<double> out(unknowns_.size());
            for (std::size_t j = 0; j < unknowns_.size(); ++j)
                out[j] = *unknowns_[j];
            return out;
        };
        const auto put = [&](const std::vector<double> &values) {
            for (std::size_t j = 0; j < unknowns_.size(); ++j)
                *unknowns_[j] = values[j];
        };
        const auto was = now();
        auto kept = was;
        double far = std::hypot(to_x - *x, to_y - *y), share = 1;
        Eigen::SparseMatrix<double> jacobian;
        Eigen::VectorXd residual; // not used: each round starts where the constraints are met
        for (int round = 0; round < closest_rounds && share >= 1e-3 && far > 0; ++round) {
            linearise(jacobian, residual);
            const auto pulled = detail::pull_along(jacobian, px, py, share * (to_x - *x), share * (to_y - *y));
            if (!pulled)
                break;
            const Eigen::VectorXd &change = *pulled;
            const auto n = change.size();
            if (!change.allFinite() || change.norm() <= 1e-12)
                break;
            for (Eigen::Index j = 0; j < n; ++j)
                *unknowns_[static_cast<std::size_t>(j)] += change(j);
            const double nearer = newton(before) ? std::hypot(to_x - *x, to_y - *y) : far;
            if (nearer < far) {
                const bool little = far - nearer <= 1e-9 * (1 + far);
                far = nearer;
                kept = now();
                share = std::min(1.0, 2 * share);
                if (little)
                    break;
            } else {
                put(kept);
                share /= 2;
            }
        }
        put(kept);
        if (met() && arcs_hold(before)) // also where the point cannot come nearer at all
            return true;
        put(was);
        return false;
    }

    /** Takes where the numbers are now as the place the next solve() starts from. */
    void restart() {
        if (!unknowns_.empty())
            system_.initSolution(GCS::DogLeg);
        revert();
    }

    /** The point that a reference stands for. */
    GCS::Point point_of(const Ref &ref) {
        const auto i = index_of(ref.entity);
        auto &s = shapes_[i];
        switch (sketch_.entities[i].kind) {
        case Kind::point:
            return s.point;
        case Kind::line:
            return ref.spot == Spot::end ? s.line.p2 : s.line.p1;
        case Kind::circle:
            return s.circle.center;
        case Kind::arc:
            return ref.spot == Spot::start ? s.arc.start : ref.spot == Spot::end ? s.arc.end : s.arc.center;
        case Kind::ellipse:
            return s.ellipse.center;
        }
        return {};
    }

    /** Whether an entity can move at all. */
    bool movable(const std::string &id) const { return !sketch_.entities[index_of(id)].reference; }

    /** Adds a rule of the caller's: tags below 0 are wishes that give way to the constraints. */
    void add(GCS::Constraint *rule, int tag) {
        rule->setTag(tag);
        const auto params = rule->params();
        if (std::none_of(params.begin(), params.end(), [&](double *p) { return unknown_.contains(p); })) {
            fixed_.emplace_back(rule); // between reference geometry only: PlaneGCS gets nothing to solve
            return;
        }
        rules_.push_back(rule);
        system_.addConstraint(rule);
    }

    /** The sketch with the numbers as they are now. Arcs keep their start angle in [-pi, pi). */
    Sketch result() const {
        Sketch out = sketch_;
        for (std::size_t i = 0; i < out.entities.size(); ++i) {
            auto &n = out.entities[i].numbers;
            std::copy_n(values_.begin() + static_cast<std::ptrdiff_t>(offsets_[i]), n.size(), n.begin());
            if (out.entities[i].kind == Kind::arc) {
                const double turns = std::floor((n[3] + std::numbers::pi) / two_pi);
                n[3] -= turns * two_pi;
                n[4] -= turns * two_pi;
            }
        }
        return out;
    }

    /** Copies the numbers of a sketch with the same entities in. */
    void take(const Sketch &now) {
        for (std::size_t i = 0; i < now.entities.size(); ++i)
            std::copy(now.entities[i].numbers.begin(), now.entities[i].numbers.end(),
                      values_.begin() + static_cast<std::ptrdiff_t>(offsets_[i]));
    }

    /** Why a solve did not hold: the constraints that disagree, or the limit. */
    std::string why_not() const {
        GCS::VEC_I tags;
        system_.getConflicting(tags);
        const auto ids = ids_of(tags);
        if (ids.empty())
            return "no solution within " + std::to_string(most_iterations) + " iterations";
        std::string text;
        for (const auto &id : ids)
            text += (text.empty() ? "" : ", ") + id;
        return "these constraints disagree: " + text;
    }

    /** Constraint IDs for PlaneGCS tags, in the order of the sketch. */
    std::vector<std::string> ids_of(GCS::VEC_I tags) const {
        std::sort(tags.begin(), tags.end());
        std::vector<std::string> ids;
        for (int tag : tags)
            if (tag >= 1 && static_cast<std::size_t>(tag) <= sketch_.constraints.size() &&
                (ids.empty() || ids.back() != sketch_.constraints[static_cast<std::size_t>(tag) - 1].id))
                ids.push_back(sketch_.constraints[static_cast<std::size_t>(tag) - 1].id);
        return ids;
    }

    std::vector<std::string> conflicting() const {
        GCS::VEC_I tags;
        system_.getConflicting(tags);
        return ids_of(tags);
    }

    std::vector<std::string> redundant() const {
        GCS::VEC_I tags;
        system_.getRedundant(tags);
        return ids_of(tags);
    }

    /**
     * The changes of the unknowns that keep every constraint met to first order: the null space of the constraints'
     * Jacobian. One row an unknown; the column count is the freedoms left.
     */
    Eigen::MatrixXd motions() {
        const auto columns = static_cast<Eigen::Index>(unknowns_.size());
        std::unordered_map<const double *, Eigen::Index> column;
        for (Eigen::Index j = 0; j < columns; ++j)
            column.emplace(unknowns_[static_cast<std::size_t>(j)], j);
        std::vector<GCS::Constraint *> rows;
        for (auto *rule : rules_)
            if (rule->getTag() >= 0)
                rows.push_back(rule);
        if (rows.empty())
            return Eigen::MatrixXd::Identity(columns, columns);
        Eigen::MatrixXd transposed = Eigen::MatrixXd::Zero(columns, static_cast<Eigen::Index>(rows.size()));
        for (std::size_t r = 0; r < rows.size(); ++r)
            for (double *param : rows[r]->params()) {
                const auto found = column.find(param);
                if (found != column.end())
                    transposed(found->second, static_cast<Eigen::Index>(r)) = rows[r]->grad(param);
            }
        Eigen::ColPivHouseholderQR<Eigen::MatrixXd> qr(transposed);
        qr.setThreshold(1e-9);
        const Eigen::Index rank = qr.rank();
        const Eigen::MatrixXd q = qr.householderQ();
        return q.rightCols(columns - rank);
    }

    /** The rows of `motions` that belong to the numbers of entity i; none for reference geometry. */
    std::optional<Eigen::MatrixXd> motions_of(std::size_t i, const Eigen::MatrixXd &all) const {
        if (sketch_.entities[i].reference)
            return {};
        const auto first = static_cast<Eigen::Index>(first_unknown_[i]);
        return all.middleRows(first, static_cast<Eigen::Index>(sketch_.entities[i].numbers.size()));
    }

    const Sketch &sketch() const { return sketch_; }

  private:
    std::size_t index_of(const std::string &id) const {
        for (std::size_t i = 0; i < sketch_.entities.size(); ++i)
            if (sketch_.entities[i].id == id)
                return i;
        throw std::logic_error("sketch solver: no entity " + id);
    }

    void add_entity(const Entity &e) {
        offsets_.push_back(values_.size());
        first_unknown_.push_back(unknowns_.size());
        double *n = values_.data() + values_.size();
        for (double v : e.numbers)
            constant(v);
        Shape2 s;
        switch (e.kind) {
        case Kind::point:
            s.point = {n, n + 1};
            break;
        case Kind::line:
            s.line.p1 = {n, n + 1};
            s.line.p2 = {n + 2, n + 3};
            break;
        case Kind::circle:
            s.circle.center = {n, n + 1};
            s.circle.rad = n + 2;
            break;
        case Kind::arc: {
            s.arc.center = {n, n + 1};
            s.arc.rad = n + 2;
            s.arc.startAngle = n + 3;
            s.arc.endAngle = n + 4;
            double *ends = constant(n[0] + n[2] * std::cos(n[3]));
            constant(n[1] + n[2] * std::sin(n[3]));
            constant(n[0] + n[2] * std::cos(n[4]));
            constant(n[1] + n[2] * std::sin(n[4]));
            s.arc.start = {ends, ends + 1};
            s.arc.end = {ends + 2, ends + 3};
            break;
        }
        case Kind::ellipse:
            s.ellipse.center = {n, n + 1};
            s.ellipse.focus1 = {n + 2, n + 3};
            s.ellipse.radmin = n + 4;
            break;
        }
        shapes_.push_back(s);
        if (e.reference)
            return;
        for (std::size_t k = 0; k < e.numbers.size(); ++k)
            unknowns_.push_back(n + k);
        unknown_.insert(unknowns_.end() - static_cast<std::ptrdiff_t>(e.numbers.size()), unknowns_.end());
        if (e.kind == Kind::arc) {
            auto &arc = shapes_.back().arc;
            for (double *p : {arc.start.x, arc.start.y, arc.end.x, arc.end.y})
                unknowns_.push_back(p);
            unknown_.insert(unknowns_.end() - 4, unknowns_.end());
            add(new GCS::ConstraintCurveValue(arc.start, arc.start.x, arc, arc.startAngle), arc_rules);
            add(new GCS::ConstraintCurveValue(arc.start, arc.start.y, arc, arc.startAngle), arc_rules);
            add(new GCS::ConstraintCurveValue(arc.end, arc.end.x, arc, arc.endAngle), arc_rules);
            add(new GCS::ConstraintCurveValue(arc.end, arc.end.y, arc, arc.endAngle), arc_rules);
        }
    }

    /** Entity i's shape as a line, circle (an arc is one too) or ellipse. */
    GCS::Line &line(const Ref &r) { return shapes_[index_of(r.entity)].line; }
    GCS::Circle &circle(const Ref &r) {
        auto &s = shapes_[index_of(r.entity)];
        return sketch_.find(r.entity)->kind == Kind::arc ? static_cast<GCS::Circle &>(s.arc) : s.circle;
    }
    GCS::Ellipse &ellipse(const Ref &r) { return shapes_[index_of(r.entity)].ellipse; }

    void equal(double *a, double *b, int tag, double ratio = 1) { add(new GCS::ConstraintEqual(a, b, ratio), tag); }
    void same_point(GCS::Point a, GCS::Point b, int tag) {
        equal(a.x, b.x, tag);
        equal(a.y, b.y, tag);
    }

    void add_rule(const Constraint &c, int tag) {
        // The references, sorted the way problem() reads them: points, then lines, circles, arcs and ellipses.
        std::vector<Ref> refs = c.refs;
        std::stable_sort(refs.begin(), refs.end(), [&](const Ref &a, const Ref &b) {
            return *shape_of(sketch_, a) < *shape_of(sketch_, b);
        });
        const auto shape = [&](std::size_t i) { return *shape_of(sketch_, refs[i]); };
        const auto &t = c.type;
        double *value = c.value ? constant(*c.value) : nullptr;
        if (t == "coincident") {
            same_point(point_of(refs[0]), point_of(refs[1]), tag);
        } else if (t == "horizontal" || t == "vertical") {
            auto a = refs.size() == 1 ? line(refs[0]).p1 : point_of(refs[0]);
            auto b = refs.size() == 1 ? line(refs[0]).p2 : point_of(refs[1]);
            if (t == "horizontal")
                equal(a.y, b.y, tag);
            else
                equal(a.x, b.x, tag);
        } else if (t == "parallel") {
            add(new GCS::ConstraintParallel(line(refs[0]), line(refs[1])), tag);
        } else if (t == "perpendicular") {
            add(new GCS::ConstraintPerpendicular(line(refs[0]), line(refs[1])), tag);
        } else if (t == "tangent") {
            if (shape(0) == Shape::line && shape(1) == Shape::ellipse) {
                add(new GCS::ConstraintEllipseTangentLine(line(refs[0]), ellipse(refs[1])), tag);
            } else {
                const auto joined = joint(sketch_, refs[0].entity, refs[1].entity);
                const auto at = joined ? std::optional(point_of({refs[0].entity, joined->first})) : std::nullopt;
                add(shape(0) == Shape::line ? gcs::tangent(line(refs[0]), circle(refs[1]), at)
                                            : gcs::tangent(circle(refs[0]), circle(refs[1]), at), tag);
            }
        } else if (t == "equal") {
            if (shape(0) == Shape::line)
                add(new GCS::ConstraintEqualLineLength(line(refs[0]), line(refs[1])), tag);
            else
                equal(circle(refs[0]).rad, circle(refs[1]).rad, tag);
        } else if (t == "symmetric") {
            auto a = point_of(refs[0]);
            auto b = point_of(refs[1]);
            if (shape(2) == Shape::point) {
                for (auto *rule : gcs::halfway(a, b, point_of(refs[2])))
                    add(rule, tag);
            } else {
                auto &l = line(refs[2]);
                add(new GCS::ConstraintPerpendicular(a, b, l.p1, l.p2), tag);
                add(new GCS::ConstraintMidpointOnLine(a, b, l.p1, l.p2), tag);
            }
        } else if (t == "midpoint") {
            auto p = point_of(refs[0]);
            add(new GCS::ConstraintPointOnPerpBisector(p, line(refs[1])), tag);
            add(new GCS::ConstraintPointOnLine(p, line(refs[1])), tag);
        } else if (t == "concentric") {
            same_point(circle(refs[0]).center, circle(refs[1]).center, tag);
        } else if (t == "collinear") {
            auto &a = line(refs[0]);
            auto &b = line(refs[1]);
            add(new GCS::ConstraintPointOnLine(b.p1, a), tag);
            add(new GCS::ConstraintPointOnLine(b.p2, a), tag);
        } else if (t == "on") {
            auto p = point_of(refs[0]);
            if (shape(1) == Shape::line)
                add(new GCS::ConstraintPointOnLine(p, line(refs[1])), tag);
            else if (shape(1) == Shape::ellipse)
                add(new GCS::ConstraintPointOnEllipse(p, ellipse(refs[1])), tag);
            else
                add(new GCS::ConstraintP2PDistance(p, circle(refs[1]).center, circle(refs[1]).rad), tag);
        } else if (t == "lock") {
            std::vector<double *> held;
            if (refs[0].spot == Spot::whole) {
                const auto i = index_of(refs[0].entity);
                for (std::size_t k = 0; k < sketch_.entities[i].numbers.size(); ++k)
                    held.push_back(values_.data() + offsets_[i] + k);
            } else {
                auto p = point_of(refs[0]);
                held = {p.x, p.y};
            }
            for (std::size_t k = 0; k < held.size(); ++k) {
                equal(held[k], constant(c.locked[k]), tag);
                if (tag >= 0 && unknown_.contains(held[k]))
                    pinned_.emplace_back(held[k], c.locked[k]);
            }
        } else if (t == "length") {
            auto &l = line(refs[0]);
            add(new GCS::ConstraintP2PDistance(l.p1, l.p2, value), tag);
        } else if (t == "horizontal_distance" || t == "vertical_distance") {
            auto a = refs.size() == 1 ? line(refs[0]).p1 : point_of(c.refs[0]); // signed: keep the given order
            auto b = refs.size() == 1 ? line(refs[0]).p2 : point_of(c.refs[1]);
            if (t == "horizontal_distance")
                add(new GCS::ConstraintDifference(a.x, b.x, value), tag);
            else
                add(new GCS::ConstraintDifference(a.y, b.y, value), tag);
        } else if (t == "distance") {
            auto p = point_of(refs[0]);
            if (shape(1) == Shape::point) {
                auto q = point_of(refs[1]);
                if (*value == 0)
                    same_point(p, q, tag);
                else
                    add(new GCS::ConstraintP2PDistance(p, q, value), tag);
            } else if (shape(1) == Shape::line) {
                auto &l = line(refs[1]);
                if (*value == 0)
                    add(new GCS::ConstraintPointOnLine(p, l), tag);
                else
                    add(new GCS::ConstraintP2LDistance(p, l, value, gcs::left_of(l, p)), tag);
            } else if (*value == 0) {
                add(new GCS::ConstraintP2PDistance(p, circle(refs[1]).center, circle(refs[1]).rad), tag);
            } else {
                add(new GCS::ConstraintP2CDistance(p, circle(refs[1]), value), tag);
            }
        } else if (t == "radius") {
            equal(circle(refs[0]).rad, value, tag);
        } else if (t == "diameter") {
            equal(circle(refs[0]).rad, value, tag, 0.5);
        } else if (t == "angle") {
            add(new GCS::ConstraintL2LAngle(line(c.refs[0]), line(c.refs[1]), value), tag); // from the first to the second
        } else if (t == "overall_length") {
            add(gcs::overall_length(circle(refs[0]), circle(refs[1]), value), tag);
        } else if (t == "major_diameter") {
            add(gcs::major_diameter(ellipse(refs[0]), value), tag);
        } else if (t == "minor_diameter") {
            equal(ellipse(refs[0]).radmin, value, tag, 0.5);
        }
    }

    /** PlaneGCS points the rules at its own copies while it solves; this points them back at the numbers. */
    void revert() {
        for (auto *rule : rules_)
            rule->revertParams();
    }

    /** Every constraint met, every number finite, every circle, arc and ellipse still a shape. */
    bool met() const {
        if (!std::all_of(values_.begin(), values_.end(), [](double v) { return std::isfinite(v); }))
            return false;
        for (auto *rule : rules_)
            if (rule->getTag() >= 0 && !(std::abs(rule->error()) <= tolerance))
                return false;
        for (const auto &rule : fixed_)
            if (!(std::abs(rule->error()) <= tolerance))
                return false;
        for (std::size_t i = 0; i < sketch_.entities.size(); ++i) {
            const double *n = values_.data() + offsets_[i];
            switch (sketch_.entities[i].kind) {
            case Kind::circle:
            case Kind::arc:
                if (!(n[2] > 0))
                    return false;
                break;
            case Kind::ellipse:
                if (!(n[4] > 0) || (n[0] == n[2] && n[1] == n[3]))
                    return false;
                break;
            default:
                break;
            }
        }
        return true;
    }

    /** No arc turned round: it still goes counter-clockwise, less than a turn, and its sweep did not jump. */
    bool arcs_hold(const Sketch *before) const {
        for (std::size_t i = 0; i < sketch_.entities.size(); ++i) {
            if (sketch_.entities[i].kind != Kind::arc)
                continue;
            const double *n = values_.data() + offsets_[i];
            const double sweep = n[4] - n[3];
            if (!(sweep > 0 && sweep < two_pi))
                return false;
            if (before) {
                const auto &was = before->entities[i].numbers;
                if (!(std::abs(sweep - (was[4] - was[3])) < std::numbers::pi / 2))
                    return false;
            }
        }
        return true;
    }

    /** The column of an unknown in J; -1 for a number that is not one. */
    Eigen::Index column_of(const double *param) {
        if (column_.empty())
            for (std::size_t j = 0; j < unknowns_.size(); ++j)
                column_.emplace(unknowns_[j], static_cast<Eigen::Index>(j));
        const auto found = column_.find(param);
        return found == column_.end() ? -1 : found->second;
    }

    /** J, the sparse Jacobian of the constraints (tags of 0 and above) over the unknowns, and r, their errors. */
    void linearise(Eigen::SparseMatrix<double> &jacobian, Eigen::VectorXd &residual) {
        std::vector<GCS::Constraint *> rows;
        for (auto *rule : rules_)
            if (rule->getTag() >= 0)
                rows.push_back(rule);
        const auto m = static_cast<Eigen::Index>(rows.size());
        jacobian.resize(m, static_cast<Eigen::Index>(unknowns_.size()));
        residual.resize(m);
        std::vector<Eigen::Triplet<double>> entries;
        for (Eigen::Index r = 0; r < m; ++r) {
            auto *rule = rows[static_cast<std::size_t>(r)];
            residual(r) = rule->error();
            for (double *param : rule->params())
                if (const auto j = column_of(param); j >= 0)
                    entries.emplace_back(r, j, rule->grad(param));
        }
        jacobian.setFromTriplets(entries.begin(), entries.end()); // sums a number that a rule names twice
    }

    /**
     * Steps of `next(J, r, change)` until it says it is done (true), at most `newton_steps` of them; J is the sparse
     * Jacobian of the constraints (tags of 0 and above) over the unknowns, r their errors. The result is kept when it
     * holds, and otherwise every number goes back.
     */
    template <typename Next> bool iterate(const Sketch *before, Next next) {
        const auto n = static_cast<Eigen::Index>(unknowns_.size());
        std::vector<double> was(unknowns_.size());
        for (std::size_t j = 0; j < unknowns_.size(); ++j)
            was[j] = *unknowns_[j];
        Eigen::SparseMatrix<double> jacobian;
        Eigen::VectorXd residual, change(n);
        bool done = false;
        for (int step = 0; step <= newton_steps && !done; ++step) {
            linearise(jacobian, residual);
            if (!residual.allFinite())
                break;
            change.setZero();
            done = next(jacobian, residual, change);
            if (!done && (step == newton_steps || !change.allFinite() || change.isZero(0)))
                break;
            for (Eigen::Index j = 0; j < n && !done; ++j)
                *unknowns_[static_cast<std::size_t>(j)] += change(j);
        }
        if (done)
            for (const auto &[number, value] : pinned_)
                *number = value; // within the tolerance already; exactly, so that what is held never creeps
        if (done && met() && arcs_hold(before))
            return true;
        for (std::size_t j = 0; j < unknowns_.size(); ++j)
            *unknowns_[j] = was[j];
        return false;
    }

    Sketch sketch_;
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

} // namespace

Solution solve(const Sketch &sketch) {
    if (auto found = problem(sketch))
        return {Status::rejected, sketch, *found};
    Model model(sketch, 0);
    model.start();
    if (!model.solve(nullptr))
        return {Status::failed, sketch, model.why_not()};
    return {Status::solved, model.result(), {}};
}

Analysis analyse(const Sketch &sketch) {
    Analysis out;
    if (auto found = problem(sketch)) {
        out.reason = *found;
        return out;
    }
    Model model(sketch, 0);
    const bool moves = model.start();
    const Eigen::MatrixXd all = moves ? model.motions() : Eigen::MatrixXd();
    out.freedoms = static_cast<int>(all.cols());
    out.conflicting = model.conflicting();
    out.redundant = model.redundant();
    for (std::size_t i = 0; i < sketch.entities.size(); ++i) {
        const auto &e = sketch.entities[i];
        EntityFreedom entity{e.id, false, {}};
        if (const auto mine = moves ? model.motions_of(i, all) : std::nullopt)
            entity.directions = detail::directions(e.kind, e.numbers, *mine);
        entity.free = !entity.directions.empty();
        out.entities.push_back(std::move(entity));
    }
    out.state = !out.conflicting.empty() ? State::conflict : out.freedoms == 0 ? State::defined : State::free;
    return out;
}

/**
 * A drag holds two models of the sketch. `hard` has the point's place as a constraint like any other and is solved
 * first, with newton(): when the point can go there, that is the closest it can be, and the step is cheap.
 * When it cannot, `soft` has the place as a wish (a temporary constraint) and PlaneGCS's SQP brings the point as close
 * as the constraints allow; that is slower, so it is only built when it is needed.
 */
struct Drag::Inside {
    struct Pull {
        std::unique_ptr<Model> model;
        double *x = nullptr, *y = nullptr;   // where it is pulled to
        double *px = nullptr, *py = nullptr; // the point's own numbers
        int solver = 0;
    };
    Sketch current;
    Ref point;
    std::string refused;
    Pull hard, near, soft;

    /**
     * A model of where the sketch is now that pulls the point, with `tag` (below 0: a wish). `solver` says which model
     * it is for: 0 newton(), 1 closest(), 2 PlaneGCS's.
     */
    Pull pull(int tag, int solver) const {
        Pull out{std::make_unique<Model>(current, 2)};
        if (out.model->movable(point.entity)) {
            const auto at = position(current, point).value();
            out.x = out.model->constant(at[0]);
            out.y = out.model->constant(at[1]);
            auto p = out.model->point_of(point);
            out.px = p.x;
            out.py = p.y;
            out.model->add(new GCS::ConstraintEqual(p.x, out.x), tag);
            out.model->add(new GCS::ConstraintEqual(p.y, out.y), tag < 0 ? tag : tag + 1);
        }
        out.solver = solver;
        if (solver == 2)
            out.model->start(); // the others never go to PlaneGCS's solvers: see newton()
        return out;
    }

    /** Tries one model; true when it solved, and then `current` is where it went. */
    bool step(Pull &with, double x, double y) {
        if (!with.x)
            return false;
        *with.x = x;
        *with.y = y;
        const bool done = with.solver == 0   ? with.model->newton(&current)
                          : with.solver == 1 ? with.model->closest(&current, with.px, with.py, x, y)
                                             : with.model->solve(&current);
        if (!done)
            return false;
        current = with.model->result();
        return true;
    }

    /** Lets a model start the next step from `current`. */
    void follow(Pull &with) const {
        if (!with.model)
            return;
        with.model->take(current); // the arcs' angles as result() wrote them
        if (with.solver == 2)
            with.model->restart();
    }
};

Drag::Drag(const Sketch &sketch, const Ref &point) : inside_(std::make_unique<Inside>()) {
    auto &in = *inside_;
    in.current = sketch;
    in.point = point;
    if (auto found = problem(sketch)) {
        in.refused = *found;
        return;
    }
    if (shape_of(sketch, point) != Shape::point) {
        in.refused = sketch.find(point.entity) ? "drag: " + point.entity + " is not a point; name one of its points"
                                               : "drag: no entity " + point.entity;
        return;
    }
    in.hard = in.pull(static_cast<int>(sketch.constraints.size()) + 1, 0);
}

Drag::~Drag() = default;

Solution Drag::to(double x, double y) {
    auto &in = *inside_;
    if (!in.hard.model)
        return {Status::rejected, in.current, in.refused};
    if (!in.hard.x)
        return {Status::solved, in.current, {}}; // reference geometry: nothing of it moves
    if (!in.step(in.hard, x, y)) {
        if (!in.near.model)
            in.near = in.pull(GCS::DefaultTemporaryConstraint, 1);
        if (!in.step(in.near, x, y)) {
            if (!in.soft.model)
                in.soft = in.pull(GCS::DefaultTemporaryConstraint, 2);
            if (!in.step(in.soft, x, y))
                return {Status::failed, in.current, in.soft.model->why_not()};
        }
    }
    in.follow(in.hard);
    in.follow(in.near);
    in.follow(in.soft);
    return {Status::solved, in.current, {}};
}

const Sketch &Drag::sketch() const { return inside_->current; }

} // namespace sketch
