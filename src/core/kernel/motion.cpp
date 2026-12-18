/**
 * @file
 * Copies at other places, the holes of a body, shapes as text.
 */
#include "core/kernel/motion.h"

#include "core/kernel/inside.h"
#include "core/kernel/path.h"
#include "core/kernel/trace.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepTools.hxx>
#include <BRep_Builder.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Trsf.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <numbers>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace kernel {
namespace {

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 minus(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 unit(const Vec3 &v) {
    const double length = std::sqrt(dot(v, v));
    return length > 0 ? Vec3{v.x / length, v.y / length, v.z / length} : v;
}
Vec3 of(const gp_Pnt &p) { return {p.X(), p.Y(), p.Z()}; }
Vec3 of(const gp_Dir &d) { return {d.X(), d.Y(), d.Z()}; }

gp_Trsf trsf_of(const Motion &motion) {
    const auto &m = motion.turn;
    gp_Trsf result;
    result.SetValues(m[0], m[1], m[2], motion.shift.x, m[3], m[4], m[5], motion.shift.y, m[6], m[7], m[8], motion.shift.z);
    return result;
}

/** The place on a path `at` mm from its start. */
Spot spot_at(const Chain &chain, double at) {
    double done = 0;
    for (std::size_t i = 0; i < chain.edges.size(); ++i) {
        const BRepAdaptor_Curve curve(chain.edges[i]);
        const double length = GCPnts_AbscissaPoint::Length(curve);
        if (at > done + length + 1e-9 && i + 1 < chain.edges.size()) {
            done += length;
            continue;
        }
        const bool back = chain.edges[i].Orientation() == TopAbs_REVERSED;
        const double along = std::clamp(at - done, 0.0, length);
        const double first = curve.FirstParameter(), last = curve.LastParameter();
        const GCPnts_AbscissaPoint where(curve, back ? length - along : along, first);
        const double share = length > 0 ? along / length : 0;
        const double u = where.IsDone() ? where.Parameter() : first + (last - first) * (back ? 1 - share : share);
        gp_Pnt p;
        gp_Vec d;
        curve.D1(u, p, d);
        if (back)
            d.Reverse();
        if (d.Magnitude() > 1e-12)
            d.Normalize();
        return {of(p), {d.X(), d.Y(), d.Z()}};
    }
    return {};
}

} // namespace

Motion shifted(const Vec3 &by) { return {.turn = {1, 0, 0, 0, 1, 0, 0, 0, 1}, .shift = by}; }

Motion turned(const Axis &axis, double degrees) {
    const auto [x, y, z] = unit(axis.direction);
    const double a = degrees * std::numbers::pi / 180, c = std::cos(a), s = std::sin(a), t = 1 - c;
    Motion turn{.turn = {t * x * x + c, t * x * y - s * z, t * x * z + s * y, t * x * y + s * z, t * y * y + c, t * y * z - s * x,
                         t * x * z - s * y, t * y * z + s * x, t * z * z + c},
                .shift = {}};
    const auto moved = applied(turn, axis.origin);
    turn.shift = minus(axis.origin, moved);
    return turn;
}

Motion mirrored(const Vec3 &origin, const Vec3 &normal) {
    const auto [x, y, z] = unit(normal);
    Motion mirror{.turn = {1 - 2 * x * x, -2 * x * y, -2 * x * z, -2 * x * y, 1 - 2 * y * y, -2 * y * z, -2 * x * z, -2 * y * z,
                           1 - 2 * z * z},
                  .shift = {}};
    const double d = 2 * dot(origin, Vec3{x, y, z});
    mirror.shift = {d * x, d * y, d * z};
    return mirror;
}

Motion then(const Motion &first, const Motion &second) {
    Motion result;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c) {
            double sum = 0;
            for (int k = 0; k < 3; ++k)
                sum += second.turn[static_cast<std::size_t>(r * 3 + k)] * first.turn[static_cast<std::size_t>(k * 3 + c)];
            result.turn[static_cast<std::size_t>(r * 3 + c)] = sum;
        }
    result.shift = applied(second, first.shift);
    return result;
}

Vec3 turned_by(const Motion &motion, const Vec3 &direction) {
    const auto &m = motion.turn;
    return {m[0] * direction.x + m[1] * direction.y + m[2] * direction.z, m[3] * direction.x + m[4] * direction.y + m[5] * direction.z,
            m[6] * direction.x + m[7] * direction.y + m[8] * direction.z};
}

Vec3 applied(const Motion &motion, const Vec3 &point) {
    const auto turned = turned_by(motion, point);
    return {turned.x + motion.shift.x, turned.y + motion.shift.y, turned.z + motion.shift.z};
}

Result<Made> placed(const Shape &shape, const Motion &motion) {
    return guarded([&]() -> Result<Made> {
        for (const double number : motion.turn)
            if (!usable(number))
                return Failure{Error::bad_input, "The copy cannot be placed there."};
        if (!usable(motion.shift.x) || !usable(motion.shift.y) || !usable(motion.shift.z))
            return Failure{Error::bad_input, "The copy would be too far away."};
        const auto &original = shape.content().shape;
        const auto way = trsf_of(motion);
        const auto faces = parts(original, TopAbs_FACE);
        if (way.IsNegative()) {
            // A mirror cannot be a location of the same shape: it is built anew, face for face.
            BRepBuilderAPI_Transform work(original, way, true);
            if (!work.IsDone())
                return Failure{Error::kernel_failure, "The geometry kernel could not mirror the shape."};
            const auto good = checked(oriented_solid(work.Shape()));
            if (!good)
                return good.failure();
            Trace trace(good->content().shape);
            for (int i = 1; i <= faces.Extent(); ++i)
                trace.add(work.ModifiedShape(faces(i)), {From::What::face, 0, static_cast<std::uint32_t>(i)});
            return Made{*good, std::move(trace).faces()};
        }
        const TopLoc_Location there(way); // one location: two made from the same motion are not equal
        const auto moved = original.Moved(there);
        Trace trace(moved);
        for (int i = 1; i <= faces.Extent(); ++i)
            trace.add(faces(i).Moved(there), {From::What::face, 0, static_cast<std::uint32_t>(i)});
        return Made{Shape(std::make_shared<const Shape::Content>(Shape::Content{moved})), std::move(trace).faces()};
    });
}

Result<Made> gathered(const std::vector<Shape> &shapes) {
    return guarded([&]() -> Result<Made> {
        BRep_Builder builder;
        TopoDS_Compound all;
        builder.MakeCompound(all);
        for (const auto &shape : shapes) {
            const auto solids = parts(shape.content().shape, TopAbs_SOLID);
            for (int i = 1; i <= solids.Extent(); ++i)
                builder.Add(all, solids(i));
        }
        Trace trace(all);
        for (std::size_t k = 0; k < shapes.size(); ++k) {
            const auto faces = parts(shapes[k].content().shape, TopAbs_FACE);
            for (int i = 1; i <= faces.Extent(); ++i)
                trace.add(faces(i), {From::What::face, static_cast<std::uint32_t>(k), static_cast<std::uint32_t>(i)});
        }
        return Made{Shape(std::make_shared<const Shape::Content>(Shape::Content{all})), std::move(trace).faces()};
    });
}

std::size_t solid_count(const Shape &shape) { return static_cast<std::size_t>(parts(shape.content().shape, TopAbs_SOLID).Extent()); }

Result<std::string> shape_text(const Shape &shape) {
    return guarded([&]() -> Result<std::string> {
        std::ostringstream text;
        BRepTools::Write(shape.content().shape, text, false, false, TopTools_FormatVersion_CURRENT);
        return text.str();
    });
}

Result<Shape> shape_from_text(const std::string &text) {
    return guarded([&]() -> Result<Shape> {
        std::istringstream read(text);
        TopoDS_Shape shape;
        BRep_Builder builder;
        BRepTools::Read(shape, read, builder);
        if (shape.IsNull())
            return Failure{Error::bad_input, "The kept shape cannot be read."};
        return checked(shape);
    });
}

Result<std::vector<Bore>> bores(const Shape &shape) {
    return guarded([&]() -> Result<std::vector<Bore>> {
        std::vector<Bore> found;
        const auto faces = parts(shape.content().shape, TopAbs_FACE);
        for (int i = 1; i <= faces.Extent(); ++i) {
            const TopoDS_Face &face = TopoDS::Face(faces(i));
            const BRepAdaptor_Surface surface(face);
            if (surface.GetType() != GeomAbs_Cylinder)
                continue;
            const gp_Cylinder cylinder = surface.Cylinder();
            const auto origin = of(cylinder.Location());
            const auto direction = of(cylinder.Axis().Direction());
            double u0 = 0, u1 = 0, v0 = 0, v1 = 0;
            BRepTools::UVBounds(face, u0, u1, v0, v1);
            // Material outside: the normal that the face shows points to the axis.
            gp_Pnt middle;
            gp_Vec du, dv;
            surface.D1((u0 + u1) / 2, (v0 + v1) / 2, middle, du, dv);
            gp_Vec normal = du.Crossed(dv);
            if (face.Orientation() == TopAbs_REVERSED)
                normal.Reverse();
            const auto from_axis = minus(of(middle), origin);
            const auto radial = minus(from_axis, Vec3{direction.x * dot(from_axis, direction), direction.y * dot(from_axis, direction),
                                                       direction.z * dot(from_axis, direction)});
            if (dot({normal.X(), normal.Y(), normal.Z()}, radial) >= 0)
                continue;
            double low = 1e300, high = -1e300;
            for (const double u : {u0, u1})
                for (const double v : {v0, v1}) {
                    const double at = dot(minus(of(surface.Value(u, v)), origin), direction);
                    low = std::min(low, at);
                    high = std::max(high, at);
                }
            const double diameter = 2 * cylinder.Radius();
            const auto same = std::find_if(found.begin(), found.end(), [&](const Bore &bore) {
                if (std::abs(bore.diameter - diameter) > 1e-6 || std::abs(std::abs(dot(bore.direction, direction)) - 1) > 1e-9)
                    return false;
                const auto apart = minus(origin, bore.start);
                const double along = dot(apart, bore.direction);
                const auto off = minus(apart, Vec3{bore.direction.x * along, bore.direction.y * along, bore.direction.z * along});
                return dot(off, off) < 1e-10;
            });
            const auto start = [&](double at) { return Vec3{origin.x + direction.x * at, origin.y + direction.y * at, origin.z + direction.z * at}; };
            if (same == found.end()) {
                found.push_back({start(low), direction, high - low, diameter});
                continue;
            }
            // One more piece of a hole that is known: the extent of both.
            const double sign = dot(same->direction, direction) > 0 ? 1 : -1;
            const double a = dot(minus(start(low), same->start), same->direction), b = a + sign * (high - low);
            const double from = std::min({0.0, a, b}), to = std::max({same->length, a, b});
            same->start = {same->start.x + same->direction.x * from, same->start.y + same->direction.y * from,
                           same->start.z + same->direction.z * from};
            same->length = to - from;
        }
        return found;
    });
}

Result<std::vector<Spot>> spots_along(const Path &path, std::size_t count) {
    return guarded([&]() -> Result<std::vector<Spot>> {
        const auto chain = chain_of(path);
        if (!chain)
            return chain.failure();
        std::vector<Spot> spots;
        for (std::size_t i = 0; i < count; ++i) {
            const double share = chain->closed ? static_cast<double>(i) / static_cast<double>(count)
                                 : count == 1  ? 0.0
                                               : static_cast<double>(i) / static_cast<double>(count - 1);
            spots.push_back(spot_at(*chain, chain->length * share));
        }
        return spots;
    });
}

} // namespace kernel
