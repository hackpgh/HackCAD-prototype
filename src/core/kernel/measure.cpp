/**
 * @file
 * Measuring picked faces, edges and corners on the exact shape (R-VIEW-011).
 */
#include "core/kernel/measure.h"

#include "core/kernel/face.h"
#include "core/kernel/inside.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBndLib.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp.hxx>
#include <BRepTools.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <GProp_GProps.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Ax3.hxx>
#include <gp_Lin.hxx>
#include <gp_Trsf.hxx>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

using kernel::Form;
using kernel::Part;

kernel::Vec3 vec(const gp_XYZ &v) { return {v.X() + 0.0, v.Y() + 0.0, v.Z() + 0.0}; }
gp_Vec direction(const kernel::Vec3 &v) { return {v.x, v.y, v.z}; }

const char *word(Part part) { return part == Part::face ? "face" : part == Part::edge ? "edge" : "corner"; }

/** The part with a number, or a null shape. */
TopoDS_Shape part_of(const kernel::Shape &shape, Part part, std::uint32_t number) {
    const auto kind = part == Part::face ? TopAbs_FACE : part == Part::edge ? TopAbs_EDGE : TopAbs_VERTEX;
    const auto all = kernel::parts(shape.content().shape, kind);
    return number >= 1 && number <= static_cast<std::uint32_t>(all.Extent()) ? all(static_cast<int>(number)) : TopoDS_Shape();
}

/** Of a circle, a cylinder or a sphere: its radius, a point on its axis or its centre, and its axis. */
struct Round {
    double radius = 0;
    gp_Pnt centre;
    std::optional<gp_Dir> axis;
};

std::optional<Round> round_of(const TopoDS_Shape &found, Part part) {
    if (part == Part::edge) {
        const BRepAdaptor_Curve curve(TopoDS::Edge(found));
        if (curve.GetType() != GeomAbs_Circle)
            return std::nullopt;
        const auto circle = curve.Circle();
        return Round{circle.Radius(), circle.Location(), circle.Axis().Direction()};
    }
    if (part != Part::face)
        return std::nullopt;
    const BRepAdaptor_Surface surface(TopoDS::Face(found));
    if (surface.GetType() == GeomAbs_Cylinder) {
        const auto cylinder = surface.Cylinder();
        return Round{cylinder.Radius(), cylinder.Location(), cylinder.Axis().Direction()};
    }
    if (surface.GetType() == GeomAbs_Sphere) {
        const auto sphere = surface.Sphere();
        return Round{sphere.Radius(), sphere.Location(), std::nullopt};
    }
    return std::nullopt;
}

/** The direction of a straight edge or the normal of a flat face; nothing for any other part. */
std::optional<gp_Dir> straight(const kernel::Pick &pick) {
    if (pick.part == Part::corner)
        return std::nullopt;
    const auto seen = kernel::looks(pick.shape, pick.part, {pick.number});
    if (!seen || !(*seen)[0].direction)
        return std::nullopt;
    const auto &looks = (*seen)[0];
    if (looks.form != Form::line && looks.form != Form::flat)
        return std::nullopt;
    return gp_Dir(direction(*looks.direction));
}

/** The angle from 0° to 90° between two directions, read from the cross and the dot product so that it stays exact near 0°. */
double degrees_between(const gp_Dir &a, const gp_Dir &b) {
    return std::atan2(a.XYZ().Crossed(b.XYZ()).Modulus(), std::abs(a.Dot(b))) * 180 / std::numbers::pi;
}

/** How two bodies meet; apart when they are one. */
kernel::Result<kernel::Contact> contact_of(const kernel::Shape &first, const kernel::Shape &second) {
    using kernel::Contact;
    if (first.content().shape.IsSame(second.content().shape))
        return Contact::apart;
    const auto gap = kernel::gap(first, second);
    if (!gap)
        return gap.failure();
    if (*gap > 1e-7)
        return Contact::apart;
    const auto common = kernel::combine(kernel::Boolean::intersect, first, second);
    if (!common) // nothing in common: the kernel finds no shape at all
        return Contact::touching;
    const auto size = kernel::measure(*common);
    return size && size->volume > 1e-6 ? Contact::overlapping : Contact::touching;
}

} // namespace

kernel::Result<kernel::Size> kernel::size_of(const Shape &shape, Part part, std::uint32_t number) {
    return guarded([&]() -> Result<Size> {
        const auto found = part_of(shape, part, number);
        if (found.IsNull())
            return Failure{Error::bad_input, std::string("The body has no ") + word(part) + " " + std::to_string(number) + "."};
        const auto seen = looks(shape, part, {number});
        if (!seen)
            return seen.failure();
        Size size;
        size.form = (*seen)[0].form;
        size.at = (*seen)[0].centre;
        if (part == Part::edge)
            size.length = (*seen)[0].size;
        else if (part == Part::face)
            size.area = (*seen)[0].size;
        if (const auto round = round_of(found, part)) {
            size.radius = round->radius;
            size.centre = vec(round->centre.XYZ());
        }
        return size;
    });
}

std::optional<kernel::Opening> kernel::opening_of(const Shape &shape, std::uint32_t edge) {
    const auto opening = guarded([&]() -> Result<std::optional<Opening>> {
        const auto found = part_of(shape, Part::edge, edge);
        const auto faces = parts(shape.content().shape, TopAbs_FACE);
        for (int i = 1; !found.IsNull() && i <= faces.Extent(); ++i) {
            const auto &face = TopoDS::Face(faces(i));
            const BRepAdaptor_Surface surface(face);
            if (surface.GetType() != GeomAbs_Plane)
                continue;
            const auto outer = BRepTools::OuterWire(face);
            for (TopExp_Explorer wire(face, TopAbs_WIRE); wire.More(); wire.Next()) {
                if (wire.Current().IsSame(outer))
                    continue;
                bool on_it = false;
                for (TopExp_Explorer one(wire.Current(), TopAbs_EDGE); one.More() && !on_it; one.Next())
                    on_it = one.Current().IsSame(found);
                if (!on_it)
                    continue;
                auto normal = vec(surface.Plane().Axis().Direction().XYZ());
                if (face.Orientation() == TopAbs_REVERSED)
                    normal = {-normal.x, -normal.y, -normal.z};
                gp_Trsf flat; // so that the box lies along the face whatever way it looks
                flat.SetTransformation(gp_Ax3(surface.Plane().Location(), direction(normal), direction(level_axis(normal))));
                Bnd_Box box;
                BRepBndLib::AddOptimal(wire.Current().Moved(TopLoc_Location(flat)), box, false, false);
                box.SetGap(0);
                gp_XYZ low, high;
                box.Get(low.ChangeCoord(1), low.ChangeCoord(2), low.ChangeCoord(3), high.ChangeCoord(1), high.ChangeCoord(2), high.ChangeCoord(3));
                return std::optional(Opening{vec(gp_Pnt((low + high) / 2).Transformed(flat.Inverted()).XYZ()), normal});
            }
        }
        return std::optional<Opening>();
    });
    return opening ? *opening : std::nullopt;
}

kernel::Result<kernel::Between> kernel::between(const Pick &first, const Pick &second) {
    return guarded([&]() -> Result<Between> {
        const auto a = part_of(first.shape, first.part, first.number), b = part_of(second.shape, second.part, second.number);
        for (const auto &[found, pick] : {std::pair{&a, &first}, std::pair{&b, &second}})
            if (found->IsNull())
                return Failure{Error::bad_input, std::string("The body has no ") + word(pick->part) + " " + std::to_string(pick->number) + "."};
        const BRepExtrema_DistShapeShape nearest(a, b);
        if (!nearest.IsDone() || nearest.NbSolution() < 1)
            return Failure{Error::kernel_failure, "The kernel could not measure how far these are apart."};
        Between result;
        result.distance = nearest.Value();
        result.from = vec(nearest.PointOnShape1(1).XYZ());
        result.to = vec(nearest.PointOnShape2(1).XYZ());

        const auto round_a = round_of(a, first.part), round_b = round_of(b, second.part);
        if (round_a && round_b && first.part == Part::edge && second.part == Part::edge)
            result.centres = round_a->centre.Distance(round_b->centre);
        else if (round_a && round_b && round_a->axis && round_b->axis && first.part == Part::face && second.part == Part::face &&
                 degrees_between(*round_a->axis, *round_b->axis) < PARALLEL_DEGREES)
            result.centres = gp_Lin(round_a->centre, *round_a->axis).Distance(round_b->centre);

        const auto line_a = straight(first), line_b = straight(second);
        if (line_a && line_b) {
            // Two lines or two normals: the angle between them. A line and a normal: the angle of the line to the face.
            const double between_directions = degrees_between(*line_a, *line_b);
            const double angle = first.part == second.part ? between_directions : 90 - between_directions;
            if (angle >= PARALLEL_DEGREES)
                result.angle = std::clamp(angle, 0.0, 90.0);
        }

        const auto contact = contact_of(first.shape, second.shape);
        if (!contact)
            return contact.failure();
        result.contact = *contact;
        return result;
    });
}
