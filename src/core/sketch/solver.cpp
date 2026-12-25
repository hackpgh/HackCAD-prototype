// Solving, analysing and dragging, on a Model of PlaneGCS's.
#include "core/sketch/solver.h"

#include "core/sketch/freedom.h"
#include "core/sketch/gcs_model.h"
#include "core/sketch/missing.h"

#include <Eigen/Core>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace sketch {

using gcs::Model;

namespace {

void count(const Sketch &sketch, bool dense) {
    auto &so_far = effort();
    ++so_far.solves;
    if (dense)
        so_far.largest = std::max(so_far.largest, sketch.entities.size());
}

} // namespace

Effort &effort() {
    thread_local Effort so_far;
    return so_far;
}

Solution solve(const Sketch &sketch) {
    count(sketch, true);
    if (auto found = problem(sketch))
        return {Status::rejected, sketch, *found};
    Model model(sketch, 0);
    model.start();
    if (!model.solve(nullptr))
        return {Status::failed, sketch, model.why_not()};
    return {Status::solved, model.result(), {}};
}

Solution solve_quick(const Sketch &sketch) {
    count(sketch, false);
    if (auto found = problem(sketch))
        return {Status::rejected, sketch, *found};
    Model model(sketch, 0);
    if (!model.newton(nullptr))
        return {Status::failed, sketch, {}};
    return {Status::solved, model.result(), {}};
}

Solution solve_patiently(const Sketch &sketch) {
    count(sketch, false);
    if (auto found = problem(sketch))
        return {Status::rejected, sketch, *found};
    Model model(sketch, 0);
    std::vector<std::string> fighting;
    if (!model.patient(fighting))
        return {Status::failed, sketch, {}, std::move(fighting)};
    return {Status::solved, model.result(), {}};
}

std::vector<std::string> unmet(const Sketch &sketch) { return problem(sketch) ? std::vector<std::string>{} : Model(sketch, 0).unmet(); }

std::vector<std::string> contradicting(const Sketch &sketch) {
    count(sketch, false);
    return problem(sketch) ? std::vector<std::string>{} : Model(sketch, 0).contradicting();
}

Analysis analyse(const Sketch &sketch) { return analyse(sketch, {}).analysis; }

std::vector<std::string> independent(const Sketch &sketch, int leave) {
    count(sketch, true);
    return problem(sketch) ? std::vector<std::string>{} : Model(sketch, 0).independent(leave);
}

int freedoms(const Sketch &sketch) {
    count(sketch, true);
    return problem(sketch) ? 0 : Model(sketch, 0).freedoms();
}

Report analyse(const Sketch &sketch, const std::vector<Figure> &figures) {
    count(sketch, true);
    Report report;
    Analysis &out = report.analysis;
    report.figures.resize(figures.size());
    if (auto found = problem(sketch)) {
        out.reason = *found;
        return report;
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
        if (e.kind == Kind::spline) { // after the others
            out.entities.push_back(std::move(entity));
            continue;
        }
        if (const auto mine = moves ? model.motions_of(i, all) : std::nullopt)
            entity.directions = detail::directions(e.kind, e.numbers, *mine);
        entity.free = !entity.directions.empty();
        out.entities.push_back(std::move(entity));
    }
    for (std::size_t i = 0; i < sketch.entities.size(); ++i)
        for (const auto &id : sketch.entities[i].through)
            for (const auto &point : out.entities)
                if (point.entity == id && point.free)
                    out.entities[i].free = true;
    out.state = !out.conflicting.empty() ? State::conflict : out.freedoms == 0 ? State::defined : State::free;
    if (!figures.empty() && all.cols() > 0)
        detail::describe(report, model, all, figures);
    return report;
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
    Pull hard, nearby, soft;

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
        if (!in.nearby.model)
            in.nearby = in.pull(GCS::DefaultTemporaryConstraint, 1);
        if (!in.step(in.nearby, x, y)) {
            if (!in.soft.model)
                in.soft = in.pull(GCS::DefaultTemporaryConstraint, 2);
            if (!in.step(in.soft, x, y))
                return {Status::failed, in.current, in.soft.model->why_not()};
        }
    }
    in.follow(in.hard);
    in.follow(in.nearby);
    in.follow(in.soft);
    return {Status::solved, in.current, {}};
}

const Sketch &Drag::sketch() const { return inside_->current; }

} // namespace sketch
