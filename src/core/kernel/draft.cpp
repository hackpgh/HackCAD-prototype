/**
 * @file
 * Leaning faces at a draft angle (R-FEAT-015).
 */
#include "core/kernel/history.h"
#include "core/kernel/inside.h"
#include "core/kernel/shells.h"
#include "core/kernel/trace.h"

#include <BRepOffsetAPI_DraftAngle.hxx>
#include <TopoDS.hxx>
#include <gp_Dir.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>

#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {

using kernel::Error;
using kernel::Failure;
using kernel::From;
using kernel::Made;
using kernel::Result;

constexpr double PI = 3.14159265358979323846;

/** Why the settings cannot be used; empty when they can. */
std::string wrong(const kernel::Draft &how, int faces) {
    if (!(how.angle > 0 && how.angle <= 45))
        return "A draft angle is more than 0° and at most 45°.";
    const auto &n = how.neutral.normal;
    if (!kernel::usable(n.x) || !kernel::usable(n.y) || !kernel::usable(n.z) || std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z) < 1e-9)
        return "The pull direction cannot be used.";
    if (how.faces.empty())
        return "Pick a face to lean.";
    for (const auto face : how.faces)
        if (face < 1 || face > static_cast<std::uint32_t>(faces))
            return "The body has no face " + std::to_string(face) + ".";
    return {};
}

/** Adds the faces to a draft; the first that cannot lean, or 0. */
std::uint32_t add(BRepOffsetAPI_DraftAngle &work, const NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> &faces,
                  const kernel::Draft &how) {
    const auto &o = how.neutral.origin;
    const auto &n = how.neutral.normal;
    const gp_Dir pull(n.x, n.y, n.z);
    const gp_Pln neutral(gp_Pnt(o.x, o.y, o.z), pull);
    for (const auto face : how.faces) {
        work.Add(TopoDS::Face(faces(static_cast<int>(face))), pull, how.angle * PI / 180, neutral);
        if (!work.AddDone())
            return face;
    }
    return 0;
}

} // namespace

kernel::Result<std::vector<std::uint32_t>> kernel::undraftable(const Shape &shape, const Draft &how) {
    return guarded([&]() -> Result<std::vector<std::uint32_t>> {
        const auto &solid = shape.content().shape;
        const auto faces = parts(solid, TopAbs_FACE);
        if (const auto why = wrong(how, faces.Extent()); !why.empty())
            return Failure{Error::bad_input, why};
        std::vector<std::uint32_t> cannot;
        for (const auto face : how.faces) {
            BRepOffsetAPI_DraftAngle work(solid);
            Draft one = how;
            one.faces = {face};
            if (add(work, faces, one) != 0)
                cannot.push_back(face);
        }
        return cannot;
    });
}

kernel::Result<kernel::Made> kernel::draft(const Shape &shape, const Draft &how) {
    return guarded([&]() -> Result<Made> {
        const auto &solid = shape.content().shape;
        const auto faces = parts(solid, TopAbs_FACE);
        if (const auto why = wrong(how, faces.Extent()); !why.empty())
            return Failure{Error::bad_input, why};
        BRepOffsetAPI_DraftAngle work(solid);
        if (const auto face = add(work, faces, how); face != 0)
            return Failure{Error::cannot_draft, "This face cannot lean against the pull direction.", {}, face};
        work.Build();
        if (!work.IsDone())
            return Failure{Error::cannot_draft, "The faces cannot lean at this angle together.", {}, how.faces.front()};
        const auto good = checked(oriented_solid(work.Shape()));
        if (!good)
            return good.failure();
        Trace trace(good->content().shape);
        trace.follow(work, solid, 0);
        for (int i = 1; i <= faces.Extent(); ++i) // a leaning face is new to the kernel, made from the face it was (R-FEAT-015 C5)
            for (const auto &made : work.Generated(faces(i)))
                trace.add(made, {From::What::face, 0, static_cast<std::uint32_t>(i)});
        trace.generated(work, solid, 0);
        return Made{*good, std::move(trace).faces()};
    });
}
