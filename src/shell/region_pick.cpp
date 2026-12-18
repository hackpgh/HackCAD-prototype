/**
 * @file
 * Picking regions and curves of sketches in the 3D view (R-FEAT-004 to R-FEAT-007).
 */
#include "region_pick.h"

#include "sketch_geometry.h"
#include "viewport.h"

#include <QJsonObject>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <cstddef>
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
    if (region.outlines.empty() || !isInside(region.outlines[0], point))
        return false;
    return std::none_of(region.outlines.begin() + 1, region.outlines.end(), [&](const auto &hole) { return isInside(hole, point); });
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
            const double area = areaOfOutline(region.outlines[0]);
            if (!best || along < best->along - IN_FRONT || (std::abs(along - best->along) <= IN_FRONT && area < bestArea)) {
                best = RegionHit{.sketch = sketch.id, .region = region.name, .along = along};
                bestArea = area;
            }
        }
    }
    return best;
}

std::optional<render::Hit> faceAt(const Viewport &viewport, const QPointF &at) {
    auto hit = viewport.scene().pick(viewport.camera(), sizeOf(viewport), {at.x(), at.y()}, 0);
    if (!hit || hit->item.kind != render::Kind::face)
        return {};
    return hit;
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
            if (entity[QLatin1String("kind")].toString() == QLatin1String("point"))
                continue;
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
        if (entity[QLatin1String("construction")].toBool() && entity[QLatin1String("kind")].toString() == QLatin1String("line"))
            lines << entity[QLatin1String("id")].toString();
    }
    return lines;
}
