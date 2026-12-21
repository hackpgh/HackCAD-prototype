#include "core/kernel/shape_words.h"

#include "core/kernel/inside.h"

#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_Ellipse.hxx>
#include <Geom2d_Hyperbola.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_OffsetCurve.hxx>
#include <Geom2d_Parabola.hxx>
#include <Geom2d_TrimmedCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_Circle.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_Hyperbola.hxx>
#include <Geom_Line.hxx>
#include <Geom_OffsetCurve.hxx>
#include <Geom_OffsetSurface.hxx>
#include <Geom_Parabola.hxx>
#include <Geom_Plane.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <Geom_SurfaceOfRevolution.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <Precision.hxx>
#include <Standard_CString.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax22d.hxx>
#include <gp_Ax3.hxx>
#include <gp_Dir.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Pnt2d.hxx>

#include <algorithm>
#include <charconv>
#include <climits>
#include <cmath>
#include <cstddef>
#include <string_view>
#include <system_error>

namespace kernel {
namespace {

constexpr std::string_view SPACE = " \n\r\t";

/** How deep curves and surfaces lie in each other, such as a trimmed part of an offset of an extruded curve. */
constexpr int DEEPEST = 12;

gp_Pnt2d flat_point(Words &words) {
    const double x = words.real(), y = words.real();
    return {x, y};
}
gp_Dir2d flat_direction(Words &words) {
    const auto to = flat_point(words);
    return {to.X(), to.Y()};
}
gp_Dir direction(Words &words) {
    const auto to = point(words);
    return {to.X(), to.Y(), to.Z()};
}

/** A radius; the kernel takes 0 too, and then divides by it. */
double radius(Words &words) {
    const double size = words.real();
    need(size > Precision::Confusion());
    return size;
}

/** A pole, which is not far outside of what a project can hold: the kernel follows the surface to it in small steps. */
gp_Pnt pole(Words &words) {
    const auto at = point(words);
    need(std::max({std::abs(at.X()), std::abs(at.Y()), std::abs(at.Z())}) <= 10 * LARGEST);
    return at;
}

/** How much a pole counts, in a range that leaves the kernel some digits. */
double weight(Words &words, bool rational) {
    const double number = rational ? words.real() : 1;
    need(number >= 1e-3 && number <= 1e3);
    return number;
}

/** Knots that rise, and how often each counts. */
struct Knots {
    NCollection_Array1<double> values;
    NCollection_Array1<int> times;

    Knots(Words &words, int count, int degree, bool periodic) : values(1, count), times(1, count) {
        for (int i = 1; i <= count; ++i) {
            values(i) = words.real();
            times(i) = words.integer(1, (i == 1 || i == count) && !periodic ? degree + 1 : degree);
        }
    }
};

/** Poles of a curve in the plane or in space, with their weights. */
template <typename Point> struct Poles {
    NCollection_Array1<Point> points;
    NCollection_Array1<double> weights;

    template <typename Read> Poles(Words &words, int count, bool rational, Read read) : points(1, count), weights(1, count) {
        for (int i = 1; i <= count; ++i) {
            points(i) = read(words);
            weights(i) = weight(words, rational);
        }
    }
};

/** The kinds of curves that need no more than poles, in the plane and in space. */
template <typename Curve, typename Point, typename Read> Handle(Curve) bezier(Words &words, Read read) {
    const bool rational = words.flag();
    const Poles<Point> poles(words, words.integer(1, Curve::MaxDegree()) + 1, rational, read);
    return rational ? new Curve(poles.points, poles.weights) : new Curve(poles.points);
}
template <typename Curve, typename Point, typename Read> Handle(Curve) b_spline(Words &words, Read read) {
    const bool rational = words.flag(), periodic = words.flag();
    const int degree = words.integer(1, Curve::MaxDegree()), count = words.count(2), knot_count = words.count(2);
    const Poles<Point> poles(words, count, rational, read);
    const Knots knots(words, knot_count, degree, periodic);
    return rational ? new Curve(poles.points, poles.weights, knots.values, knots.times, degree, periodic)
                    : new Curve(poles.points, knots.values, knots.times, degree, periodic);
}

Handle(Geom2d_Curve) flat_curve(Words &words, int depth) {
    need(depth <= DEEPEST);
    const int kind = words.integer(1, 9);
    switch (kind) {
    case 1: {
        const auto from = flat_point(words);
        return new Geom2d_Line(from, flat_direction(words));
    }
    case 6: return bezier<Geom2d_BezierCurve, gp_Pnt2d>(words, flat_point);
    case 7: return b_spline<Geom2d_BSplineCurve, gp_Pnt2d>(words, flat_point);
    case 8: {
        const double first = words.real(), last = words.real();
        return new Geom2d_TrimmedCurve(flat_curve(words, depth + 1), first, last);
    }
    case 9: {
        const double distance = words.real();
        return new Geom2d_OffsetCurve(flat_curve(words, depth + 1), distance);
    }
    default: break;
    }
    const auto centre = flat_point(words);
    const auto x = flat_direction(words);
    const gp_Ax22d axes(centre, x, flat_direction(words));
    const double size = radius(words);
    if (kind == 2)
        return new Geom2d_Circle(axes, size);
    if (kind == 4)
        return new Geom2d_Parabola(axes, size);
    const double other = radius(words);
    if (kind == 3)
        return new Geom2d_Ellipse(axes, size, other);
    return new Geom2d_Hyperbola(axes, size, other);
}

Handle(Geom_Curve) curve(Words &words, int depth) {
    need(depth <= DEEPEST);
    const int kind = words.integer(1, 9);
    switch (kind) {
    case 1: {
        const auto from = point(words);
        return new Geom_Line(from, direction(words));
    }
    case 6: return bezier<Geom_BezierCurve, gp_Pnt>(words, pole);
    case 7: return b_spline<Geom_BSplineCurve, gp_Pnt>(words, pole);
    case 8: {
        const double first = words.real(), last = words.real();
        return new Geom_TrimmedCurve(curve(words, depth + 1), first, last);
    }
    case 9: {
        const double distance = words.real();
        const auto across = direction(words);
        return new Geom_OffsetCurve(curve(words, depth + 1), distance, across);
    }
    default: break;
    }
    const auto centre = point(words);
    const auto axis = direction(words);
    const gp_Ax2 axes(centre, axis, direction(words));
    direction(words); // the y axis, which follows from the others
    const double size = radius(words);
    if (kind == 2)
        return new Geom_Circle(axes, size);
    if (kind == 4)
        return new Geom_Parabola(axes, size);
    const double other = radius(words);
    if (kind == 3)
        return new Geom_Ellipse(axes, size, other);
    return new Geom_Hyperbola(axes, size, other);
}

/** Poles of a surface with their weights; the text has `u` rows. */
struct Net {
    NCollection_Array2<gp_Pnt> points;
    NCollection_Array2<double> weights;

    Net(Words &words, int u, int v, bool rational) : points(1, u, 1, v), weights(1, u, 1, v) {
        for (int i = 1; i <= u; ++i)
            for (int j = 1; j <= v; ++j) {
                points(i, j) = pole(words);
                weights(i, j) = weight(words, rational);
            }
    }
};

Handle(Geom_Surface) bezier_surface(Words &words) {
    const bool u_rational = words.flag(), v_rational = words.flag(), rational = u_rational || v_rational;
    const int u = words.integer(1, Geom_BezierSurface::MaxDegree()), v = words.integer(1, Geom_BezierSurface::MaxDegree());
    const Net net(words, u + 1, v + 1, rational);
    return rational ? new Geom_BezierSurface(net.points, net.weights) : new Geom_BezierSurface(net.points);
}

Handle(Geom_Surface) b_spline_surface(Words &words) {
    const bool u_rational = words.flag(), v_rational = words.flag(), rational = u_rational || v_rational;
    const bool u_periodic = words.flag(), v_periodic = words.flag();
    const int u_degree = words.integer(1, Geom_BSplineSurface::MaxDegree()), v_degree = words.integer(1, Geom_BSplineSurface::MaxDegree());
    const int u = words.count(2), v = words.count(2);
    need(u <= words.count_left() / v);
    const int u_knots = words.count(2), v_knots = words.count(2);
    const Net net(words, u, v, rational);
    const Knots across(words, u_knots, u_degree, u_periodic), along(words, v_knots, v_degree, v_periodic);
    return rational ? new Geom_BSplineSurface(net.points, net.weights, across.values, along.values, across.times, along.times,
                                              u_degree, v_degree, u_periodic, v_periodic)
                    : new Geom_BSplineSurface(net.points, across.values, along.values, across.times, along.times, u_degree,
                                              v_degree, u_periodic, v_periodic);
}

/** Where a surface lies: with x and y the other way round it is left-handed. */
gp_Ax3 axes(Words &words) {
    const auto centre = point(words);
    const auto axis = direction(words), x = direction(words), y = direction(words);
    gp_Ax3 result(centre, axis, x);
    if (y.DotCross(axis, x) < 0)
        result.YReverse();
    return result;
}

Handle(Geom_Surface) surface(Words &words, int depth) {
    need(depth <= DEEPEST);
    const int kind = words.integer(1, 11);
    switch (kind) {
    case 6: {
        const auto along = direction(words);
        return new Geom_SurfaceOfLinearExtrusion(curve(words, depth + 1), along);
    }
    case 7: {
        const auto from = point(words);
        const gp_Ax1 axis(from, direction(words));
        return new Geom_SurfaceOfRevolution(curve(words, depth + 1), axis);
    }
    case 8: return bezier_surface(words);
    case 9: return b_spline_surface(words);
    case 10: {
        const double u1 = words.real(), u2 = words.real(), v1 = words.real(), v2 = words.real();
        return new Geom_RectangularTrimmedSurface(surface(words, depth + 1), u1, u2, v1, v2);
    }
    case 11: {
        const double distance = words.real();
        return new Geom_OffsetSurface(surface(words, depth + 1), distance, true);
    }
    default: break;
    }
    const auto at = axes(words);
    if (kind == 1)
        return new Geom_Plane(at);
    if (kind == 3) {
        const double size = words.real(); // 0 where it begins at its tip
        return new Geom_ConicalSurface(at, words.real(), size);
    }
    const double size = radius(words);
    if (kind == 2)
        return new Geom_CylindricalSurface(at, size);
    if (kind == 4)
        return new Geom_SphericalSurface(at, size);
    return new Geom_ToroidalSurface(at, size, radius(words));
}

} // namespace

int whole(std::string_view word, int low, int high) {
    int number = 0;
    const auto read = std::from_chars(word.data(), word.data() + word.size(), number);
    need(read.ec == std::errc() && read.ptr == word.data() + word.size() && number >= low && number <= high);
    return number;
}

std::string_view Words::next() {
    const auto start = text_.find_first_not_of(SPACE, at_);
    need(start != std::string::npos);
    at_ = std::min(text_.find_first_of(SPACE, start), text_.size());
    return std::string_view(text_).substr(start, at_ - start);
}

double Words::real() {
    const auto word = next();
    // The kernel's own, which reads what it wrote to the last digit and knows no languages. It stops at the white space.
    char *end = nullptr;
    const double number = Strtod(word.data(), &end);
    need(end == word.data() + word.size() && std::abs(number) <= Precision::Infinite()); // false for what is not a number
    return number;
}

int Words::count_left() const { return static_cast<int>(std::min<std::size_t>((text_.size() - at_) / 2, INT_MAX)); }

int Words::count(int low) { return integer(low, count_left()); }

int Words::table(std::string_view name) {
    need(next() == name);
    return count();
}

void Words::line(std::string_view expected) {
    const auto start = text_.find_first_not_of(SPACE);
    need(start != std::string::npos && text_.compare(start, expected.size(), expected) == 0);
    at_ = start + expected.size();
    need(at_ < text_.size() && text_[at_] == '\n');
}

void Words::end() { need(text_.find_first_not_of(SPACE, at_) == std::string::npos); }

gp_Pnt point(Words &words) {
    const double x = words.real(), y = words.real(), z = words.real();
    return {x, y, z};
}

Handle(Geom2d_Curve) flat_curve(Words &words) { return flat_curve(words, 1); }
Handle(Geom_Curve) curve(Words &words) { return curve(words, 1); }
Handle(Geom_Surface) surface(Words &words) { return surface(words, 1); }

} // namespace kernel
