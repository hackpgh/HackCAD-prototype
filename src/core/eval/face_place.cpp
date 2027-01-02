#include "core/eval/face_place.h"

#include "core/attach/attachment.h"
#include "core/eval/model_steps.h"
#include "core/features/hole.h"
#include "core/json.h"

#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace eval {

using kernel::Error;
using kernel::Failure;
using kernel::Plane;
using kernel::Point2;
using kernel::Vec3;
using model_steps::dot;
using model_steps::minus;
using model_steps::times;

Vec3 across(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

Vec3 unit(const Vec3 &v) { return times(v, 1 / std::sqrt(dot(v, v))); }

Plane read_plane(const Vec3 &origin, const Vec3 &normal) {
    if (std::abs(normal.z) > 0.999)
        return {origin, unit(across({0, 1, 0}, normal)), normal};
    const auto up = minus({0, 0, 1}, times(normal, normal.z));
    return {origin, unit(across(up, normal)), normal};
}

kernel::Result<Room> room_of(const Solid &body, const std::vector<std::uint32_t> &faces, const std::optional<kernel::FlatFace> &flat,
                             const std::string &where) {
    if (!flat) {
        const auto place = json::parse(where);
        const auto at = place ? core::attach::vector_from(&*place) : std::nullopt;
        if (!at)
            return Failure{Error::bad_input, "On a face that is not flat, say where: click the place on it."};
        const auto touching = kernel::tangent_plane(body.shape, faces.front(), *at);
        if (!touching)
            return touching.failure();
        return Room{read_plane(touching->origin, touching->normal), std::nullopt};
    }
    auto plane = read_plane(flat->plane.origin, flat->plane.normal);
    const auto whole = kernel::extent_of(body.shape, faces, plane);
    if (!whole)
        return whole.failure();
    const Point2 middle{(whole->low.x + whole->high.x) / 2, (whole->low.y + whole->high.y) / 2};
    plane.origin = features::on_frame(plane, middle.x, middle.y);
    return Room{plane, kernel::Extent{{whole->low.x - middle.x, whole->low.y - middle.y}, {whole->high.x - middle.x, whole->high.y - middle.y}}};
}

} // namespace eval
