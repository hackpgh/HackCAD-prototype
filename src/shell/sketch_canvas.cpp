#include "sketch_canvas.h"

#include "theme.h"

#include <QJsonDocument>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace {

constexpr double DISTANCE = 20;  ///< At least between two lines of the grid, in units of the desktop at 100 %.
constexpr double ORIGIN = 5;     ///< The radius of the circle around the origin, likewise.
constexpr double OFFERED = 110;  ///< From the middle of a plane on offer to its sides, likewise.
constexpr double EMPTY = 100;    ///< What a sketch on a plane shows at first, in millimetres.

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

render::Vec2 point(const QJsonValue &numbers) {
    const auto list = numbers.toArray();
    return {list[0].toDouble(), list[1].toDouble()};
}

/** Adds one shape, or a small cross for a point. */
void add(render::Drawing &drawing, const QJsonObject &entity) {
    constexpr double ROUND = 2 * std::numbers::pi;
    const auto kind = entity[QLatin1String("kind")].toString();
    const auto centre = point(entity[QLatin1String("center")]);
    const double radius = entity[QLatin1String("radius")].toDouble();
    if (kind == QLatin1String("line")) {
        drawing.line({point(entity[QLatin1String("start")]), point(entity[QLatin1String("end")])});
    } else if (kind == QLatin1String("circle")) {
        drawing.arc(centre, {radius, 0}, radius, 0, ROUND);
    } else if (kind == QLatin1String("arc")) {
        const double from = entity[QLatin1String("startAngle")].toDouble();
        double by = std::fmod(entity[QLatin1String("endAngle")].toDouble() - from, ROUND);
        if (by <= 0)
            by += ROUND;
        drawing.arc(centre, {radius, 0}, radius, from, by);
    } else if (kind == QLatin1String("ellipse")) {
        const auto focus = point(entity[QLatin1String("focus")]) - centre;
        const double small = entity[QLatin1String("minorRadius")].toDouble(), away = render::length(focus);
        const double large = std::hypot(small, away);
        drawing.arc(centre, away > 0 ? focus * (large / away) : render::Vec2{large, 0}, small, 0, ROUND);
    } else if (kind == QLatin1String("point")) {
        const auto at = point(entity[QLatin1String("position")]);
        drawing.line({{at.x - 1, at.y}, {at.x + 1, at.y}});
        drawing.line({{at.x, at.y - 1}, {at.x, at.y + 1}});
    }
}

std::shared_ptr<const render::Body> shapes(const SketchState &sketch) {
    render::Drawing drawing(sketch.place);
    for (const auto &entity : sketch.entities)
        add(drawing, entity.toObject());
    return drawing.body();
}

} // namespace

render::Vec3 readVector(const QJsonArray &numbers) { return {numbers[0].toDouble(), numbers[1].toDouble(), numbers[2].toDouble()}; }

render::Plane readPlane(const QJsonObject &plane) {
    return {readVector(plane[QLatin1String("origin")].toArray()), readVector(plane[QLatin1String("x")].toArray()),
            readVector(plane[QLatin1String("normal")].toArray())};
}

std::optional<SketchState> readSketch(const Project &project, const QString &id) {
    const auto text = project.query(QStringLiteral("sketch"), QJsonDocument(QJsonObject{{QStringLiteral("sketch"), id}}).toJson());
    const auto json = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (!json.contains(QLatin1String("place")))
        return {};
    SketchState sketch;
    sketch.id = id;
    sketch.name = json[QLatin1String("name")].toString();
    sketch.part = json[QLatin1String("part")].toString();
    sketch.lostFace = json[QLatin1String("status")].toString() == QLatin1String("face lost");
    sketch.place = readPlane(json[QLatin1String("place")].toObject());
    sketch.width = json[QLatin1String("width")].toDouble();
    sketch.height = json[QLatin1String("height")].toDouble();
    sketch.entities = json[QLatin1String("entities")].toArray();
    sketch.attachment = json[QLatin1String("attachment")].toObject();
    return sketch;
}

render::GridSteps gridSteps(const Project &project) {
    const auto units = project.units().id;
    return units == QLatin1String("in_fractions") ? render::GridSteps::inch_fractions
           : units == QLatin1String("in_decimals") ? render::GridSteps::inches
                                                    : render::GridSteps::millimetres;
}

render::Camera straightOn(const SketchState &sketch, const render::Camera &now, const render::Size &view, const std::optional<render::Vec3> &also) {
    constexpr double DEGREES = 180 / std::numbers::pi;
    const auto &normal = sketch.place.normal;
    render::Direction direction{0, std::asin(std::clamp(normal.z, -1.0, 1.0)) * DEGREES};
    if (std::hypot(normal.x, normal.y) > 1e-6) {
        direction.azimuth = std::atan2(normal.x, -normal.y) * DEGREES;
    } else { // any azimuth looks straight down, so the one with a side of the sketch level
        direction.elevation = normal.z > 0 ? 90 : -90;
        direction.azimuth = std::remainder(std::atan2(sketch.place.x.y, sketch.place.x.x) * DEGREES, 90.0);
    }

    const double width = sketch.width > 0 ? sketch.width : EMPTY, height = sketch.height > 0 ? sketch.height : EMPTY;
    std::vector<render::Vec3> points;
    for (const double x : {-0.5, 0.5})
        for (const double y : {-0.5, 0.5})
            points.push_back(sketch.place.at({x * width, y * height}));
    if (const auto drawn = shapes(sketch))
        for (const auto &piece : drawn->segments)
            for (const auto &end : {piece.from, piece.to})
                points.push_back({end[0], end[1], end[2]});

    if (also)
        points.push_back(*also);

    render::Camera camera = now;
    camera.tilt = 0;
    camera.centre = sketch.place.origin;
    camera.turn_to(direction, sketch.place.origin);
    camera.fit(points, view);
    return camera;
}

void SketchCanvas::show(std::optional<SketchState> sketch) {
    m_sketch = std::move(sketch);
    m_shapes = m_sketch ? shapes(*m_sketch) : nullptr;
    m_grid.reset();
    m_origin.reset();
}

void SketchCanvas::offer(std::optional<render::Plane> plane) {
    m_offer = std::move(plane);
    m_offered.reset();
}

void SketchCanvas::draw(render::View &view, const ViewColours &colours, render::GridSteps steps) {
    if (m_sketch) {
        drawGrid(view, colours, steps);
        const double pixel = view.camera.pixel(m_sketch->place.origin, view.size) * view.scale;
        if (!m_origin || pixel != m_originPixel) {
            m_originPixel = pixel;
            const double radius = ORIGIN * pixel, arm = 2 * radius;
            render::Drawing origin(m_sketch->place);
            origin.arc({}, {radius, 0}, radius, 0, 2 * std::numbers::pi);
            origin.line({{-arm, 0}, {arm, 0}});
            origin.line({{0, -arm}, {0, arm}});
            m_origin = origin.body();
        }
        view.layers.push_back({.body = m_origin, .fill = {}, .line = colour(colours.planeEdge), .width = 1.25, .over = true});
        if (m_shapes)
            view.layers.push_back({.body = m_shapes, .fill = {}, .line = colour(colours.edge), .width = 2, .over = true});
    }
    if (m_offer) {
        const double pixel = view.camera.pixel(m_offer->origin, view.size) * view.scale;
        if (!m_offered || pixel != m_offerPixel) {
            m_offerPixel = pixel;
            const double half = OFFERED * pixel;
            render::Drawing plane(*m_offer);
            plane.rectangle({-half, -half}, {half, half});
            plane.line({{-half / 8, 0}, {half / 8, 0}}); // the point that it goes through
            plane.line({{0, -half / 8}, {0, half / 8}});
            m_offered = plane.body();
        }
        auto fill = colour(colours.hoverFace);
        fill.alpha = 0.45;
        view.layers.push_back({.body = m_offered, .fill = fill, .line = colour(colours.hoverEdge), .width = 2, .over = true});
    }
}

/** Adds the lines that the view can show, as far apart as the zoom asks for. */
void SketchCanvas::drawGrid(render::View &view, const ViewColours &colours, render::GridSteps steps) {
    const auto &place = m_sketch->place;
    const render::Vec2 middle{view.size.width / 2, view.size.height / 2};
    auto seen = place.origin; // when the view looks along the plane
    if (std::abs(dot(view.camera.back(), place.normal)) > 0.2)
        seen = render::meet(view.camera.ray(middle, view.size), place).value_or(seen);
    const double pixel = view.camera.pixel(seen, view.size);
    const double step = render::grid_step(DISTANCE * view.scale * pixel, steps);
    const int lines = int(std::ceil(1.5 * std::hypot(view.size.width, view.size.height) * pixel / step));
    const auto at = place.from(seen);
    const render::Vec2 around{std::round(at.x / step) * step, std::round(at.y / step) * step};
    if (!m_grid || step != m_step || around != m_middle || lines > m_lines) {
        m_step = step;
        m_middle = around;
        m_lines = lines + lines / 4; // so that not every turn of the wheel makes a new one
        m_grid = render::grid(place, step, around, m_lines);
    }
    view.layers.push_back({.body = m_grid, .fill = {}, .line = colour(colours.grid), .width = 1});
}
