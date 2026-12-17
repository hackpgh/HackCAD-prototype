#include "core/sketch/missing.h"

#include "core/sketch/freedom.h"
#include "core/sketch/outlines.h"

#include <Eigen/Dense>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sketch::detail {
namespace {

/** A quantity whose slope has less than this share in the motions that are left is fixed. */
constexpr double negligible = 1e-6;

/** How a quantity changes with the numbers of the sketch; it names few of them. */
using Slope = std::vector<std::pair<Eigen::Index, double>>;

/** A straight way from one point to another, each by the row of its x. */
struct Way {
    Eigen::Index from, to;
    Eigen::Vector2d unit;
};

class Describer {
  public:
    Describer(Report &report, const gcs::Model &model, const Eigen::MatrixXd &all, const std::vector<Figure> &figures)
        : report_(report), sketch_(model.sketch()), all_(all), figures_(figures) {
        Sets hung;
        for (const auto &rule : sketch_.constraints)
            for (const auto &ref : rule.refs)
                if (!find(ref.entity).reference && !find(rule.refs[0].entity).reference)
                    hung.join(ref.entity, rule.refs[0].entity);
        for (const auto &rule : sketch_.constraints) // two that hang on one projected entity do not hang on each other, but may be tied over it
            for (std::size_t i = 1; i < rule.refs.size(); ++i)
                if (!find(rule.refs[i].entity).reference && !find(rule.refs[i - 1].entity).reference)
                    hung.join(rule.refs[i].entity, rule.refs[i - 1].entity);
        for (std::size_t i = 0; i < sketch_.entities.size(); ++i) {
            const auto &entity = sketch_.entities[i];
            rows_.emplace(entity.id, model.row_of(i));
            places_.emplace(entity.id, i);
            if (!entity.reference)
                ++members_[part_[entity.id] = hung.root(entity.id)];
        }
    }

    void run() {
        for (std::size_t i = 0; i < figures_.size(); ++i)
            report_.figures[i].directions = ways(figures_[i]);
        for (const auto what : {Quantity::width, Quantity::height, Quantity::length, Quantity::diameter, Quantity::radius, Quantity::angle, Quantity::position})
            for (std::size_t i = 0; i < figures_.size(); ++i)
                look(what, i);
        // What none of those says, such as the edges of a rectangle with round corners that its width leaves free.
        for (std::size_t i = 0; i < figures_.size(); ++i)
            for (const auto &id : figures_[i].entities)
                for (const auto what : {Quantity::length, Quantity::angle})
                    of_entity(what, i, find(id));
    }

  private:
    const Entity &find(const std::string &id) const { return *sketch_.find(id); }
    Eigen::Index row(const std::string &id) const { return rows_.at(id); }

    /** The row of a point's x. */
    Eigen::Index row(const Ref &point) const {
        const auto kind = find(point.entity).kind;
        const auto first = row(point.entity);
        if (kind == Kind::line)
            return first + (point.spot == Spot::end ? 2 : 0);
        if (kind == Kind::arc && point.spot != Spot::center)
            return first + (point.spot == Spot::start ? 5 : 7);
        return first;
    }

    // --- how shapes move as a whole

    /** A change of the numbers of a figure: what each entity does to its points, and to the angles of arcs. */
    struct Change {
        std::vector<Eigen::Index> rows;
        Shifts shift;
        Eigen::VectorXd turn;
    };

    Change change_of(const Figure &figure) const {
        std::vector<Eigen::Index> rows;
        std::vector<double> x, y, turn;
        const auto point = [&](Eigen::Index first, double px, double py) {
            rows.insert(rows.end(), {first, first + 1});
            x.insert(x.end(), {1, 0});
            y.insert(y.end(), {0, 1});
            turn.insert(turn.end(), {-py, px});
        };
        const auto number = [&](Eigen::Index at, double turned) {
            rows.push_back(at);
            x.push_back(0);
            y.push_back(0);
            turn.push_back(turned);
        };
        for (const auto &id : figure.entities) {
            const auto &entity = find(id);
            const auto &n = entity.numbers;
            const auto first = row(id);
            if (entity.kind == Kind::spline)
                continue;
            point(first, n[0], n[1]);
            if (entity.kind == Kind::line || entity.kind == Kind::ellipse)
                point(first + 2, n[2], n[3]);
            if (entity.kind == Kind::circle)
                number(first + 2, 0);
            if (entity.kind == Kind::ellipse)
                number(first + 4, 0);
            if (entity.kind == Kind::arc) {
                number(first + 2, 0);
                number(first + 3, 1);
                number(first + 4, 1);
                for (const std::size_t end : {3U, 4U})
                    point(first + (end == 3 ? 5 : 7), n[0] + n[2] * std::cos(n[end]), n[1] + n[2] * std::sin(n[end]));
            }
        }
        const auto vector = [](const std::vector<double> &from) -> Eigen::VectorXd { return Eigen::Map<const Eigen::VectorXd>(from.data(), static_cast<Eigen::Index>(from.size())); };
        return {std::move(rows), {vector(x), vector(y)}, vector(turn)};
    }

    std::vector<Freedom> ways(const Figure &figure) const {
        std::vector<Freedom> found;
        if (figure.entities.size() == 1) { // worked out with the state of the entity
            for (const auto &one : report_.analysis.entities[places_.at(figure.entities[0])].directions)
                if (one.kind != Freedom::Kind::resize)
                    found.push_back(one);
            return found;
        }
        const auto change = change_of(figure);
        const Eigen::MatrixXd mine = all_(change.rows, Eigen::placeholders::all);
        if (mine.norm() <= negligible)
            return found;
        const auto at = position(sketch_, figure.anchor).value();
        const Eigen::Vector2d nearby(at[0], at[1]);
        // All that hangs together: the motions are orthonormal there, so they are a basis as they are.
        if (members_.at(part_.at(figure.entities[0])) == figure.entities.size())
            return rigid([&](const Eigen::VectorXd &v) -> Eigen::VectorXd { return v - mine * (mine.transpose() * v); }, change.shift, change.turn, nearby, 3);
        Eigen::ColPivHouseholderQR<Eigen::MatrixXd> qr(mine);
        qr.setThreshold(negligible);
        const Eigen::MatrixXd basis = qr.householderQ() * Eigen::MatrixXd::Identity(mine.rows(), qr.rank());
        return rigid([&](const Eigen::VectorXd &v) -> Eigen::VectorXd { return v - basis * (basis.transpose() * v); }, change.shift, change.turn, nearby, 3);
    }

    // --- what is missing

    /** Takes a quantity as fixed: true when that leaves fewer freedoms. Only what hangs together is compared. */
    bool fix(const std::string &entity, const Slope &slope) {
        auto &known = fixed_[part_.at(entity)];
        double size = 0;
        for (const auto &one : slope)
            size += one.second * one.second;
        if (!(size > 0))
            return false;
        Eigen::RowVectorXd left = Eigen::RowVectorXd::Zero(all_.cols());
        for (const auto &[at, by] : slope)
            left += by / std::sqrt(size) * all_.row(at);
        for (int again = 0; again < 2; ++again) // the second time for what rounding left of the first
            for (const auto &one : known)
                left -= left.dot(one) * one;
        const double rest = left.norm();
        if (rest <= negligible)
            return false;
        known.push_back(left / rest);
        return true;
    }

    void add(Quantity what, std::size_t figure, std::string entity) { report_.missing.push_back({what, figure, std::move(entity)}); }

    Way way(const Ref &from, const Ref &to) const {
        const auto a = position(sketch_, from).value(), b = position(sketch_, to).value();
        const Eigen::Vector2d along(b[0] - a[0], b[1] - a[1]);
        return {row(from), row(to), along / std::max(1e-12, along.norm())};
    }
    static Slope along(const Way &w) { return {{w.from, -w.unit.x()}, {w.from + 1, -w.unit.y()}, {w.to, w.unit.x()}, {w.to + 1, w.unit.y()}}; }
    static Slope across(const Way &w) { return {{w.from, w.unit.y()}, {w.from + 1, -w.unit.x()}, {w.to, -w.unit.y()}, {w.to + 1, w.unit.x()}}; }
    Way line(const std::string &id) const { return way({id, Spot::start}, {id, Spot::end}); }

    /** How far apart the middles of two edges are, along a third one. */
    Slope between(const std::string &one, const std::string &other, const Eigen::Vector2d &along) const {
        Slope slope;
        for (const auto &[id, sign] : {std::pair(one, -0.5), std::pair(other, 0.5)})
            for (const Eigen::Index end : {0, 2})
                for (const Eigen::Index axis : {0, 1})
                    slope.emplace_back(row(id) + end + axis, sign * along(axis));
        return slope;
    }

    void look(Quantity what, std::size_t i) {
        const auto &figure = figures_[i];
        const bool is_rectangle = figure.form == Figure::Form::rectangle;
        if (what == Quantity::position) {
            place(figure.anchor, i, {});
            for (const auto &id : figure.entities)
                for_points(find(id), [&](const Ref &point) { place(point, i, id); });
            return;
        }
        if (is_rectangle && (what == Quantity::width || what == Quantity::height)) {
            const auto &s = figure.sides; // top, bottom, left, right
            const bool wide = what == Quantity::width;
            if (fix(s[0], wide ? between(s[2], s[3], line(s[1]).unit) : between(s[1], s[0], line(s[3]).unit)))
                add(what, i, {});
            return;
        }
        if (is_rectangle && what == Quantity::length && std::any_of(figure.entities.begin(), figure.entities.end(), [&](const std::string &id) { return find(id).kind == Kind::arc; }))
            return; // its radius comes first; the rest at the end
        for (const auto &id : figure.entities)
            of_entity(what, i, find(id));
    }

    template <typename Each> static void for_points(const Entity &entity, Each each) {
        if (entity.kind == Kind::spline)
            return;
        if (entity.kind == Kind::point)
            each(Ref{entity.id, Spot::whole});
        else if (entity.kind == Kind::line || entity.kind == Kind::arc)
            each(Ref{entity.id, Spot::start});
        else
            each(Ref{entity.id, Spot::center});
    }

    void of_entity(Quantity what, std::size_t i, const Entity &entity) {
        const auto first = entity.kind == Kind::spline ? 0 : row(entity.id);
        const auto &id = entity.id;
        bool found = false;
        if (entity.kind == Kind::line && what == Quantity::length)
            found = fix(id, along(line(id)));
        else if (entity.kind == Kind::line && what == Quantity::angle)
            found = fix(id, across(line(id)));
        else if ((entity.kind == Kind::circle && what == Quantity::diameter) || (entity.kind == Kind::arc && what == Quantity::radius))
            found = fix(id, {{first + 2, 1}});
        else if (entity.kind == Kind::arc && what == Quantity::angle) { // where it begins and where it ends are one thing
            found = fix(id, {{first + 3, 1}});
            found = fix(id, {{first + 4, 1}}) || found;
        } else if (entity.kind == Kind::ellipse && what == Quantity::width)
            found = fix(id, {{first + 4, 1}});
        else if (entity.kind == Kind::ellipse && (what == Quantity::length || what == Quantity::angle)) {
            const Eigen::Vector2d axis(entity.numbers[2] - entity.numbers[0], entity.numbers[3] - entity.numbers[1]);
            const Way w{first, first + 2, axis.normalized()};
            found = fix(id, what == Quantity::length ? along(w) : across(w));
        }
        if (found)
            add(what, i, id);
    }

    /** The place of a point: one thing, or only the half of it that is free. */
    void place(const Ref &point, std::size_t i, const std::string &entity) {
        const auto at = row(point);
        const auto &known = fixed_[part_.at(point.entity)];
        Eigen::MatrixXd left(2, all_.cols());
        left << all_.row(at), all_.row(at + 1);
        for (int again = 0; again < 2; ++again)
            for (const auto &one : known)
                left -= (left * one.transpose()) * one;
        const bool x = fix(point.entity, {{at, 1}}), y = fix(point.entity, {{at + 1, 1}});
        if (!x && !y)
            return;
        const double sideways = left.row(0).norm(), up = left.row(1).norm();
        add(x && y                      ? Quantity::position
            : up <= negligible          ? Quantity::horizontal_position
            : sideways <= negligible    ? Quantity::vertical_position
                                        : Quantity::position,
            i, entity);
    }

    Report &report_;
    const Sketch &sketch_;
    const Eigen::MatrixXd &all_;
    const std::vector<Figure> &figures_;
    std::map<std::string, Eigen::Index, std::less<>> rows_;
    std::map<std::string, std::size_t> places_;
    std::map<std::string, std::string> part_;    // the name of all that an entity hangs together with
    std::map<std::string, std::size_t> members_; // how many entities that is
    std::map<std::string, std::vector<Eigen::RowVectorXd>> fixed_; // the quantities taken as fixed, orthonormal
};

} // namespace

void describe(Report &report, const gcs::Model &model, const Eigen::MatrixXd &all, const std::vector<Figure> &figures) {
    Describer(report, model, all, figures).run();
}

} // namespace sketch::detail
