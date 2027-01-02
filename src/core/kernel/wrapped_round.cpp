#include "core/kernel/wrapped_round.h"

#include <BRepAdaptor_Surface.hxx>
#include <ElSLib.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_CylindricalSurface.hxx>

#include <cmath>
#include <optional>
#include <variant>

namespace kernel {

gp_Pnt2d Round::at(const Point2 &p) const {
    const double across = p.x * cx + p.y * cy, along = p.x * ax + p.y * ay;
    if (const auto *cylinder = std::get_if<gp_Cylinder>(&surface))
        return {u + across / cylinder->Radius(), v + along};
    const auto &cone = std::get<gp_Cone>(surface);
    // On the flat sheet that the cone unrolls to, its tip is the middle of a circle.
    const double lean = std::sin(cone.SemiAngle()), start = v + cone.RefRadius() / lean, side = start < 0 ? -1 : 1;
    const double from_tip = side * std::hypot(along + start, across), turn = std::atan2(side * across, side * (along + start));
    return {u + turn / lean, from_tip - cone.RefRadius() / lean};
}

Handle(Geom_Surface) Round::lifted(double by) const {
    by *= out;
    if (const auto *cylinder = std::get_if<gp_Cylinder>(&surface))
        return new Geom_CylindricalSurface(cylinder->Position(), cylinder->Radius() + by);
    const auto &cone = std::get<gp_Cone>(surface);
    auto place = cone.Position();
    place.SetLocation(place.Location().Translated(gp_Vec(place.Direction()) * (-by * std::sin(cone.SemiAngle()))));
    return new Geom_ConicalSurface(place, cone.SemiAngle(), cone.RefRadius() + by * std::cos(cone.SemiAngle()));
}

gp_Pnt Round::lifted_point(const gp_Pnt2d &there, double by) const {
    by *= out;
    if (const auto *cylinder = std::get_if<gp_Cylinder>(&surface))
        return ElSLib::CylinderValue(there.X(), there.Y(), cylinder->Position(), cylinder->Radius() + by);
    const auto &cone = std::get<gp_Cone>(surface);
    const auto shift = gp_Vec(cone.Position().Direction()) * (-by * std::sin(cone.SemiAngle()));
    return ElSLib::ConeValue(there.X(), there.Y(), cone.Position(), cone.RefRadius() + by * std::cos(cone.SemiAngle()), cone.SemiAngle())
        .Translated(shift);
}

double Round::radius(double by) const {
    by *= out;
    if (const auto *cylinder = std::get_if<gp_Cylinder>(&surface))
        return cylinder->Radius() + by;
    const auto &cone = std::get<gp_Cone>(surface);
    return cone.RefRadius() + v * std::sin(cone.SemiAngle()) + by;
}

std::optional<Round> round_of(const TopoDS_Face &face, const gp_Pln &plane) {
    const BRepAdaptor_Surface surface(face);
    Round round;
    gp_Ax3 place;
    if (surface.GetType() == GeomAbs_Cylinder) {
        round.surface = surface.Cylinder();
        place = surface.Cylinder().Position();
        ElSLib::Parameters(surface.Cylinder(), plane.Location(), round.u, round.v);
    } else if (surface.GetType() == GeomAbs_Cone) {
        round.surface = surface.Cone();
        place = surface.Cone().Position();
        ElSLib::Parameters(surface.Cone(), plane.Location(), round.u, round.v);
    } else {
        return std::nullopt;
    }
    gp_Pnt point;
    gp_Vec along_u, along_v;
    surface.D1(round.u, round.v, point, along_u, along_v);
    along_u.Normalize();
    along_v.Normalize();
    const gp_Vec x(plane.XAxis().Direction()), y(plane.YAxis().Direction());
    round.cx = x.Dot(along_u);
    round.cy = y.Dot(along_u);
    round.ax = x.Dot(along_v);
    round.ay = y.Dot(along_v);
    const gp_Vec from_axis(gp_Lin(place.Axis()).Location().Translated(gp_Vec(place.Direction()) *
                               gp_Vec(place.Location(), point).Dot(gp_Vec(place.Direction()))), point);
    round.out = from_axis.Dot(gp_Vec(plane.Axis().Direction())) < 0 ? -1 : 1;
    return round;
}

} // namespace kernel
