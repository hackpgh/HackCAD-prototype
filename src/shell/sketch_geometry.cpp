#include "sketch_geometry.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <vector>

using render::Vec2;

namespace {

constexpr double ROUND = 2 * std::numbers::pi;

} // namespace

Vec2 readPoint(const QJsonValue &numbers) {
    const auto list = numbers.toArray();
    return {list[0].toDouble(), list[1].toDouble()};
}

QJsonArray writePoint(const Vec2 &point) { return {point.x, point.y}; }

std::vector<Vec2> outlineOf(const QJsonObject &entity) {
    const auto kind = entity[QLatin1String("kind")].toString();
    const auto centre = readPoint(entity[QLatin1String("center")]);
    const double radius = entity[QLatin1String("radius")].toDouble();
    if (kind == QLatin1String("line"))
        return {readPoint(entity[QLatin1String("start")]), readPoint(entity[QLatin1String("end")])};
    if (kind == QLatin1String("circle"))
        return render::arc_points(centre, {radius, 0}, radius, 0, ROUND);
    if (kind == QLatin1String("arc")) {
        const double from = entity[QLatin1String("startAngle")].toDouble();
        double by = std::fmod(entity[QLatin1String("endAngle")].toDouble() - from, ROUND);
        if (by <= 0)
            by += ROUND;
        return render::arc_points(centre, {radius, 0}, radius, from, by);
    }
    if (kind == QLatin1String("ellipse")) {
        const auto focus = readPoint(entity[QLatin1String("focus")]) - centre;
        const double smaller = entity[QLatin1String("minorRadius")].toDouble(), away = length(focus);
        const double large = std::hypot(smaller, away);
        return render::arc_points(centre, away > 0 ? focus * (large / away) : Vec2{large, 0}, smaller, 0, ROUND);
    }
    std::vector<Vec2> line; // a spline has points of its own, and the core says where it runs between them
    for (const auto &point : entity[QLatin1String("outline")].toArray())
        line.push_back(readPoint(point));
    return line;
}

std::vector<SketchSpot> spotsOf(const QJsonObject &entity) {
    const auto id = entity[QLatin1String("id")].toString(), kind = entity[QLatin1String("kind")].toString();
    if (kind == QLatin1String("point"))
        return {{id, {}, readPoint(entity[QLatin1String("position")])}};
    const auto start = QStringLiteral("start"), end = QStringLiteral("end");
    if (kind == QLatin1String("line"))
        return {{id, start, readPoint(entity[start])}, {id, end, readPoint(entity[end])}};
    if (kind == QLatin1String("spline")) // its points are shapes themselves
        return {};
    const auto centre = readPoint(entity[QLatin1String("center")]);
    std::vector<SketchSpot> spots;
    if (kind == QLatin1String("arc")) {
        const double radius = entity[QLatin1String("radius")].toDouble();
        const auto on = [&](const char *angle) {
            const double at = entity[QLatin1String(angle)].toDouble();
            return centre + Vec2{std::cos(at), std::sin(at)} * radius;
        };
        spots = {{id, start, on("startAngle")}, {id, end, on("endAngle")}};
    }
    spots.push_back({id, QStringLiteral("center"), centre});
    return spots;
}

QJsonObject entityOf(const QJsonArray &entities, const QString &id) {
    for (const auto &value : entities)
        if (auto entity = value.toObject(); entity[QLatin1String("id")].toString() == id)
            return entity;
    return {};
}

std::optional<Vec2> placeOf(const QJsonArray &entities, const QString &entity, const QString &at) {
    const auto found = entityOf(entities, entity);
    if (!found.isEmpty())
        for (const auto &spot : spotsOf(found))
            if (spot.at == at)
                return spot.place;
    return {};
}

double distanceTo(const std::vector<Vec2> &line, const Vec2 &point) {
    double nearest = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i + 1 < line.size(); ++i) {
        const auto way = line[i + 1] - line[i];
        const double size = dot(way, way);
        const double along = size > 0 ? std::clamp(dot(point - line[i], way) / size, 0.0, 1.0) : 0;
        nearest = std::min(nearest, length(point - line[i] - way * along));
    }
    return nearest;
}

bool isInside(const std::vector<Vec2> &outline, const Vec2 &point) {
    bool inside = false;
    for (std::size_t i = 0, j = outline.size() - 1; i < outline.size(); j = i++) {
        const auto &a = outline[i], &b = outline[j];
        if ((a.y > point.y) != (b.y > point.y) && point.x < (b.x - a.x) * (point.y - a.y) / (b.y - a.y) + a.x)
            inside = !inside;
    }
    return inside;
}

std::optional<Vec2> SketchSight::under(const QPointF &place) const {
    const auto ray = m_camera.ray({place.x(), place.y()}, m_view);
    if (std::abs(dot(normalized(ray.direction), m_plane.normal)) < 0.05)
        return {};
    const auto point = render::meet(ray, m_plane);
    if (!point || (m_camera.perspective && dot(*point - ray.from, ray.direction) <= 0)) // behind the viewer
        return {};
    return m_plane.from(*point);
}

QPointF SketchSight::seen(const Vec2 &point) const {
    const auto at = m_camera.project(m_plane.at(point), m_view).at;
    return {at.x, at.y};
}
