#include "core/drawing/threads.h"

#include "core/drawing/holes.h"
#include "core/drawing/lines.h"
#include "core/drawing/ring.h"
#include "core/drawing/shown.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>

namespace core::drawing {
namespace {

using kernel::Vec3;

constexpr double STRAIGHT = 1e-6;

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

/** The plane that cuts the body of a hole; null when the view cuts none or leaves this one whole. */
const kernel::Plane *cut_of(const Hole &hole, const Place &place) {
    const auto body = std::find(place.gathered.ids.begin(), place.gathered.ids.end(), hole.body);
    const auto i = static_cast<std::size_t>(body - place.gathered.ids.begin());
    return place.outlook.cut && !(i < place.whole.size() && place.whole[i]) ? &*place.outlook.cut : nullptr;
}

/** How far a point is on the side that a plane takes away. */
double before(const kernel::Plane &plane, const Vec3 &at) {
    return dot({at.x - plane.origin.x, at.y - plane.origin.y, at.z - plane.origin.z}, plane.normal);
}

Vec3 along(const Hole &hole, double way) {
    return {hole.at.x + hole.axis.x * way, hole.at.y + hole.axis.y * way, hole.at.z + hole.axis.z * way};
}

} // namespace

json::Array threads_json(const Evaluated &evaluated, const Place &place, const SheetView &view) {
    if (!place.outlook.flat() || !has_threads(evaluated))
        return {};
    const auto holes = holes_of(evaluated, place.gathered, true);
    const auto open = facing(holes, place);
    const auto &look = place.outlook.look;
    const double sight = std::sqrt(dot(look.direction, look.direction));
    ViewLines lines;
    for (const auto &hole : holes) {
        if (hole.modelled)
            continue;
        const auto *cut = cut_of(hole, place);
        const auto end = along(hole, hole.thread_length);
        const double way = std::abs(dot(hole.axis, look.direction)) / sight;
        const auto from = seen_at(look, hole.at), to = seen_at(look, end);
        const double one = cut ? before(*cut, hole.at) : -1, other = cut ? before(*cut, end) : -1; // in front of the plane when above 0
        if (way > 1 - STRAIGHT) {
            if (one >= 0 && other >= 0)
                continue;
            const bool seen = (one > 0) != (other > 0) || std::any_of(open.begin(), open.end(), [&](const FacingHole &facing) { return facing.key == hole.body + ":" + hole.key; });
            if (seen || view.hidden)
                lines.marks.push_back({.hidden = !seen,
                                       .shape = {.form = kernel::Shadow::Form::arc,
                                                 .numbers = {from.x, from.y, hole.thread, std::numbers::pi / 2, 2 * std::numbers::pi}}});
        } else if (way < STRAIGHT) {
            if (cut && one > hole.radius)
                continue;
            const bool seen = cut && std::abs(one) < hole.radius;
            if (!seen && !view.hidden)
                continue;
            const double beside = seen ? std::sqrt(hole.thread * hole.thread - one * one) : hole.thread; // where the plane meets the thread
            const double long_ = std::hypot(to.x - from.x, to.y - from.y);
            for (const double side : {-1.0, 1.0}) {
                const double dx = -(to.y - from.y) / long_ * beside * side, dy = (to.x - from.x) / long_ * beside * side;
                lines.marks.push_back({.hidden = !seen,
                                       .shape = {.form = kernel::Shadow::Form::line, .numbers = {from.x + dx, from.y + dy, to.x + dx, to.y + dy}}});
            }
        }
    }
    if (place.outlook.ring)
        lines = within(lines, *place.outlook.ring);
    json::Array all;
    for (const auto &mark : lines.marks)
        all.push_back({json::Object{{"style", text(mark.hidden ? "hidden" : "thread")},
                                    {"form", text(form_name(mark.shape.form))},
                                    {"numbers", {numbers_json(numbers_on_paper(mark.shape, place.paper))}}}});
    return all;
}

} // namespace core::drawing
