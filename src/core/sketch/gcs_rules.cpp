#include "core/sketch/gcs_rules.h"

#include "core/sketch/gcs_model.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sketch::gcs {
namespace {

/** A rule given by a function of its numbers, which returns the error and fills in how it changes with each of them. */
class Rule : public GCS::Constraint {
  public:
    using Error = std::function<double(const std::vector<double> &numbers, std::vector<double> &slopes)>;

    Rule(std::vector<double *> numbers, Error error) : error_(std::move(error)) {
        pvec = std::move(numbers);
        origpvec = pvec;
    }

    void errorgrad(double *err, double *grad, double *param) override {
        std::vector<double> numbers, slopes(pvec.size());
        for (const double *number : pvec)
            numbers.push_back(*number);
        const double error = error_(numbers, slopes);
        if (err)
            *err = error;
        if (!grad)
            return;
        *grad = 0;
        for (std::size_t i = 0; i < pvec.size(); ++i)
            if (pvec[i] == param)
                *grad += slopes[i];
    }

  private:
    Error error_;
};

/**
 * How far a point is to the left of a line, from the numbers of the line, the point and a value to compare with; the value has the
 * slope -1. Nothing for a line without a length.
 */
std::optional<double> away_from(const std::vector<double> &n, std::vector<double> &slopes) {
    const double x = n[2] - n[0], y = n[3] - n[1], size = std::hypot(x, y), u = n[4] - n[0], v = n[5] - n[1];
    if (!(size > 0))
        return {};
    const double along = (x * u + y * v) / (size * size); // how far along the line the point is, of 1
    slopes = {(1 - along) * y / size, (along - 1) * x / size, along * y / size, -along * x / size, -y / size, x / size, -1};
    return (x * v - y * u) / size;
}

} // namespace

bool left_of(const GCS::Line &line, const GCS::Point &point) {
    return (*line.p2.x - *line.p1.x) * (*point.y - *line.p1.y) - (*line.p2.y - *line.p1.y) * (*point.x - *line.p1.x) >= 0;
}

GCS::Constraint *tangent(GCS::Line &line, GCS::Circle &circle, std::optional<GCS::Point> joined) {
    if (joined)
        return new GCS::ConstraintPerpendicular(line.p1, line.p2, circle.center, *joined);
    return new GCS::ConstraintP2LDistance(circle.center, line, circle.rad, left_of(line, circle.center));
}

GCS::Constraint *tangent(GCS::Circle &a, GCS::Circle &b, std::optional<GCS::Point> joined) {
    if (joined)
        return new GCS::ConstraintPointOnLine(b.center, a.center, *joined);
    const double apart = std::hypot(*b.center.x - *a.center.x, *b.center.y - *a.center.y);
    return new GCS::ConstraintTangentCircumf(a.center, b.center, a.rad, b.rad, apart < *a.rad || apart < *b.rad);
}

std::array<GCS::Constraint *, 2> halfway(const GCS::Point &a, const GCS::Point &b, const GCS::Point &middle) {
    const std::vector<double> halves{0.5, 0.5};
    return {new GCS::ConstraintCenterOfGravity({middle.x, a.x, b.x}, halves),
            new GCS::ConstraintCenterOfGravity({middle.y, a.y, b.y}, halves)};
}

GCS::Constraint *overall_length(const GCS::Circle &a, const GCS::Circle &b, double *value) {
    return new Rule({a.center.x, a.center.y, b.center.x, b.center.y, a.rad, b.rad, value},
                    [](const std::vector<double> &n, std::vector<double> &slopes) {
                        const double x = n[2] - n[0], y = n[3] - n[1], apart = std::hypot(x, y);
                        if (apart > 0)
                            slopes = {-x / apart, -y / apart, x / apart, y / apart, 1, 1, -1};
                        return apart + n[4] + n[5] - n[6];
                    });
}

GCS::Constraint *major_diameter(const GCS::Ellipse &ellipse, double *value) {
    return new Rule({ellipse.center.x, ellipse.center.y, ellipse.focus1.x, ellipse.focus1.y, ellipse.radmin, value},
                    [](const std::vector<double> &n, std::vector<double> &slopes) {
                        const double x = n[2] - n[0], y = n[3] - n[1], half = std::hypot(x, y, n[4]);
                        if (half > 0)
                            slopes = {-2 * x / half, -2 * y / half, 2 * x / half, 2 * y / half, 2 * n[4] / half, -1};
                        return 2 * half - n[5];
                    });
}

GCS::Constraint *arc_length(const GCS::Arc &arc, double *value) {
    return new Rule({arc.rad, arc.startAngle, arc.endAngle, value}, [](const std::vector<double> &n, std::vector<double> &slopes) {
        slopes = {n[2] - n[1], -n[0], n[0], -1};
        return n[0] * (n[2] - n[1]) - n[3];
    });
}

GCS::Constraint *to_left(const GCS::Line &line, const GCS::Point &point, double *value) {
    return new Rule({line.p1.x, line.p1.y, line.p2.x, line.p2.y, point.x, point.y, value},
                    [](const std::vector<double> &n, std::vector<double> &slopes) { return away_from(n, slopes).value_or(0) - n[6]; });
}

// trace: R-WOOD-013.C2
GCS::Constraint *across_the_axis(const GCS::Line &axis, const GCS::Point &point, double *value) {
    const double side = left_of(axis, point) ? 1 : -1; // it stays where it was drawn
    return new Rule({axis.p1.x, axis.p1.y, axis.p2.x, axis.p2.y, point.x, point.y, value},
                    [side](const std::vector<double> &n, std::vector<double> &slopes) {
                        const auto away = away_from(n, slopes);
                        if (!away)
                            return -n[6];
                        for (double &slope : slopes)
                            slope *= 2 * side;
                        slopes[6] = -1;
                        return 2 * side * *away - n[6];
                    });
}

GCS::Constraint *across(const GCS::Line &line, const GCS::Point &a, const GCS::Point &b) {
    return new Rule({line.p1.x, line.p1.y, line.p2.x, line.p2.y, a.x, a.y, b.x, b.y},
                    [](const std::vector<double> &n, std::vector<double> &slopes) {
                        const double size = std::hypot(n[2] - n[0], n[3] - n[1]);
                        if (!(size > 0))
                            return 0.0;
                        const double x = (n[2] - n[0]) / size, y = (n[3] - n[1]) / size, u = n[6] - n[4], v = n[7] - n[5];
                        const double along = x * u + y * v, dx = (u - along * x) / size, dy = (v - along * y) / size;
                        slopes = {-dx, -dy, dx, dy, -x, -y, x, y};
                        return along;
                    });
}

GCS::Constraint *same_way(double *a, double *b) {
    return new Rule({a, b}, [](const std::vector<double> &n, std::vector<double> &slopes) {
        const double apart = n[0] - n[1];
        slopes = {std::cos(apart), -std::cos(apart)};
        return std::sin(apart);
    });
}

GCS::Constraint *mirrored_way(double *a, double *b, const GCS::Line &line) {
    return new Rule({a, b, line.p1.x, line.p1.y, line.p2.x, line.p2.y}, [](const std::vector<double> &n, std::vector<double> &slopes) {
        const double x = n[4] - n[2], y = n[5] - n[3], size = x * x + y * y;
        const double apart = n[0] + n[1] - 2 * std::atan2(y, x), steep = std::cos(apart);
        if (size > 0)
            slopes = {steep, steep, -2 * steep * y / size, 2 * steep * x / size, 2 * steep * y / size, -2 * steep * x / size};
        return std::sin(apart);
    });
}

namespace {

/**
 * Every constraint type that a sketch holds (the names are those of sketch.cpp's types()). Adding one: an enumerator here,
 * its name in `names`, and a `case` in Translation::add() with its own member function. A type left out of the `switch`
 * does not compile (-Wswitch, an error in this project), and `names` must be as long as the enumeration.
 */
enum class Type {
    coincident, horizontal, vertical, parallel, perpendicular, tangent, equal, symmetric, midpoint, concentric,
    collinear, on, lock, length, horizontal_distance, vertical_distance, distance, radius, diameter, angle,
    overall_length, major_diameter, minor_diameter, offset, arc_length, turning_diameter,
    last_ // not a type: the count
};

struct TypeName {
    std::string_view name;
    Type type;
};

constexpr TypeName names[]{
    {"coincident", Type::coincident}, {"horizontal", Type::horizontal}, {"vertical", Type::vertical},
    {"parallel", Type::parallel}, {"perpendicular", Type::perpendicular}, {"tangent", Type::tangent},
    {"equal", Type::equal}, {"symmetric", Type::symmetric}, {"midpoint", Type::midpoint},
    {"concentric", Type::concentric}, {"collinear", Type::collinear}, {"on", Type::on}, {"lock", Type::lock},
    {"length", Type::length}, {"horizontal_distance", Type::horizontal_distance},
    {"vertical_distance", Type::vertical_distance}, {"distance", Type::distance}, {"radius", Type::radius},
    {"diameter", Type::diameter}, {"angle", Type::angle}, {"overall_length", Type::overall_length},
    {"major_diameter", Type::major_diameter}, {"minor_diameter", Type::minor_diameter}, {"offset", Type::offset},
    {"arc_length", Type::arc_length}, {"turning_diameter", Type::turning_diameter},
};
static_assert(std::size(names) == static_cast<std::size_t>(Type::last_), "every constraint type has a name");

/** One constraint on its way into a Model: its references sorted, its value placed, its rules added with its tag. */
class Translation {
  public:
    Translation(Model &model, const Constraint &c, int tag) : m_(model), c_(c), tag_(tag), refs_(c.refs) {
        // The references, sorted the way problem() reads them: points, then lines, circles, arcs and ellipses.
        if (c.type != "offset")
            std::stable_sort(refs_.begin(), refs_.end(), [&](const Ref &a, const Ref &b) {
                return *shape_of(m_.sketch(), a) < *shape_of(m_.sketch(), b);
            });
    }

    void add(Type type) {
        if (type != Type::offset && c_.value)
            value_ = m_.constant(*c_.value);
        switch (type) {
        case Type::coincident: same_point(m_.point_of(refs_[0]), m_.point_of(refs_[1])); break;
        case Type::horizontal: aligned(true); break;
        case Type::vertical: aligned(false); break;
        case Type::parallel: rule(new GCS::ConstraintParallel(m_.line(refs_[0]), m_.line(refs_[1]))); break;
        case Type::perpendicular: rule(new GCS::ConstraintPerpendicular(m_.line(refs_[0]), m_.line(refs_[1]))); break;
        case Type::tangent: tangent_rule(); break;
        case Type::equal: equal_rule(); break;
        case Type::symmetric: symmetric(); break;
        case Type::midpoint: midpoint(); break;
        case Type::concentric: same_point(m_.circle(refs_[0]).center, m_.circle(refs_[1]).center); break;
        case Type::collinear: collinear(); break;
        case Type::on: on(); break;
        case Type::lock: lock(); break;
        case Type::length: {
            auto &l = m_.line(refs_[0]);
            rule(new GCS::ConstraintP2PDistance(l.p1, l.p2, value_));
            break;
        }
        case Type::horizontal_distance: signed_distance(true); break;
        case Type::vertical_distance: signed_distance(false); break;
        case Type::distance: distance(); break;
        case Type::radius: equal(m_.circle(refs_[0]).rad, value_); break;
        case Type::diameter: equal(m_.circle(refs_[0]).rad, value_, 0.5); break;
        case Type::angle: angle(); break;
        case Type::overall_length: rule(overall_length(m_.circle(refs_[0]), m_.circle(refs_[1]), value_)); break;
        case Type::major_diameter: rule(major_diameter(m_.ellipse(refs_[0]), value_)); break;
        case Type::minor_diameter: equal(m_.ellipse(refs_[0]).radmin, value_, 0.5); break;
        case Type::turning_diameter: rule(across_the_axis(m_.line(refs_[1]), m_.point_of(refs_[0]), value_)); break;
        case Type::arc_length: rule(arc_length(m_.arc(refs_[0]), value_)); break;
        case Type::offset: offset(); break;
        case Type::last_: break;
        }
    }

  private:
    Shape shape(std::size_t i) const { return *shape_of(m_.sketch(), refs_[i]); }
    void rule(GCS::Constraint *r) { m_.add(r, tag_); }
    void equal(double *a, double *b, double ratio = 1) { rule(new GCS::ConstraintEqual(a, b, ratio)); }
    void same_point(GCS::Point a, GCS::Point b) {
        equal(a.x, b.x);
        equal(a.y, b.y);
    }

    void aligned(bool horizontal) {
        auto a = refs_.size() == 1 ? m_.line(refs_[0]).p1 : m_.point_of(refs_[0]);
        auto b = refs_.size() == 1 ? m_.line(refs_[0]).p2 : m_.point_of(refs_[1]);
        if (horizontal)
            equal(a.y, b.y);
        else
            equal(a.x, b.x);
    }

    void tangent_rule() {
        if (shape(1) == Shape::spline) {
            // the curve takes the direction by itself: see spline.h
        } else if (shape(0) == Shape::line && shape(1) == Shape::ellipse) {
            rule(new GCS::ConstraintEllipseTangentLine(m_.line(refs_[0]), m_.ellipse(refs_[1])));
        } else {
            const auto joined = joint(m_.sketch(), refs_[0].entity, refs_[1].entity);
            const auto at = joined ? std::optional(m_.point_of({refs_[0].entity, joined->first})) : std::nullopt;
            rule(shape(0) == Shape::line ? tangent(m_.line(refs_[0]), m_.circle(refs_[1]), at)
                                         : tangent(m_.circle(refs_[0]), m_.circle(refs_[1]), at));
        }
    }

    void equal_rule() {
        if (shape(0) == Shape::line)
            rule(new GCS::ConstraintEqualLineLength(m_.line(refs_[0]), m_.line(refs_[1])));
        else
            equal(m_.circle(refs_[0]).rad, m_.circle(refs_[1]).rad);
    }

    void symmetric() {
        if (refs_.size() == 3 && shape(0) == Shape::line) { // the line comes first, then its two shapes
            mirrored(m_.line(refs_[0]), refs_[1], refs_[2]);
            return;
        }
        auto a = m_.point_of(refs_[0]);
        auto b = m_.point_of(refs_[1]);
        if (shape(2) == Shape::point) {
            for (auto *r : halfway(a, b, m_.point_of(refs_[2])))
                rule(r);
        } else {
            mirror_point(a, b, m_.line(refs_[2]));
        }
    }

    void midpoint() {
        auto p = m_.point_of(refs_[0]);
        rule(new GCS::ConstraintPointOnPerpBisector(p, m_.line(refs_[1])));
        rule(new GCS::ConstraintPointOnLine(p, m_.line(refs_[1])));
    }

    void collinear() {
        auto &a = m_.line(refs_[0]);
        auto &b = m_.line(refs_[1]);
        rule(new GCS::ConstraintPointOnLine(b.p1, a));
        rule(new GCS::ConstraintPointOnLine(b.p2, a));
    }

    void on() {
        auto p = m_.point_of(refs_[0]);
        if (shape(1) == Shape::line)
            rule(new GCS::ConstraintPointOnLine(p, m_.line(refs_[1])));
        else if (shape(1) == Shape::ellipse)
            rule(new GCS::ConstraintPointOnEllipse(p, m_.ellipse(refs_[1])));
        else
            rule(new GCS::ConstraintP2PDistance(p, m_.circle(refs_[1]).center, m_.circle(refs_[1]).rad));
    }

    void lock() {
        std::vector<double *> held;
        if (refs_[0].spot == Spot::whole) {
            held = m_.numbers_of(refs_[0]);
        } else {
            auto p = m_.point_of(refs_[0]);
            held = {p.x, p.y};
        }
        for (std::size_t k = 0; k < held.size(); ++k) {
            equal(held[k], m_.constant(c_.locked[k]));
            if (tag_ >= 0)
                m_.pin(held[k], c_.locked[k]);
        }
    }

    /** From the first to the second, or of one line or long axis from the x axis. */
    void angle() {
        if (c_.turned == 1 || c_.turned == 2) // one way is turned round
            value_ = m_.constant(*c_.value + std::numbers::pi);
        if (shape(0) == Shape::point) {
            auto from = m_.point_of(c_.refs[0]), to = m_.point_of(c_.refs[1]);
            rule(new GCS::ConstraintP2PAngle(from, to, value_));
        } else if (shape(0) == Shape::ellipse)
            rule(new GCS::ConstraintP2PAngle(m_.ellipse(refs_[0]).center, m_.ellipse(refs_[0]).focus1, value_));
        else if (refs_.size() == 1)
            rule(new GCS::ConstraintP2PAngle(m_.line(refs_[0]).p1, m_.line(refs_[0]).p2, value_));
        else
            rule(new GCS::ConstraintL2LAngle(m_.line(c_.refs[0]), m_.line(c_.refs[1]), value_));
    }

    /** Along x or along y between two points or the ends of a line, or from the origin, signed: the given order is kept. */
    void signed_distance(bool horizontal) {
        if (refs_.size() == 1 && shape(0) == Shape::point) {
            const auto p = m_.point_of(refs_[0]);
            const auto from = base_of(c_);
            const std::size_t axis = horizontal ? 0 : 1;
            if (from[axis] == 0)
                equal(horizontal ? p.x : p.y, value_);
            else
                rule(new GCS::ConstraintDifference(m_.constant(from[axis]), horizontal ? p.x : p.y, value_));
            return;
        }
        auto a = refs_.size() == 1 ? m_.line(refs_[0]).p1 : m_.point_of(c_.refs[0]);
        auto b = refs_.size() == 1 ? m_.line(refs_[0]).p2 : m_.point_of(c_.refs[1]);
        if (horizontal)
            rule(new GCS::ConstraintDifference(a.x, b.x, value_));
        else
            rule(new GCS::ConstraintDifference(a.y, b.y, value_));
    }

    /** The place from which a distance of one item counts, which nothing moves. */
    GCS::Point base() {
        const auto from = base_of(c_);
        GCS::Point p;
        p.x = m_.constant(from[0]);
        p.y = m_.constant(from[1]);
        return p;
    }

    void distance() {
        const bool alone = refs_.size() == 1; // from the origin
        auto p = alone ? base() : m_.point_of(refs_[0]);
        const std::size_t other = alone ? 0 : 1;
        if (shape(other) == Shape::point) {
            auto q = m_.point_of(refs_[other]);
            if (*value_ == 0)
                same_point(p, q);
            else
                rule(new GCS::ConstraintP2PDistance(p, q, value_));
        } else if (shape(other) == Shape::line) {
            auto &l = m_.line(refs_[other]);
            if (*value_ == 0)
                rule(new GCS::ConstraintPointOnLine(p, l));
            else
                rule(new GCS::ConstraintP2LDistance(p, l, value_, left_of(l, p)));
        } else if (*value_ == 0) {
            rule(new GCS::ConstraintP2PDistance(p, m_.circle(refs_[1]).center, m_.circle(refs_[1]).rad));
        } else {
            rule(new GCS::ConstraintP2CDistance(p, m_.circle(refs_[1]), value_));
        }
    }

    /** Copies that stay at a distance: with a value above 0 the second of a pair is on the left of the first, or larger. */
    void offset() {
        double *value = m_.constant(*c_.value);
        for (std::size_t i = 0; i + 1 < c_.refs.size(); i += 2) {
            const auto &from = c_.refs[i], &copy = c_.refs[i + 1];
            const bool straight = m_.sketch().find(from.entity)->kind == Kind::line;
            if (from.spot != Spot::whole) { // an end, which stays beside the other one's
                auto &l = m_.line(from);
                auto a = m_.point_of(from), b = m_.point_of(copy);
                if (straight)
                    rule(across(l, a, b));
                else
                    rule(same_way(m_.angle(from), m_.angle(copy)));
            } else if (straight) {
                auto &l = m_.line(from);
                auto &other = m_.line(copy);
                rule(to_left(l, other.p1, value));
                rule(to_left(l, other.p2, value));
            } else {
                auto &a = m_.circle(from);
                auto &b = m_.circle(copy);
                same_point(a.center, b.center);
                rule(new GCS::ConstraintDifference(a.rad, b.rad, value));
            }
        }
    }

    /** A point and its mirror image. */
    void mirror_point(GCS::Point a, GCS::Point b, GCS::Line &axis) {
        rule(across(axis, a, b));
        rule(new GCS::ConstraintMidpointOnLine(a, b, axis.p1, axis.p2));
    }

    /** A circle, arc or ellipse and its mirror image. */
    void mirrored(GCS::Line &axis, const Ref &from, const Ref &copy) {
        const auto kind = m_.sketch().find(from.entity)->kind;
        if (kind == Kind::ellipse) {
            auto &a = m_.ellipse(from);
            auto &b = m_.ellipse(copy);
            mirror_point(a.center, b.center, axis);
            mirror_point(a.focus1, b.focus1, axis);
            equal(a.radmin, b.radmin);
            return;
        }
        mirror_point(m_.circle(from).center, m_.circle(copy).center, axis);
        equal(m_.circle(from).rad, m_.circle(copy).rad);
        if (kind == Kind::arc) { // which runs the other way
            auto &a = m_.arc(from);
            auto &b = m_.arc(copy);
            rule(mirrored_way(a.startAngle, b.endAngle, axis));
            rule(mirrored_way(a.endAngle, b.startAngle, axis));
        }
    }

    Model &m_;
    const Constraint &c_;
    int tag_;
    std::vector<Ref> refs_;
    double *value_ = nullptr;
};

} // namespace

void add_rules(Model &model, const Constraint &c, int tag) {
    const auto found = std::find_if(std::begin(names), std::end(names), [&](const TypeName &n) { return n.name == c.type; });
    if (found == std::end(names))
        throw std::logic_error("sketch solver: no rules for the constraint type " + c.type);
    Translation(model, c, tag).add(found->type);
}

} // namespace sketch::gcs
