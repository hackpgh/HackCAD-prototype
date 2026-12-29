/**
 * @file
 * The shapes that holes cut (R-FEAT-016 C1, C3, C4, C6) and where they lie on a face (C5).
 *
 * A round hole is the turn of its half section about its axis: from a little above the face, the head, the bore and the
 * point or the bottom. A slot is a stadium pushed into the material.
 */
#include "core/features/hole.h"

#include "core/kernel/face.h"
#include "core/kernel/history.h"
#include "core/kernel/measure.h"
#include "core/kernel/thread.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace features {
namespace {

using kernel::Failure;
using kernel::Point2;
using kernel::Vec3;

/** How far above the face a hole starts, so that nothing of the face is left over it. */
constexpr double ABOVE = 1;

constexpr std::array<std::string_view, 6> KINDS{"simple", "counterbore", "countersink", "tapped", "insert", "slot"};

Vec3 plus(const Vec3 &a, const Vec3 &b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 times(const Vec3 &a, double k) { return {a.x * k, a.y * k, a.z * k}; }
double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3 unit(const Vec3 &a) { return times(a, 1 / std::sqrt(dot(a, a))); }
double radians(double degrees) { return degrees * std::numbers::pi / 180; }

/** The y axis of a frame. */
Vec3 y_of(const kernel::Plane &frame) { return cross(frame.normal, frame.x_axis); }

/** The corners of the half section of a round hole, (radius, depth below the face), and what each piece from one to the next makes. */
struct Section {
    std::vector<Point2> corners;
    std::vector<std::string> roles; ///< Of the piece from each corner to the next; empty for the one on the axis.
};

Section section_of(const HoleForm &form, double reach) {
    const double r = form.diameter / 2, deep = form.through ? reach : form.depth;
    Section section{{{0, -ABOVE}}, {"top"}};
    const auto add = [&](Point2 corner, std::string role) {
        section.corners.push_back(corner);
        section.roles.push_back(std::move(role));
    };
    if (form.kind == HoleKind::counterbore) {
        const double big = form.head / 2;
        add({big, -ABOVE}, "head");
        add({big, form.head_depth}, "seat");
        add({r, form.head_depth}, "bore");
    } else if (form.kind == HoleKind::countersink) {
        const double slope = std::tan(radians(form.sink_angle / 2));
        add({form.head / 2 + ABOVE * slope, -ABOVE}, "head");
        add({r, sink_depth(form)}, "bore");
    } else {
        add({r, -ABOVE}, "bore");
    }
    if (form.through || !is_drilled(form.kind)) {
        add({r, deep}, "bottom");
        add({0, deep}, "");
    } else {
        add({r, deep}, "cone");
        add({0, deep + tip_length(form.diameter)}, "");
    }
    return section;
}

kernel::Outline outline_of(const std::vector<Point2> &corners) {
    kernel::Outline outline;
    for (std::size_t i = 0; i < corners.size(); ++i)
        outline.emplace_back(kernel::Line{corners[i], corners[(i + 1) % corners.size()]});
    return outline;
}

kernel::Result<Named> round_tool(const HoleForm &form, const kernel::Plane &frame, const Vec3 &centre, double reach,
                                 const std::string &prefix) {
    const Vec3 into = times(frame.normal, -1);
    const auto section = section_of(form, reach);
    // The section lies in the plane of the frame's x axis and the axis of the hole: its y runs into the material.
    const kernel::Profile profile{outline_of(section.corners), {}, {centre, frame.x_axis, cross(frame.x_axis, into)}};
    const auto made = kernel::revolve_traced(profile, {centre, into}, 360);
    if (!made)
        return made.failure();
    return Named{made->shape, naming::follow(made->faces, {}, [&](const kernel::From &from) {
                     if (from.what != kernel::From::What::piece || from.number >= section.roles.size())
                         return std::string();
                     return prefix + "/" + section.roles[from.number];
                 })};
}

kernel::Result<Named> slot_tool(const HoleForm &form, const kernel::Plane &frame, const Vec3 &centre, double reach,
                                const std::string &prefix) {
    const double r = form.diameter / 2, l = form.length, deep = form.through ? reach : form.depth;
    const double turn = radians(form.angle);
    const Vec3 along = plus(times(frame.x_axis, std::cos(turn)), times(y_of(frame), std::sin(turn)));
    const kernel::Outline outline{kernel::Line{{-l, -r}, {l, -r}}, kernel::Arc{{l, -r}, {l + r, 0}, {l, r}},
                                  kernel::Line{{l, r}, {-l, r}}, kernel::Arc{{-l, r}, {-l - r, 0}, {-l, -r}}};
    const kernel::Profile profile{outline, {}, {plus(centre, times(frame.normal, ABOVE)), along, frame.normal}};
    const auto made = kernel::extrude_traced(profile, times(frame.normal, -1), deep + ABOVE);
    if (!made)
        return made.failure();
    return Named{made->shape, naming::follow(made->faces, {}, [&](const kernel::From &from) {
                     if (from.what == kernel::From::What::piece)
                         return prefix + "/side-" + std::to_string(from.number + 1) + "/bore";
                     return prefix + (from.what == kernel::From::What::end ? "/bottom" : "/top");
                 })};
}

} // namespace

std::optional<HoleKind> hole_kind(std::string_view name) {
    for (std::size_t i = 0; i < KINDS.size(); ++i)
        if (KINDS[i] == name)
            return static_cast<HoleKind>(i);
    return std::nullopt;
}

std::string_view name(HoleKind kind) { return KINDS[static_cast<std::size_t>(kind)]; }

bool is_drilled(HoleKind kind) { return kind != HoleKind::insert && kind != HoleKind::slot; }

// trace: R-MACH-005.C3 R-MACH-005.C4
HoleForm form_of(HoleKind kind, const HoleSize &size, std::string_view closeness) {
    HoleForm form{.kind = kind, .diameter = kind == HoleKind::tapped ? size.tap_drill : clearance_of(size, closeness)};
    if (size.insert) {
        form.depth = size.head;
    } else if (kind == HoleKind::countersink) {
        form.head = size.flat_head;
        form.sink_angle = size.sink_angle;
    } else {
        form.head = size.head;
        form.head_depth = size.head_depth;
    }
    return form;
}

double tip_length(double diameter) { return diameter / 2 / std::tan(radians(59)); }

double sink_depth(const HoleForm &form) { return (form.head - form.diameter) / 2 / std::tan(radians(form.sink_angle / 2)); }

double head_recess(const HoleForm &form) {
    return form.kind == HoleKind::counterbore ? form.head_depth : form.kind == HoleKind::countersink ? sink_depth(form) : 0;
}

std::optional<Failure> refused(const HoleForm &form) {
    const auto bad = [](std::string reason) { return Failure{kernel::Error::bad_input, std::move(reason)}; };
    if (!(form.diameter > 0.01 && form.diameter < 1000))
        return bad("The diameter of the hole must be more than 0.01 mm.");
    if (!form.through && !(form.depth > 0.001))
        return bad("The depth of the hole must be more than 0.");
    if (form.kind == HoleKind::counterbore && !(form.head > form.diameter && form.head_depth > 0.001))
        return bad("The head must be wider than the hole and more than 0 deep.");
    if (form.kind == HoleKind::countersink && !(form.head > form.diameter && form.sink_angle > 1 && form.sink_angle < 179))
        return bad("The head must be wider than the hole, at an angle between 1° and 179°.");
    if (form.kind == HoleKind::countersink && !form.through && sink_depth(form) >= form.depth)
        return bad("The hole must be deeper than its countersink.");
    if (form.kind == HoleKind::counterbore && !form.through && form.head_depth >= form.depth)
        return bad("The hole must be deeper than its counterbore.");
    if (form.kind == HoleKind::slot && !(form.length >= 0 && std::isfinite(form.length)))
        return bad("The length of a slot cannot be below 0.");
    return std::nullopt;
}

kernel::Plane hole_frame(const kernel::Plane &face) {
    const Vec3 normal = unit(face.normal);
    return {times(normal, dot(face.origin, normal)), kernel::level_axis(normal), normal};
}

Vec3 on_frame(const kernel::Plane &frame, double x, double y) {
    return plus(frame.origin, plus(times(frame.x_axis, x), times(y_of(frame), y)));
}

Point2 in_frame(const kernel::Plane &frame, const Vec3 &point) {
    const Vec3 from = plus(point, times(frame.origin, -1));
    return {dot(from, frame.x_axis), dot(from, y_of(frame))};
}

kernel::Result<Named> hole_tool(const HoleForm &form, const kernel::Plane &frame, const Point2 &at, double reach,
                                const std::string &prefix) {
    if (auto failure = refused(form))
        return *failure;
    const Vec3 centre = on_frame(frame, at.x, at.y);
    if (form.kind == HoleKind::slot && form.length > 0)
        return slot_tool(form, frame, centre, reach, prefix);
    return round_tool(form, frame, centre, reach, prefix);
}

kernel::Result<std::optional<double>> room_at(const kernel::Shape &body, const kernel::Plane &frame, const Point2 &at) {
    const Vec3 start = plus(on_frame(frame, at.x, at.y), times(frame.normal, ABOVE));
    const auto along = kernel::crossings(body, start, times(frame.normal, -1));
    if (!along)
        return along.failure();
    // On the face, the line enters the body where the face is and leaves it at the far side.
    if (along->size() < 2 || std::abs(along->front() - ABOVE) > 1e-4)
        return std::optional<double>();
    return std::optional<double>((*along)[1] - ABOVE);
}

kernel::Result<Point2> on_round_edge(const kernel::Shape &body, std::uint32_t edge, const kernel::Plane &frame, double radius,
                                     double angle) {
    const auto size = kernel::size_of(body, kernel::Part::edge, edge);
    if (!size)
        return size.failure();
    if (!size->centre)
        return Failure{kernel::Error::bad_input, "The edge that the holes are centred on is not round."};
    const Point2 centre = in_frame(frame, *size->centre);
    return Point2{centre.x + radius * std::cos(radians(angle)), centre.y + radius * std::sin(radians(angle))};
}

} // namespace features
