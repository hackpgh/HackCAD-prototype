#include "sketch_canvas.h"

#include "sketch_geometry.h"
#include "sketch_glyphs.h"
#include "theme.h"

#include <QJsonDocument>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace {

constexpr double DISTANCE = 20;  ///< At least between two lines of the grid, in units of the desktop at 100 %.
constexpr double DASH = 7;       ///< The dashes of a construction line, likewise.
constexpr double HANDLE = 8;     ///< Across a handle, likewise.
constexpr double CROSSING = 10;  ///< The radius of the circle around a crossing, likewise.
constexpr double OFFERED = 110;  ///< From the middle of a plane on offer to its sides, likewise.
constexpr double EMPTY = 100;    ///< What a sketch on a plane shows at first, in millimetres.

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

/** The red of what is wrong, that can be seen on the background of a view. */
render::Colour warningOver(const render::View &view) {
    const bool dark = view.style.background.red + view.style.background.green + view.style.background.blue < 1.5F;
    return colour(QColor(dark ? 0xff8a80 : 0xc62828));
}

/** Adds a shape as lines, with dashes of a length in millimetres unless that is 0. */
void add(render::Drawing &drawing, const QJsonObject &entity, double dash) {
    if (entity[QLatin1String("kind")].toString() == QLatin1String("point")) { // a small cross
        const auto at = readPoint(entity[QLatin1String("position")]);
        drawing.line({{at.x - 1, at.y}, {at.x + 1, at.y}});
        drawing.line({{at.x, at.y - 1}, {at.x, at.y + 1}});
    } else if (dash > 0) {
        drawing.dashed(outlineOf(entity), dash);
    } else {
        drawing.line(outlineOf(entity));
    }
}

/** Adds the letters of a text; nothing for a line that is none. */
void addLetters(render::Drawing &drawing, const SketchState &sketch, const QString &line) {
    if (const auto *letters = sketch.letters(line))
        for (auto outline : letters->outlines) {
            outline.push_back(outline.front());
            drawing.line(outline);
        }
}

} // namespace

render::Vec3 readVector(const QJsonArray &numbers) { return {numbers[0].toDouble(), numbers[1].toDouble(), numbers[2].toDouble()}; }

render::Plane readPlane(const QJsonObject &plane) {
    return {readVector(plane[QLatin1String("origin")].toArray()), readVector(plane[QLatin1String("x")].toArray()),
            readVector(plane[QLatin1String("normal")].toArray())};
}

const SketchState::Overlay *SketchState::overlay(const QString &wanted) const {
    const auto found = std::find_if(overlays.begin(), overlays.end(), [&](const Overlay &one) { return one.id == wanted; });
    return found == overlays.end() ? nullptr : &*found;
}

const SketchState::Text *SketchState::text(const QString &line) const {
    const auto found = std::find_if(texts.begin(), texts.end(), [&](const Text &one) { return one.line == line; });
    return found == texts.end() ? nullptr : &*found;
}

const SketchState::Region *SketchState::letters(const QString &line) const {
    const auto found = std::find_if(regions.begin(), regions.end(), [&](const Region &one) { return one.isText && one.name == line; });
    return found == regions.end() ? nullptr : &*found;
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
    if (json.contains(QLatin1String("origin")))
        sketch.origin = readPoint(json[QLatin1String("origin")]);
    sketch.width = json[QLatin1String("width")].toDouble();
    sketch.height = json[QLatin1String("height")].toDouble();
    for (const auto &value : json[QLatin1String("overlays")].toArray())
        sketch.overlays.push_back({.id = value[QLatin1String("id")].toString(), .sketch = value[QLatin1String("sketch")].toString(),
                                   .name = value[QLatin1String("name")].toString(), .hidden = value[QLatin1String("hidden")].toBool(),
                                   .lost = value[QLatin1String("lost")].toBool(), .mirrored = value[QLatin1String("mirrored")].toBool(),
                                   .rotation = value[QLatin1String("rotation")].toInt(), .shift = readPoint(value[QLatin1String("shift")])});
    for (const auto &value : json[QLatin1String("entities")].toArray()) {
        const auto *overlay = sketch.overlay(overlayOf(value.toObject()));
        if (!overlay || !overlay->hidden)
            sketch.entities.append(value);
    }
    sketch.constraints = json[QLatin1String("constraints")].toArray();
    sketch.crossings = json[QLatin1String("crossings")].toArray();
    sketch.dimensions = json[QLatin1String("dimensions")].toArray();
    sketch.patterns = json[QLatin1String("patterns")].toArray();
    for (const auto &value : json[QLatin1String("texts")].toArray())
        sketch.texts.push_back({.line = value[QLatin1String("line")].toString(), .words = value[QLatin1String("words")].toString(),
                                .font = value[QLatin1String("font")].toString(), .align = value[QLatin1String("align")].toString(),
                                .height = value[QLatin1String("height")].toString(),
                                .missing = value[QLatin1String("missing")].toVariant().toStringList()});
    for (const auto &value : json[QLatin1String("regions")].toArray()) {
        const auto name = value[QLatin1String("name")].toString();
        SketchState::Region region{.name = name, .outlines = {}, .isText = sketch.text(name) != nullptr};
        for (const auto &outline : value[QLatin1String("outlines")].toArray()) {
            region.outlines.emplace_back();
            for (const auto &corner : outline.toArray())
                region.outlines.back().push_back(readPoint(corner));
        }
        if (!region.outlines.empty())
            sketch.regions.push_back(std::move(region));
    }
    sketch.attachment = json[QLatin1String("attachment")].toObject();
    sketch.faceWords = json[QLatin1String("face_words")].toString();
    return sketch;
}

// A region inside another one is under the same coat, so that the colour is the same everywhere. Letters are only lines.
std::shared_ptr<const render::Body> regionFills(const SketchState &sketch) {
    render::Drawing drawing(sketch.place);
    for (const auto &region : sketch.regions) {
        if (region.isText)
            continue;
        const auto inside = [&](const SketchState::Region &other) {
            if (&other == &region || other.isText)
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

SketchDrawing drawSketch(const SketchState &sketch) {
    constexpr double MARGIN = 0.15;                             // of the larger side of the shapes, on every side
    constexpr double EMPTY_HALF = render::ORIGIN_PLANES.high.x; // mm: half of the origin planes, for a sketch without shapes
    SketchDrawing made;
    const auto &place = sketch.place;
    render::Drawing curves(place);
    render::Vec2 low{std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}, high{-low.x, -low.y};
    const auto add = [&](const auto &outline) {
        curves.line(outline);
        auto &line = made.lines.emplace_back();
        for (const auto &point : outline) {
            line.push_back(place.at(point));
            low = {std::min(low.x, point.x), std::min(low.y, point.y)};
            high = {std::max(high.x, point.x), std::max(high.y, point.y)};
        }
    };
    for (const auto &value : sketch.entities) {
        const auto entity = value.toObject();
        if (entity[QLatin1String("construction")].toBool())
            continue; // only there to help
        const auto outline = outlineOf(entity);
        if (outline.size() < 2)
            continue; // a point
        add(outline);
    }
    for (const auto &region : sketch.regions)
        if (region.isText)
            for (auto outline : region.outlines) {
                outline.push_back(outline.front());
                add(outline);
            }
    const double side = made.lines.empty() ? 0 : std::max(high.x - low.x, high.y - low.y);
    if (side > 0) {
        const double margin = MARGIN * side;
        low = {low.x - margin, low.y - margin};
        high = {high.x + margin, high.y + margin};
    } else {
        low = {-EMPTY_HALF, -EMPTY_HALF};
        high = {EMPTY_HALF, EMPTY_HALF};
    }
    made.corners = {render::Vec2{low.x, low.y}, render::Vec2{high.x, low.y}, render::Vec2{high.x, high.y}, render::Vec2{low.x, high.y}};
    render::Drawing plane(place);
    plane.rectangle(low, high);
    made.plane = plane.body();
    made.fills = regionFills(sketch);
    made.curves = curves.body();
    auto &border = made.border.emplace_back();
    for (const auto &corner : made.corners)
        border.push_back(place.at(corner));
    border.push_back(border.front());
    return made;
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
    render::Drawing shapes(sketch.place);
    for (const auto &entity : sketch.entities)
        add(shapes, entity.toObject(), 0);
    for (const auto &text : sketch.texts)
        addLetters(shapes, sketch, text.line);
    if (const auto drawn = shapes.body())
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

std::vector<SketchHandle> handlesOf(const SketchState &sketch, const std::function<ShapeState(const QString &)> &stateOf) {
    const auto weight = [](ShapeState state) {
        return state == ShapeState::Conflict ? 3 : state == ShapeState::Defined ? 2 : isLinked(state) ? 1 : 0;
    };
    std::vector<SketchHandle> handles;
    QHash<std::pair<qint64, qint64>, std::size_t> known; // by the place in thousandths of a millimetre
    for (const auto &value : sketch.entities) {
        const auto entity = value.toObject();
        const auto state = stateOf(entity[QLatin1String("id")].toString());
        for (const auto &spot : spotsOf(entity)) {
            const std::pair place{qRound64(spot.place.x * 1000), qRound64(spot.place.y * 1000)};
            if (const auto there = known.constFind(place); there == known.cend()) {
                known.insert(place, handles.size());
                handles.push_back({spot.place, state});
            } else if (weight(state) > weight(handles[*there].state)) {
                handles[*there].state = state;
            }
        }
    }
    return handles;
}

void SketchCanvas::show(std::optional<SketchState> sketch) {
    m_sketch = std::move(sketch);
    m_fills = m_sketch ? regionFills(*m_sketch) : nullptr;
    m_shapes.clear();
    m_outline.reset();
    m_crossings.reset();
    m_grid.reset();
    m_turning.reset();
    if (!m_sketch)
        m_rulers = {};
}

void SketchCanvas::setStates(std::function<ShapeState(const QString &)> stateOf) {
    m_stateOf = std::move(stateOf);
    m_shapes.clear();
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

void SketchCanvas::hideText(const QString &line) {
    if (std::exchange(m_hiddenText, line) != line)
        m_shapes.clear();
}

void SketchCanvas::offer(std::optional<render::Plane> plane) {
    m_offer = std::move(plane);
    m_offered.reset();
}

void SketchCanvas::draw(render::View &view, const ViewColours &colours, const Project &project, bool dimmed) {
    if (m_sketch) {
        drawGrid(view, colours, gridSteps(project));
        if (m_fills) {
            auto fill = colour(colours.accent);
            fill.alpha = dimmed ? 0.16F * DIMMED : 0.16F;
            view.layers.push_back({.body = m_fills, .fill = fill, .line = {}, .width = 0, .over = true});
        }
        m_axes.draw(view, colours, m_sketch->counted());
        m_rulers.draw(view, colours, project, m_sketch->place, m_step, m_sketch->originAt());
        const double pixel = view.camera.pixel(m_sketch->place.origin, view.size) * view.scale;
        m_mark.draw(view, colours, m_sketch->place, m_sketch->origin);
        const bool isTurning = TurningPicture::isFor(*m_sketch);
        if (isTurning)
            m_turning.drawUnder(view, *m_sketch, colour(colours.sketchFree), pixel);
        drawShapes(view, colours, pixel, dimmed);
        if (isTurning)
            m_turning.drawFaults(view, *m_sketch, warningOver(view), pixel);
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

render::Vec2 SketchCanvas::crossingNear(const render::Vec2 &point) const {
    if (!m_sketch || m_step <= 0)
        return point;
    const auto from = m_sketch->originAt();
    return {from.x + std::round((point.x - from.x) / m_step) * m_step, from.y + std::round((point.y - from.y) / m_step) * m_step};
}

/** Adds the shapes by how they are held, R-SKT-016, and the handles over them. */
void SketchCanvas::drawShapes(render::View &view, const ViewColours &colours, double pixel, bool dimmed) {
    constexpr ShapeState STATES[] = {ShapeState::Reference, ShapeState::Lost, ShapeState::Projected, ShapeState::Free, ShapeState::Defined, ShapeState::Conflict};
    const bool isTurning = TurningPicture::isFor(*m_sketch);
    if (m_shapes.empty() || pixel != m_shapesPixel) { // dashes are as long at every zoom
        m_shapesPixel = pixel;
        m_shapes.clear();
        const auto keep = [this](ShapeState state, bool isThin, bool isHandles, const render::Drawing &drawing) {
            if (!drawing.empty())
                m_shapes.push_back({state, isThin, isHandles, drawing.body()});
        };
        for (const bool isThin : {true, false})
            for (const auto state : STATES) {
                render::Drawing drawing(m_sketch->place);
                for (const auto &value : std::as_const(m_sketch->entities)) {
                    const auto entity = value.toObject();
                    if (isTurning && TurningPicture::isCentreLine(entity))
                        continue; // drawn as an axis
                    const bool isReference = !overlayOf(entity).isEmpty(); // violet, even when the other sketch is gone (R-SKT-041 C1)
                    const bool isOfState = isReference ? state == ShapeState::Reference : m_stateOf(entity[QLatin1String("id")].toString()) == state;
                    if (isOfState && (entity[QLatin1String("construction")].toBool() && !isReference) == isThin)
                        add(drawing, entity, isThin || isReference ? DASH * pixel : isLinked(state) ? 2 * DASH * pixel : 0);
                }
                if (!isThin)
                    for (const auto &text : m_sketch->texts)
                        if (text.line != m_hiddenText && m_stateOf(text.line) == state)
                            addLetters(drawing, *m_sketch, text.line);
                keep(state, isThin, false, drawing);
            }
        const auto handles = handlesOf(*m_sketch, m_stateOf);
        for (const auto state : STATES) {
            render::Drawing drawing(m_sketch->place);
            for (const auto &handle : handles)
                if (handle.state == state)
                    drawing.line({handle.at, handle.at}); // which is round, and as large as the line is wide
            keep(state, false, true, drawing);
        }
    }
    for (const auto &shapes : m_shapes) {
        auto line = colour(shapes.state == ShapeState::Defined    ? colours.sketchDefined
                           : shapes.state == ShapeState::Conflict ? colours.sketchConflict
                           : shapes.state == ShapeState::Lost     ? colours.planeEdge
                           : shapes.state == ShapeState::Reference ? colours.overlay
                                                                   : colours.sketchFree);
        if (dimmed && shapes.state != ShapeState::Conflict)
            line.alpha *= DIMMED;
        const auto layer = [&](const render::Colour &of, double width) {
            view.layers.push_back({.body = shapes.body, .fill = {}, .line = of, .width = width, .over = true});
        };
        layer(line, shapes.isHandles ? HANDLE : shapes.isThin ? 1.25 : 2);
        if (shapes.isHandles && (shapes.state == ShapeState::Free || isHeld(shapes.state)))
            layer(colour(colours.background), HANDLE - 3); // which makes it a ring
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
    view.layers.push_back({.body = m_crossings, .fill = {}, .line = warningOver(view), .width = 2.5, .over = true});
}

/** Adds the lines that the view can show, as far apart as the zoom asks for. */
void SketchCanvas::drawGrid(render::View &view, const ViewColours &colours, render::GridSteps steps) {
    const auto place = m_sketch->counted();
    const render::Vec2 middle{view.size.width / 2, view.size.height / 2};
    auto seen = place.origin; // when the view looks along the plane
    if (std::abs(dot(view.camera.back(), place.normal)) > 0.2)
        seen = render::meet(view.camera.ray(middle, view.size), place).value_or(seen);
    const auto [step, around, lines] = render::grid_span(view.camera, view.size, place, seen, DISTANCE * view.scale, steps, 1.5);
    if (!m_grid || step != m_step || around != m_middle || lines > m_lines) {
        m_step = step;
        m_middle = around;
        m_lines = lines + lines / 4; // so that not every turn of the wheel makes a new one
        m_grid = render::grid(place, step, around, m_lines);
    }
    view.layers.push_back({.body = m_grid, .fill = {}, .line = colour(colours.grid), .width = 1});
}
