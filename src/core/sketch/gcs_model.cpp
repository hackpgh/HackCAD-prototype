// A sketch as PlaneGCS works on it: solving, dragging and the checks of a result. What a constraint becomes is in gcs_rules.cpp.
#include "core/sketch/gcs_model.h"

#include "core/sketch/gcs_rules.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sketch::gcs {

Model::Model(const Sketch &sketch, std::size_t extra) : sketch_(sketch) {
    std::size_t room = extra;
    for (const auto &e : sketch.entities)
        room += e.numbers.size() + (e.kind == Kind::arc ? 4 : 0);
    room += 8 * sketch.constraints.size();
    values_.reserve(room);
    offsets_.reserve(sketch.entities.size());
    shapes_.reserve(sketch.entities.size());
    for (const auto &e : sketch_.entities) {
        places_.emplace(e.id, places_.size());
        add_entity(e);
    }
    for (std::size_t i = 0; i < sketch.constraints.size(); ++i)
        if (sketch.constraints[i].driving)
            add_rules(*this, sketch.constraints[i], static_cast<int>(i) + 1);
    system_.maxIter = most_iterations;
    system_.sketchSizeMultiplier = false;
    system_.debugMode = GCS::NoDebug;
    system_.dogLegGaussStep = GCS::LeastNormLdlt; // the smallest change that meets the rules, and fast
}

bool Model::start() {
    if (unknowns_.empty())
        return false;
    system_.declareUnknowns(unknowns_);
    system_.initSolution(GCS::DogLeg);
    revert();
    return true;
}


bool Model::solve(const Sketch *before) {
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


bool Model::newton(const Sketch *before) {
    return iterate(before, [&](const Eigen::SparseMatrix<double> &jacobian, const Eigen::VectorXd &residual,
                               Eigen::VectorXd &change) {
        if (residual.lpNorm<Eigen::Infinity>() <= newton_tolerance)
            return true;
        if (auto least = detail::least_change(jacobian, residual))
            change = std::move(*least);
        return false;
    });
}


bool Model::patient(std::vector<std::string> &fighting) {
    const auto now = [&] {
        Eigen::VectorXd out(static_cast<Eigen::Index>(unknowns_.size()));
        for (std::size_t j = 0; j < unknowns_.size(); ++j)
            out(static_cast<Eigen::Index>(j)) = *unknowns_[j];
        return out;
    };
    const auto put = [&](const Eigen::VectorXd &values) {
        for (std::size_t j = 0; j < unknowns_.size(); ++j)
            *unknowns_[j] = values(static_cast<Eigen::Index>(j));
    };
    const Eigen::VectorXd was = now();
    Eigen::VectorXd kept = was, residual, next;
    Eigen::SparseMatrix<double> jacobian, ahead;
    linearise(jacobian, residual);
    double damping = 1e-3, tried = INFINITY;
    int still = 0;
    for (int step = 0; step < patient_steps && still < 3 && residual.size() > 0 && residual.allFinite(); ++step) {
        if (const double most = residual.lpNorm<Eigen::Infinity>(); most < 0.1 * tried) {
            if (newton(nullptr))
                return true;
            tried = most;
        }
        const double distant = residual.squaredNorm();
        bool nearer = false;
        while (!nearer && damping < 1e9) {
            const auto change = detail::damped_change(jacobian, residual, damping);
            if (!change || !change->allFinite())
                break;
            put(kept + *change);
            linearise(ahead, next);
            nearer = next.allFinite() && next.squaredNorm() < distant;
            damping *= nearer ? 0.2 : 8;
        }
        if (!nearer)
            break;
        kept = now();
        still = next.squaredNorm() > (1 - 1e-6) * distant ? still + 1 : 0;
        std::swap(residual, next);
        std::swap(jacobian, ahead);
    }
    if (residual.size() > 0 && residual.allFinite()) {
        GCS::VEC_I tags;
        const double least = 1e-3 * residual.lpNorm<Eigen::Infinity>();
        Eigen::Index row = 0;
        for (auto *rule : rules_)
            if (rule->getTag() >= 0 && std::abs(residual(row++)) > least)
                tags.push_back(rule->getTag());
        fighting = ids_of(std::move(tags));
    }
    put(was);
    return false;
}


bool Model::closest(const Sketch *before, double *x, double *y, double to_x, double to_y) {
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
    double distant = std::hypot(to_x - *x, to_y - *y), share = 1;
    Eigen::SparseMatrix<double> jacobian;
    Eigen::VectorXd residual; // not used: each round starts where the constraints are met
    for (int round = 0; round < closest_rounds && share >= 1e-3 && distant > 0; ++round) {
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
        const double nearer = newton(before) ? std::hypot(to_x - *x, to_y - *y) : distant;
        if (nearer < distant) {
            const bool little = distant - nearer <= 1e-9 * (1 + distant);
            distant = nearer;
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


void Model::restart() {
    if (!unknowns_.empty())
        system_.initSolution(GCS::DogLeg);
    revert();
}


GCS::Point Model::point_of(const Ref &ref) {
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
    case Kind::spline: // it has no points of its own
        break;
    }
    return {};
}


void Model::add(GCS::Constraint *rule, int tag) {
    rule->setTag(tag);
    const auto params = rule->params();
    if (std::none_of(params.begin(), params.end(), [&](double *p) { return unknown_.contains(p); })) {
        fixed_.emplace_back(rule); // between reference geometry only: PlaneGCS gets nothing to solve
        return;
    }
    rules_.push_back(rule);
    system_.addConstraint(rule);
}


Sketch Model::result() const {
    Sketch out = sketch_;
    for (std::size_t i = 0; i < out.entities.size(); ++i) {
        auto &n = out.entities[i].numbers;
        std::copy_n(values_.begin() + static_cast<std::ptrdiff_t>(offsets_[i]), n.size(), n.begin());
        if (out.entities[i].kind == Kind::arc) {
            const double turns = std::floor((n[3] + std::numbers::pi) / full_turn);
            n[3] -= turns * full_turn;
            n[4] -= turns * full_turn;
        }
    }
    return out;
}


void Model::take(const Sketch &now) {
    for (std::size_t i = 0; i < now.entities.size(); ++i)
        std::copy(now.entities[i].numbers.begin(), now.entities[i].numbers.end(),
                  values_.begin() + static_cast<std::ptrdiff_t>(offsets_[i]));
}


std::string Model::why_not() const {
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


std::vector<std::string> Model::ids_of(GCS::VEC_I tags) const {
    std::sort(tags.begin(), tags.end());
    std::vector<std::string> ids;
    for (int tag : tags)
        if (tag >= 1 && static_cast<std::size_t>(tag) <= sketch_.constraints.size() &&
            (ids.empty() || ids.back() != sketch_.constraints[static_cast<std::size_t>(tag) - 1].id))
            ids.push_back(sketch_.constraints[static_cast<std::size_t>(tag) - 1].id);
    return ids;
}


std::vector<std::string> Model::conflicting() const {
    GCS::VEC_I tags;
    system_.getConflicting(tags);
    return ids_of(tags);
}


std::vector<std::string> Model::unmet() const {
    GCS::VEC_I tags;
    const auto look = [&](GCS::Constraint *rule) {
        if (rule->getTag() > arc_rules && !(std::abs(rule->error()) <= seen_miss))
            tags.push_back(rule->getTag());
    };
    for (auto *rule : rules_)
        look(rule);
    for (const auto &rule : fixed_)
        look(rule.get());
    return ids_of(tags);
}


std::vector<std::string> Model::redundant() const {
    GCS::VEC_I tags;
    system_.getRedundant(tags);
    return ids_of(tags);
}


std::vector<std::string> Model::contradicting() {
    GCS::VEC_I tags;
    for (const auto &rule : fixed_) // between projected geometry only: no step changes its error, and J has no row for it
        if (!(std::abs(rule->error()) <= tolerance))
            tags.push_back(rule->getTag());
    Eigen::SparseMatrix<double> jacobian;
    Eigen::VectorXd residual;
    linearise(jacobian, residual);
    if (const auto left = residual.size() > 0 && residual.allFinite() ? detail::out_of_reach(jacobian, residual) : std::nullopt) {
        const double least = 1e-3 * left->lpNorm<Eigen::Infinity>();
        Eigen::Index row = 0;
        for (auto *rule : rules_)
            if (rule->getTag() >= 0 && std::abs((*left)(row++)) > least)
                tags.push_back(rule->getTag());
    }
    return ids_of(std::move(tags));
}


Eigen::MatrixXd Model::slopes() const {
    const auto columns = static_cast<Eigen::Index>(unknowns_.size());
    std::unordered_map<const double *, Eigen::Index> column;
    for (Eigen::Index j = 0; j < columns; ++j)
        column.emplace(unknowns_[static_cast<std::size_t>(j)], j);
    std::vector<GCS::Constraint *> rows;
    for (auto *rule : rules_)
        if (rule->getTag() >= 0)
            rows.push_back(rule);
    if (rows.empty())
        return {};
    Eigen::MatrixXd transposed = Eigen::MatrixXd::Zero(columns, static_cast<Eigen::Index>(rows.size()));
    for (std::size_t r = 0; r < rows.size(); ++r)
        for (double *param : rows[r]->params()) {
            const auto found = column.find(param);
            if (found != column.end())
                transposed(found->second, static_cast<Eigen::Index>(r)) = rows[r]->grad(param);
        }
    return transposed;
}


Eigen::ColPivHouseholderQR<Eigen::MatrixXd> Model::gradients() const {
    const auto transposed = slopes();
    if (transposed.cols() == 0)
        return {};
    Eigen::ColPivHouseholderQR<Eigen::MatrixXd> qr(transposed);
    qr.setThreshold(1e-9);
    return qr;
}


Eigen::MatrixXd Model::motions() {
    const auto columns = static_cast<Eigen::Index>(unknowns_.size());
    const auto qr = gradients();
    if (qr.cols() == 0)
        return Eigen::MatrixXd::Identity(columns, columns);
    const Eigen::MatrixXd q = qr.householderQ();
    return q.rightCols(columns - qr.rank());
}


std::vector<std::string> Model::independent(int leave) const {
    constexpr double own = 1e-4; // the share of a rule's direction that must be new; geometry from a body is only near where the rules have it
    const auto rows = slopes();
    std::vector<int> tags;
    for (auto *rule : rules_)
        if (const int tag = rule->getTag(); tag >= 0)
            tags.push_back(tag);
    const auto unknowns = static_cast<Eigen::Index>(unknowns_.size());
    Eigen::MatrixXd basis(unknowns, unknowns);
    Eigen::Index rank = 0;
    GCS::VEC_I chosen;
    for (Eigen::Index row = 0; row < rows.cols() && unknowns - rank > leave;) {
        const int tag = tags[static_cast<std::size_t>(row)];
        const auto before = rank;
        bool adds = true;
        for (; row < rows.cols() && tags[static_cast<std::size_t>(row)] == tag; ++row) {
            Eigen::VectorXd way = rows.col(row);
            const double size = way.norm();
            adds = adds && size > 0 && rank < unknowns;
            if (!adds)
                continue;
            way /= size;
            const auto known = basis.leftCols(rank);
            for (int again = 0; again < 2; ++again) // the second time takes away what rounding left
                way -= known * (known.transpose() * way).eval();
            const double left = way.norm();
            adds = left > own;
            if (adds)
                basis.col(rank++) = way / left;
        }
        if (!adds)
            rank = before;
        else if (tag != arc_rules)
            chosen.push_back(tag);
    }
    return ids_of(std::move(chosen));
}


int Model::freedoms() const {
    const auto qr = gradients();
    return static_cast<int>(static_cast<Eigen::Index>(unknowns_.size()) - (qr.cols() == 0 ? 0 : qr.rank()));
}


std::optional<Eigen::MatrixXd> Model::motions_of(std::size_t i, const Eigen::MatrixXd &all) const {
    if (sketch_.entities[i].reference)
        return {};
    const auto first = static_cast<Eigen::Index>(first_unknown_[i]);
    return all.middleRows(first, static_cast<Eigen::Index>(sketch_.entities[i].numbers.size()));
}


std::size_t Model::index_of(const std::string &id) const {
    if (const auto found = places_.find(id); found != places_.end())
        return found->second;
    throw std::logic_error("sketch solver: no entity " + id);
}


void Model::add_entity(const Entity &e) {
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
    case Kind::spline: // nothing to solve: it follows its points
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


void Model::revert() {
    for (auto *rule : rules_)
        rule->revertParams();
}


bool Model::met() const {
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


bool Model::arcs_hold(const Sketch *before) const {
    for (std::size_t i = 0; i < sketch_.entities.size(); ++i) {
        if (sketch_.entities[i].kind != Kind::arc)
            continue;
        const double *n = values_.data() + offsets_[i];
        const double sweep = n[4] - n[3];
        if (!(sweep > 0 && sweep < full_turn))
            return false;
        if (before) {
            const auto &was = before->entities[i].numbers;
            if (!(std::abs(sweep - (was[4] - was[3])) < std::numbers::pi / 2))
                return false;
        }
    }
    return true;
}


Eigen::Index Model::column_of(const double *param) {
    if (column_.empty())
        for (std::size_t j = 0; j < unknowns_.size(); ++j)
            column_.emplace(unknowns_[j], static_cast<Eigen::Index>(j));
    const auto found = column_.find(param);
    return found == column_.end() ? -1 : found->second;
}


void Model::linearise(Eigen::SparseMatrix<double> &jacobian, Eigen::VectorXd &residual) {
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


template <typename Next> bool Model::iterate(const Sketch *before, Next next) {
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

} // namespace sketch::gcs
