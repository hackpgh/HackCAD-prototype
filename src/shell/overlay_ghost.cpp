#include "overlay_ghost.h"

#include "drawing.h"
#include "interface_scale.h"
#include "sketch_geometry.h"
#include "theme.h"

#include <QColor>
#include <QJsonObject>
#include <QLineF>

#include <functional>
#include <optional>

namespace {

constexpr double DASH = 7; ///< As the canvas draws references.

render::Colour colour(const QColor &c) { return {float(c.redF()), float(c.greenF()), float(c.blueF()), 1}; }

} // namespace

void drawGhost(render::View &view, const ViewColours &colours, const SketchState &sketch, const QJsonArray &entities, bool isReference,
               const std::function<render::Vec2(const render::Vec2 &)> &to) {
    const double pixel = view.camera.pixel(sketch.place.origin, view.size) * view.scale;
    render::Drawing lines(sketch.place), help(sketch.place);
    for (const auto &value : entities) {
        const auto entity = value.toObject();
        auto line = outlineOf(entity);
        if (line.size() < 2)
            continue;
        for (auto &point : line)
            point = to(point);
        if (isReference)
            lines.dashed(line, DASH * pixel);
        else if (entity[QLatin1String("construction")].toBool())
            help.dashed(line, DASH * pixel);
        else
            lines.line(line);
    }
    const auto shade = colour(isReference ? colours.overlay : colours.sketchFree);
    if (!lines.empty())
        view.layers.push_back({.body = lines.body(), .fill = {}, .line = shade, .width = 2, .over = true});
    if (!help.empty())
        view.layers.push_back({.body = help.body(), .fill = {}, .line = shade, .width = 1.25, .over = true});
}

render::Vec2 ghostPlace(const Viewport &viewport, const SketchState &sketch, const QPointF &pointer, const render::Vec2 &otherwise, const QString &except) {
    const SketchSight sight(viewport.camera(), {double(viewport.width()), double(viewport.height())}, sketch.place);
    double nearest = scaled(REACH);
    std::optional<render::Vec2> to;
    const auto take = [&](const render::Vec2 &point) {
        if (const double away = QLineF(sight.seen(point), pointer).length(); away <= nearest) {
            nearest = away;
            to = point;
        }
    };
    take(sketch.originAt());
    for (const auto &value : sketch.entities)
        if (const auto entity = value.toObject(); except.isEmpty() || overlayOf(entity) != except)
            for (const auto &spot : spotsOf(entity))
                take(spot.place);
    return to ? *to : sight.under(pointer).value_or(otherwise);
}
