#include "core/drawing/sections.h"

#include "core/eval/model_library.h"
#include "core/eval/plan.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/splits.h"
#include "core/library/part.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using kernel::Look;
using kernel::Point2;
using kernel::Vec3;

/** Directions whose parts differ by less are the same. */
constexpr double SAME_WAY = 1e-6;
/** The tags of the hardware that is left uncut. */
constexpr std::array<std::string_view, 6> FASTENERS{"screw", "bolt", "nut", "washer", "insert", "standoff"};

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3 sum(const Vec3 &a, double x, const Vec3 &b, double y) { return {a.x * x + b.x * y, a.y * x + b.y * y, a.z * x + b.z * y}; }
Vec3 up_of(const Look &look) { return cross(look.right, look.direction); }

Point2 way_of(const Taken &taken) {
    const double size = std::hypot(taken.to.x - taken.from.x, taken.to.y - taken.from.y);
    return size > 0 ? Point2{(taken.to.x - taken.from.x) / size, (taken.to.y - taken.from.y) / size} : Point2{1, 0};
}

bool has_tag(const library::Part &part, std::string_view tag) { return std::find(part.tags.begin(), part.tags.end(), tag) != part.tags.end(); }

/** Whether drawings leave a library part uncut along its axis (C7): screws, nuts, washers, inserts, standoffs, shafts and lead screws. */
bool stays_whole(const library::Part &part) {
    if (part.shelf == "hardware")
        return std::any_of(FASTENERS.begin(), FASTENERS.end(), [&](std::string_view tag) { return has_tag(part, tag); });
    return part.shelf == "motion" && (has_tag(part, "shaft") || (has_tag(part, "leadscrew") && !has_tag(part, "nut")));
}

/** The axis of the largest round face of a shape. */
std::optional<Vec3> axis_of(const kernel::Shape &shape) {
    const auto anatomy = kernel::anatomy(shape);
    if (!anatomy)
        return std::nullopt;
    std::vector<std::uint32_t> faces;
    for (std::size_t i = 0; i < anatomy->faces.size(); ++i)
        faces.push_back(static_cast<std::uint32_t>(i + 1));
    const auto looks = kernel::looks(shape, kernel::Part::face, faces);
    if (!looks)
        return std::nullopt;
    const kernel::Looks *largest = nullptr;
    for (const auto &face : *looks)
        if (face.form == kernel::Form::cylinder && face.direction && (!largest || face.size > largest->size))
            largest = &face;
    return largest ? largest->direction : std::nullopt;
}

/** Whether a body is a fastener or a shaft whose axis the plane runs along, and which it meets. */
bool uncut(const Evaluated &bodies, const std::string &id, const kernel::Shape &shape, const kernel::Plane &plane) {
    const auto *body = eval::body_in(bodies.plan, id);
    if (!body || body->steps.empty() || body->steps.front().type != "library_part")
        return false;
    const auto part = eval::model_library::part_of(body->steps.front());
    if (!part || !stays_whole(*part))
        return false;
    const auto axis = axis_of(shape);
    if (!axis || std::abs(dot(*axis, plane.normal)) > SAME_WAY)
        return false;
    const auto loops = kernel::section(shape, plane);
    return loops && !loops->empty();
}

std::optional<Outlook> outlook_within(const Sheet &sheet, const SheetView &view, const Evaluated *bodies, std::size_t depth) {
    if (!view.taken) {
        const auto look = look_of(view.kind);
        return look ? std::optional(Outlook{.kind = view.kind, .look = *look}) : std::nullopt;
    }
    const auto *from = view_of(sheet, view.taken->of);
    if (!from || depth == 0) // a file may name a view that is not there, or go round in a circle
        return std::nullopt;
    auto outlook = outlook_within(sheet, *from, bodies, depth - 1);
    if (!outlook)
        return std::nullopt;
    const auto taken = bodies ? now_of(*bodies, sheet, *view.taken, outlook->look) : *view.taken;
    if (taken.radius <= 0)
        return section_of(outlook->look, taken);
    outlook->ring = Ring{.centre = taken.from, .radius = taken.radius};
    return outlook;
}

} // namespace

Point2 looks_along(const Taken &taken) {
    const auto way = way_of(taken);
    return taken.back ? Point2{way.y, -way.x} : Point2{-way.y, way.x};
}

Outlook section_of(const Look &from, const Taken &taken) {
    const auto up = up_of(from);
    const auto way = way_of(taken), along = looks_along(taken);
    const auto line = sum(from.right, way.x, up, way.y), direction = sum(from.right, along.x, up, along.y);
    Look look{.direction = direction, .right = {}};
    if (std::abs(direction.z) <= SAME_WAY) // seen from the side: what is up in the model is up on paper
        look.right = cross(direction, {0, 0, 1});
    else if (std::abs(way.x) >= std::abs(way.y))
        look.right = line;
    else
        look.right = cross(direction, line);
    return {.kind = "section",
            .look = look,
            .cut = kernel::Plane{.origin = sum(from.right, taken.from.x, up, taken.from.y), .x_axis = look.right, .normal = sum(direction, -1, {}, 0)}};
}

Taken now_of(const Evaluated &bodies, const Sheet &sheet, const Taken &taken, const Look &look) {
    auto now = taken;
    const auto follow = [&](std::optional<Anchor> &on, Point2 &point) {
        const auto found = on ? held(bodies, sheet, look, *on) : std::nullopt;
        if (!found || found->guessed)
            return false;
        on = found->anchor;
        point = found->at;
        return true;
    };
    const bool from = follow(now.from_on, now.from), to = follow(now.to_on, now.to);
    if (from && !to) // the line keeps its direction
        now.to = {taken.to.x + now.from.x - taken.from.x, taken.to.y + now.from.y - taken.from.y};
    else if (to && !from)
        now.from = {taken.from.x + now.to.x - taken.to.x, taken.from.y + now.to.y - taken.to.y};
    else if (from && to && std::hypot(now.to.x - now.from.x, now.to.y - now.from.y) < 1e-3)
        return taken; // both ends came together: no line is left to follow
    return now;
}

std::optional<Outlook> outlook_of(const Sheet &sheet, const SheetView &view, const Evaluated *bodies) {
    return outlook_within(sheet, view, bodies, sheet.views.size());
}

std::optional<Parent> line_with(const Sheet &sheet, const SheetView &view) {
    const auto *from = view.taken && view.taken->radius <= 0 ? view_of(sheet, view.taken->of) : nullptr;
    const auto parent = from ? outlook_of(sheet, *from) : std::nullopt;
    if (!parent)
        return std::nullopt;
    const auto own = section_of(parent->look, *view.taken).look;
    if (1 - std::abs(dot(own.right, parent->look.right)) <= SAME_WAY)
        return Parent{.kind = from->kind, .shares_x = true};
    if (1 - std::abs(dot(up_of(own), up_of(parent->look))) <= SAME_WAY)
        return Parent{.kind = from->kind, .shares_x = false};
    return std::nullopt;
}

std::optional<Place> place_in(const Evaluated &bodies, const Sheet &sheet, const std::string &kind) {
    const auto *view = view_of(sheet, kind);
    auto outlook = view ? outlook_of(sheet, *view, &bodies) : std::nullopt;
    if (!outlook)
        return std::nullopt;
    Place place{.gathered = gather(bodies.model, bodies.results, sheet.parts, view->refs), .outlook = std::move(*outlook), .paper = {}, .box = {}, .whole = {}};
    if (place.gathered.shapes.empty())
        return std::nullopt;
    place.paper = paper_of(sheet, *view, place.outlook.look, place.gathered);
    if (const auto &ring = place.outlook.ring) {
        place.paper.middle = ring->centre;
        place.box = {{ring->centre.x - ring->radius, ring->centre.y - ring->radius}, {ring->centre.x + ring->radius, ring->centre.y + ring->radius}};
    } else {
        place.box = seen_box(place.outlook.look, place.gathered.low, place.gathered.high);
    }
    if (place.outlook.cut)
        for (std::size_t i = 0; i < place.gathered.shapes.size(); ++i)
            place.whole.push_back(uncut(bodies, place.gathered.ids[i], place.gathered.shapes[i], *place.outlook.cut));
    return place;
}

kernel::Result<std::shared_ptr<const ViewLines>> lines_of(const Place &place, const SheetView &view) {
    LinesKey key{.bodies = place.gathered.keys, .kind = place.outlook.kind, .hidden = view.hidden, .smooth = view.smooth};
    key.special.ring = place.outlook.ring;
    if (place.outlook.cut) {
        key.special.look = place.outlook.look;
        key.special.cut = place.outlook.cut;
        key.special.whole = place.whole;
    }
    return lines_of(place.gathered.shapes, key);
}

} // namespace core::drawing
