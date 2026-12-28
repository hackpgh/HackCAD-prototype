/**
 * @file
 * Picking regions and curves of sketches in the 3D view (R-FEAT-004 to R-FEAT-007).
 */
#include "region_pick.h"

#include "project.h"
#include "sketch_geometry.h"
#include "viewport.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace {

constexpr double IN_FRONT = 0.01; ///< In mm: a region this close in front of a face lies on it, and wins.

render::Size sizeOf(const Viewport &viewport) { return {double(viewport.width()), double(viewport.height())}; }

} // namespace

double areaOfOutline(const std::vector<render::Vec2> &outline) {
    double twice = 0;
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const auto &a = outline[i], &b = outline[(i + 1) % outline.size()];
        twice += a.x * b.y - b.x * a.y;
    }
    return std::abs(twice) / 2;
}

bool isInRegion(const SketchState::Region &region, const render::Vec2 &point) {
    if (region.isText) // whose letters stand side by side, each with its holes
        return std::ranges::count_if(region.outlines, [&](const auto &outline) { return isInside(outline, point); }) % 2 == 1;
    if (region.outlines.empty() || !isInside(region.outlines[0], point))
        return false;
    return std::none_of(region.outlines.begin() + 1, region.outlines.end(), [&](const auto &hole) { return isInside(hole, point); });
}

namespace {

/** A point inside a region, not on its outlines: the middle of its outer outline, else one just inside an edge of it. */
std::optional<render::Vec2> pointIn(const SketchState::Region &region) {
    if (region.outlines.empty() || region.outlines[0].size() < 3)
        return std::nullopt;
    const auto &outer = region.outlines[0];
    render::Vec2 middle{0, 0};
    for (const auto &point : outer)
        middle = middle + point;
    middle = middle * (1.0 / double(outer.size()));
    if (isInRegion(region, middle))
        return middle;
    for (std::size_t i = 0; i < outer.size(); ++i) {
        const auto &a = outer[i];
        const auto &b = outer[(i + 1) % outer.size()];
        const auto along = b - a;
        const double size = std::hypot(along.x, along.y);
        if (size <= 0)
            continue;
        const render::Vec2 across{-along.y / size, along.x / size};
        const auto mid = (a + b) * 0.5;
        for (const double side : {1e-3 * size, -1e-3 * size})
            if (const auto point = mid + across * side; isInRegion(region, point))
                return point;
    }
    return std::nullopt;
}

} // namespace

QStringList materialRegions(const SketchState &sketch) {
    QStringList names;
    for (const auto &region : sketch.regions) {
        const auto point = pointIn(region);
        if (!point)
            continue;
        const auto around = std::ranges::count_if(sketch.regions, [&](const SketchState::Region &other) {
            return &other != &region && !other.outlines.empty() && (other.isText ? isInRegion(other, *point) : isInside(other.outlines[0], *point));
        });
        if (around % 2 == 0)
            names << region.name;
    }
    return names;
}

void addOutlines(render::Drawing &drawing, const SketchState::Region &region) {
    for (auto line : region.outlines) {
        line.push_back(line.front());
        drawing.line(line);
    }
}

std::optional<RegionHit> regionAt(const Viewport &viewport, const std::vector<SketchState> &sketches, const QPointF &at) {
    const auto ray = viewport.camera().ray({at.x(), at.y()}, sizeOf(viewport));
    std::optional<RegionHit> best;
    double bestArea = 0;
    for (const auto &sketch : sketches) {
        const auto point = render::meet(ray, sketch.place);
        if (!point)
            continue;
        const double along = render::dot(*point - ray.from, ray.direction);
        if (along < 0)
            continue;
        const auto in = sketch.place.from(*point);
        for (const auto &region : sketch.regions) {
            if (!isInRegion(region, in))
                continue;
            double area = areaOfOutline(region.outlines[0]);
            if (region.isText)
                for (std::size_t i = 1; i < region.outlines.size(); ++i)
                    area += areaOfOutline(region.outlines[i]);
            if (!best || along < best->along - IN_FRONT || (std::abs(along - best->along) <= IN_FRONT && area < bestArea)) {
                best = RegionHit{.sketch = sketch.id, .region = region.name, .along = along};
                bestArea = area;
            }
        }
    }
    return best;
}

QJsonObject nameOfFace(const Project &project, const render::Item &face, QString *why) {
    const QJsonObject args{{QStringLiteral("body"), QString::fromStdString(face.body)}, {QStringLiteral("face"), double(face.number)}};
    const auto text = project.query(QStringLiteral("face_name"), QJsonDocument(args).toJson(QJsonDocument::Compact), why);
    return QJsonDocument::fromJson(text.value_or(QByteArray())).object();
}

std::optional<render::Hit> faceAt(const Viewport &viewport, const QPointF &at) {
    auto hit = viewport.scene().pick(viewport.camera(), sizeOf(viewport), {at.x(), at.y()}, 0);
    if (!hit || hit->item.kind != render::Kind::face)
        return {};
    return hit;
}

std::optional<render::Vec3> flatNormal(const render::Scene &scene, const render::Item &item) {
    const auto found = scene.bodies().find(item.body);
    if (found == scene.bodies().end() || item.number == 0 || item.number >= found->second->faces.size())
        return {};
    const auto &body = *found->second;
    const auto range = body.faces[item.number];
    std::optional<render::Vec3> first;
    for (std::uint32_t i = range.first; i < range.first + range.count; ++i) {
        const auto &n = body.vertices[body.triangles[i]].normal;
        const auto normal = render::normalized({n[0], n[1], n[2]});
        if (!first)
            first = normal;
        else if (render::dot(*first, normal) < 1 - 1e-5)
            return {};
    }
    return first;
}

bool isHiddenAt(const Viewport &viewport, const QPointF &at, double along) {
    const auto face = faceAt(viewport, at);
    if (!face)
        return false;
    const auto ray = viewport.camera().ray({at.x(), at.y()}, sizeOf(viewport));
    return along > render::dot(face->point - ray.from, ray.direction) + IN_FRONT;
}

std::optional<RegionHit> visibleRegionAt(const Viewport &viewport, const std::vector<SketchState> &sketches, const QPointF &at) {
    auto region = regionAt(viewport, sketches, at);
    if (!region || isHiddenAt(viewport, at, region->along))
        return {};
    return region;
}

std::optional<CurveHit> curveAt(const Viewport &viewport, const std::vector<SketchState> &sketches, const QPointF &at, double reach,
                                const QString &only) {
    const auto size = sizeOf(viewport);
    const auto &camera = viewport.camera();
    const render::Vec2 pointer{at.x(), at.y()};
    std::optional<CurveHit> best;
    for (const auto &sketch : sketches) {
        if (!only.isEmpty() && sketch.id != only)
            continue;
        for (const auto &value : sketch.entities) {
            const auto entity = value.toObject();
            if (entity[QLatin1String("kind")].toString() == QLatin1String("point") || !overlayOf(entity).isEmpty())
                continue; // a reference is no curve of this sketch (R-SKT-041 C5)
            std::vector<render::Vec2> onScreen; // the curve as the view shows it
            bool isSeen = true;
            for (const auto &point : outlineOf(entity)) {
                const auto projected = camera.project(sketch.place.at(point), size);
                isSeen = isSeen && (!camera.perspective || projected.depth > 0);
                onScreen.push_back(projected.at);
            }
            if (!isSeen || onScreen.size() < 2)
                continue;
            const double away = distanceTo(onScreen, pointer);
            if (away <= reach && (!best || away < best->away))
                best = CurveHit{.sketch = sketch.id,
                                .curve = entity[QLatin1String("id")].toString(),
                                .isConstruction = entity[QLatin1String("construction")].toBool(),
                                .away = away};
        }
    }
    return best;
}

QStringList constructionLines(const SketchState &sketch) {
    QStringList lines;
    for (const auto &value : sketch.entities) {
        const auto entity = value.toObject();
        if (overlayOf(entity).isEmpty() && entity[QLatin1String("construction")].toBool() && entity[QLatin1String("kind")].toString() == QLatin1String("line"))
            lines << entity[QLatin1String("id")].toString();
    }
    return lines;
}
