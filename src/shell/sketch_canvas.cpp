#include "sketch_canvas.h"

#include "sketch_geometry.h"
#include "theme.h"

#include <QJsonDocument>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>

namespace {

constexpr double DISTANCE = 20;  ///< At least between two lines of the grid, in units of the desktop at 100 %.
constexpr double ORIGIN = 5;     ///< The radius of the circle around the origin, likewise.
constexpr double DASH = 7;       ///< The dashes of a construction line, likewise.
constexpr double CROSSING = 10;  ///< The radius of the circle around a crossing, likewise.
constexpr double OFFERED = 110;  ///< From the middle of a plane on offer to its sides, likewise.
constexpr double EMPTY = 100;    ///< What a sketch on a plane shows at first, in millimetres.

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

/** The shapes as lines; construction lines have dashes of a length in millimetres, unless that is 0. */
std::shared_ptr<const render::Body> shapes(const SketchState &sketch, double dash) {
    render::Drawing drawing(sketch.place);
    for (const auto &value : sketch.entities) {
        const auto entity = value.toObject();
        if (entity[QLatin1String("kind")].toString() == QLatin1String("point")) { // a small cross
            const auto at = readPoint(entity[QLatin1String("position")]);
            drawing.line({{at.x - 1, at.y}, {at.x + 1, at.y}});
            drawing.line({{at.x, at.y - 1}, {at.x, at.y + 1}});
        } else if (dash > 0 && entity[QLatin1String("construction")].toBool()) {
            drawing.dashed(outlineOf(entity), dash);
        } else {
            drawing.line(outlineOf(entity));
        }
    }
    return drawing.body();
}

/** The surfaces of all regions. A region inside another one is under the same coat, so that the colour is the same everywhere. */
std::shared_ptr<const render::Body> fills(const SketchState &sketch) {
    render::Drawing drawing(sketch.place);
    for (const auto &region : sketch.regions) {
        const auto inside = [&](const SketchState::Region &other) {
            if (&other == &region)
                return false;
            // The outline of a neighbour may touch, so most of the points decide.
            const auto &points = region.outlines[0];
            const auto in = std::count_if(points.begin(), points.end(), [&](const render::Vec2 &p) { return isInside(other.outlines[0], p); });
            return std::size_t(in) * 2 > points.size();
        };
        if (std::none_of(sketch.regions.begin(), sketch.regions.end(), inside))
            drawing.fill(region.outlines[0]);
    }
    return drawing.body();
}

bool hasConstruction(const SketchState &sketch) {
    return std::any_of(sketch.entities.begin(), sketch.entities.end(),
                       [](const QJsonValue &entity) { return entity[QLatin1String("construction")].toBool(); });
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
    sketch.crossings = json[QLatin1String("crossings")].toArray();
    for (const auto &value : json[QLatin1String("regions")].toArray()) {
        SketchState::Region region{value[QLatin1String("name")].toString(), {}};
        for (const auto &outline : value[QLatin1String("outlines")].toArray()) {
            region.outlines.emplace_back();
            for (const auto &corner : outline.toArray())
                region.outlines.back().push_back(readPoint(corner));
        }
        if (!region.outlines.empty())
            sketch.regions.push_back(std::move(region));
    }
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
    if (const auto drawn = shapes(sketch, 0))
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
    m_fills = m_sketch ? fills(*m_sketch) : nullptr;
    m_shapes.reset();
    m_outline.reset();
    m_crossings.reset();
    m_grid.reset();
    m_origin.reset();
}

void SketchCanvas::hover(std::optional<std::size_t> region) {
    m_outline.reset();
    if (!m_sketch || !region || *region >= m_sketch->regions.size())
        return;
    render::Drawing drawing(m_sketch->place);
    for (auto outline : m_sketch->regions[*region].outlines) {
        outline.push_back(outline.front());
        drawing.line(outline);
    }
    m_outline = drawing.body();
}

void SketchCanvas::offer(std::optional<render::Plane> plane) {
    m_offer = std::move(plane);
    m_offered.reset();
}

void SketchCanvas::draw(render::View &view, const ViewColours &colours, render::GridSteps steps) {
    if (m_sketch) {
        drawGrid(view, colours, steps);
        if (m_fills) {
            auto fill = colour(colours.accent);
            fill.alpha = 0.16F;
            view.layers.push_back({.body = m_fills, .fill = fill, .line = {}, .width = 0, .over = true});
        }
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
        if (!m_shapes || (pixel != m_dashPixel && hasConstruction(*m_sketch))) {
            m_dashPixel = pixel;
            m_shapes = shapes(*m_sketch, DASH * pixel);
        }
        if (m_shapes)
            view.layers.push_back({.body = m_shapes, .fill = {}, .line = colour(colours.edge), .width = 2, .over = true});
        if (m_outline)
            view.layers.push_back({.body = m_outline, .fill = {}, .line = colour(colours.hoverEdge), .width = 3.5, .over = true});
        if (!m_sketch->crossings.isEmpty())
            drawCrossings(view, pixel);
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

/** Adds a red circle around each place where an outline crosses itself, SCR-SKETCH-01.S5. */
void SketchCanvas::drawCrossings(render::View &view, double pixel) {
    if (!m_crossings || pixel != m_crossingPixel) {
        m_crossingPixel = pixel;
        render::Drawing circles(m_sketch->place);
        for (const auto &crossing : m_sketch->crossings)
            circles.arc(readPoint(crossing[QLatin1String("at")]), {CROSSING * pixel, 0}, CROSSING * pixel, 0, 2 * std::numbers::pi);
        m_crossings = circles.body();
    }
    const bool dark = view.style.background.red + view.style.background.green + view.style.background.blue < 1.5F;
    view.layers.push_back({.body = m_crossings, .fill = {}, .line = colour(QColor(dark ? 0xff8a80 : 0xc62828)), .width = 2.5, .over = true});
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
