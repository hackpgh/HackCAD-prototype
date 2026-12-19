/**
 * @file
 * The axes of the origin and of a sketch for Revolve (R-FEAT-005 C1, SCR-MODEL-13.E2).
 */
#include "revolve_axes.h"

#include "region_pick.h"
#include "renderer.h"
#include "sketch_geometry.h"
#include "viewport.h"

#include <QCoreApplication>
#include <QJsonObject>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace {

using render::Vec3;

constexpr double ON = 1e-6;    ///< In mm: a point this near a line or a plane lies on it.
constexpr double PAST = 1.1;   ///< How far the axes reach past the sketches.
constexpr int PIECES = 32;     ///< Of an axis, so that it is picked where it is seen also in perspective.

struct OriginAxis {
    const char *name;
    Vec3 along;
};

constexpr std::array<OriginAxis, 3> ORIGIN{{{"origin-x", {1, 0, 0}}, {"origin-y", {0, 1, 0}}, {"origin-z", {0, 0, 1}}}};

/** Whether a line through `at` along `along` (of length 1) is the line through the origin along `axis`. */
bool isOriginLine(const Vec3 &at, const Vec3 &along, const Vec3 &axis) {
    return render::length(render::cross(along, axis)) < ON && render::length(render::cross(at, axis)) < ON;
}

} // namespace

std::vector<RevolveAxis> revolveAxes(double half, const SketchState *sketch) {
    std::vector<RevolveAxis> axes;
    for (std::size_t i = 0; i < ORIGIN.size(); ++i)
        axes.push_back({.name = QLatin1String(ORIGIN[i].name), .colour = int(i), .from = ORIGIN[i].along * -half, .to = ORIGIN[i].along * half});
    if (!sketch)
        return axes;
    const auto &place = sketch->place;
    const std::array<std::pair<const char *, Vec3>, 2> own{{{"x", place.x}, {"y", place.y()}}};
    for (std::size_t i = 0; i < own.size(); ++i) {
        const auto &[name, along] = own[i];
        if (std::any_of(ORIGIN.begin(), ORIGIN.end(), [&](const OriginAxis &axis) { return isOriginLine(place.origin, along, axis.along); }))
            continue;
        axes.push_back({.name = QLatin1String(name), .colour = int(i), .from = place.origin - along * half, .to = place.origin + along * half});
    }
    return axes;
}

double axisHalf(const Viewport &viewport, const std::vector<SketchState> &sketches) {
    double half = render::origin_plane_half(viewport.scene().bounds());
    for (const auto &sketch : sketches)
        for (const auto &value : sketch.entities)
            for (const auto &point : outlineOf(value.toObject()))
                half = std::max(half, PAST * render::length(sketch.place.at(point)));
    return half;
}

std::optional<RevolveAxis> axisAt(const Viewport &viewport, const std::vector<RevolveAxis> &axes, const QPointF &at, double reach) {
    const render::Size size{double(viewport.width()), double(viewport.height())};
    const auto &camera = viewport.camera();
    const render::Vec2 pointer{at.x(), at.y()};
    const auto ray = camera.ray(pointer, size);
    std::optional<RevolveAxis> best;
    double bestAway = reach;
    for (const auto &axis : axes) {
        // The pieces of the axis in front of the eye; the nearest point of the nearest one.
        for (int i = 0; i < PIECES; ++i) {
            const Vec3 a = axis.from + (axis.to - axis.from) * (double(i) / PIECES);
            const Vec3 b = axis.from + (axis.to - axis.from) * (double(i + 1) / PIECES);
            const auto pa = camera.project(a, size), pb = camera.project(b, size);
            if (camera.perspective && (pa.depth <= 0 || pb.depth <= 0))
                continue;
            const auto piece = pb.at - pa.at;
            const double long2 = render::dot(piece, piece);
            const double t = long2 > 0 ? std::clamp(render::dot(pointer - pa.at, piece) / long2, 0.0, 1.0) : 0.0;
            const double away = render::length(pa.at + piece * t - pointer);
            if (away > bestAway)
                continue;
            const Vec3 point = a + (b - a) * t;
            if (isHiddenAt(viewport, at, render::dot(point - ray.from, ray.direction)))
                continue;
            best = axis;
            bestAway = away;
        }
    }
    return best;
}

bool isRevolveAxis(const QString &name) {
    return name == QLatin1String("x") || name == QLatin1String("y") ||
           std::any_of(ORIGIN.begin(), ORIGIN.end(), [&](const OriginAxis &axis) { return name == QLatin1String(axis.name); });
}

std::optional<std::pair<render::Vec2, render::Vec2>> axisInSketch(const SketchState &sketch, const QString &name) {
    if (name == QLatin1String("x"))
        return std::pair{render::Vec2{0, 0}, render::Vec2{1, 0}};
    if (name == QLatin1String("y"))
        return std::pair{render::Vec2{0, 0}, render::Vec2{0, 1}};
    const auto found = std::find_if(ORIGIN.begin(), ORIGIN.end(), [&](const OriginAxis &axis) { return name == QLatin1String(axis.name); });
    if (found == ORIGIN.end())
        return std::nullopt;
    const auto &place = sketch.place;
    if (std::abs(render::dot(found->along, place.normal)) > ON || std::abs(render::dot(-place.origin, place.normal)) > ON)
        return std::nullopt; // not in the plane of the sketch (R-FEAT-005 C3)
    return std::pair{place.from({0, 0, 0}), place.from(found->along)};
}

QString axisWords(const QString &name) {
    if (name == QLatin1String("origin-x"))
        return QCoreApplication::translate("RevolveAxes", "X");
    if (name == QLatin1String("origin-y"))
        return QCoreApplication::translate("RevolveAxes", "Y");
    if (name == QLatin1String("origin-z"))
        return QCoreApplication::translate("RevolveAxes", "Z");
    if (name == QLatin1String("x"))
        return QCoreApplication::translate("RevolveAxes", "Sketch x");
    if (name == QLatin1String("y"))
        return QCoreApplication::translate("RevolveAxes", "Sketch y");
    return name;
}
