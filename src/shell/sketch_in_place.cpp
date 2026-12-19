#include "sketch_in_place.h"

#include "drawing.h"
#include "interface_scale.h"
#include "region_pick.h"
#include "render_image.h"
#include "screen_part.h"
#include "sketch_geometry.h"
#include "viewport.h"

#include <QFontMetricsF>
#include <QImage>
#include <QJsonObject>
#include <QJsonValue>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QTimer>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

constexpr double MARGIN = 0.15;              // of the larger side of the shapes, on every side (C2)
constexpr double EMPTY_HALF = render::ORIGIN_PLANES.high.x; // mm: half of the origin planes, for a sketch without shapes
constexpr double ARROW = 40, HEAD = 8;       // units of the view: the length of an arrow, and of its head (C4)
constexpr double HEAD_HALF = 3.5;            // units of the view: half the width of a head
constexpr double DASH = 6, DASH_GAP = 4;     // units of the view, of what a body hides (C5)
constexpr double APART = 4;                  // units of the view between the corner and the label
constexpr float PLANE_FILL = 0.12F, REGION_FILL = 0.15F, HIDDEN = 0.5F;
constexpr double PLANE_WIDTH = 1, LINE_WIDTH = 2, HOVER_WIDTH = 3;

render::Colour colour(const QColor &c, float alpha = 1) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

/** A label that only screen readers and tests meet: the picture has the text. */
class SilentLabel : public QLabel {
public:
    using QLabel::QLabel;
    QSize sizeHint() const override { return size(); }

protected:
    void paintEvent(QPaintEvent *) override {}
};

/** The name of a feature of the project; its ID when there is none. */
QString nameOf(const Project &project, const QString &id) {
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            if (feature.id == id)
                return feature.name;
    return id;
}

/** An arrow from the origin of a plane along its x, with a head. */
std::shared_ptr<const render::Body> arrow(const render::Plane &plane, double length, double head, double half) {
    render::Drawing drawing(plane);
    drawing.line({{0, 0}, {length, 0}});
    drawing.line({{length - head, half}, {length, 0}, {length - head, -half}});
    return drawing.body();
}

/** The same in space, for the dashes. */
render::Lines arrowLines(const render::Plane &plane, double length, double head, double half) {
    return {{plane.at({0, 0}), plane.at({length, 0})}, {plane.at({length - head, half}), plane.at({length, 0}), plane.at({length - head, -half})}};
}

} // namespace

SketchInPlace::SketchInPlace(Project &project, Selection &selection, Viewport &view)
    : QObject(&view), m_project(project), m_selection(selection), m_view(view) {
    view.addLayer(*this, Rank::SketchInPlace);
    view.keep(*this);
    connect(&selection, &Selection::changed, &view, qOverload<>(&QWidget::update));
    const auto forgetAll = [this] {
        forget();
        m_view.update();
    };
    connect(&project, &Project::changed, this, forgetAll);
    connect(&project, &Project::opened, this, forgetAll);
    connect(&project, &Project::featuresChanged, this, forgetAll);
    connect(&project, &Project::bodiesChanged, this, forgetAll); // a sketch on a face moves with it
    connect(&project, &Project::unitsChanged, this, forgetAll);
}

SketchInPlace::~SketchInPlace() {
    for (const auto &label : std::as_const(m_labels))
        delete label.data();
}

void SketchInPlace::setSketchOpen(bool open) {
    if (std::exchange(m_open, open) != open)
        m_view.update();
}

std::vector<QString> SketchInPlace::selectedSketches() const {
    std::vector<QString> found;
    for (const auto &item : m_selection.items()) {
        if (item.kind != render::Kind::body)
            continue;
        const auto id = QString::fromStdString(item.body);
        for (const auto &part : m_project.parts())
            for (const auto &feature : part.features)
                if (feature.id == id && feature.type == QLatin1String("sketch") && std::find(found.begin(), found.end(), id) == found.end())
                    found.push_back(id);
    }
    return found;
}

QString SketchInPlace::labelOf(const SketchState &sketch) const {
    if (sketch.lostFace)
        return tr("%1 · lost its face").arg(sketch.name);
    const auto &attachment = sketch.attachment;
    if (const auto face = attachment[QLatin1String("face")].toObject(); !face.isEmpty()) {
        const auto feature = nameOf(m_project, face[QLatin1String("feature")].toString());
        return sketch.faceWords.isEmpty() ? tr("%1 · on a face of %2").arg(sketch.name, feature)
                                          : tr("%1 · on %2 of %3").arg(sketch.name, sketch.faceWords, feature);
    }
    if (const auto datum = attachment[QLatin1String("datum")].toString(); !datum.isEmpty())
        return tr("%1 · on %2").arg(sketch.name, nameOf(m_project, datum));
    const auto id = attachment[QLatin1String("plane")].toString();
    const auto plane = id == QLatin1String("front") ? tr("Front plane") : id == QLatin1String("right") ? tr("Right plane") : tr("Top plane");
    return attachment[QLatin1String("offset")].toDouble() == 0 ? tr("%1 · on %2").arg(sketch.name, plane)
                                                               : tr("%1 · on a plane parallel to the %2").arg(sketch.name, plane);
}

void SketchInPlace::forget() { m_built.clear(); }

/** Reads a sketch and makes what does not change with the camera; null when the project has no such sketch. */
SketchInPlace::Built *SketchInPlace::built(const QString &id) {
    auto found = m_built.find(id);
    if (found == m_built.end()) {
        std::optional<Built> made;
        if (auto sketch = readSketch(m_project, id)) {
            made.emplace();
            made->sketch = std::move(*sketch);
            const auto &place = made->sketch.place;
            render::Drawing curves(place);
            render::Vec2 low{std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}, high{-low.x, -low.y};
            for (const auto &value : std::as_const(made->sketch.entities)) {
                const auto entity = value.toObject();
                if (entity[QLatin1String("construction")].toBool())
                    continue; // only there to help (C3 names the curves)
                const auto outline = outlineOf(entity);
                if (outline.size() < 2)
                    continue; // a point
                curves.line(outline);
                auto &line = made->lines.emplace_back();
                for (const auto &point : outline) {
                    line.push_back(place.at(point));
                    low = {std::min(low.x, point.x), std::min(low.y, point.y)};
                    high = {std::max(high.x, point.x), std::max(high.y, point.y)};
                }
            }
            const double side = made->lines.empty() ? 0 : std::max(high.x - low.x, high.y - low.y);
            if (side > 0) {
                const double margin = MARGIN * side;
                low = {low.x - margin, low.y - margin};
                high = {high.x + margin, high.y + margin};
            } else {
                low = {-EMPTY_HALF, -EMPTY_HALF};
                high = {EMPTY_HALF, EMPTY_HALF};
            }
            made->corners = {render::Vec2{low.x, low.y}, render::Vec2{high.x, low.y}, render::Vec2{high.x, high.y}, render::Vec2{low.x, high.y}};
            render::Drawing plane(place);
            plane.rectangle(low, high);
            made->plane = plane.body();
            made->fills = regionFills(made->sketch);
            made->curves = curves.body();
            auto &border = made->border.emplace_back();
            for (const auto &corner : made->corners)
                border.push_back(place.at(corner));
            border.push_back(border.front());
            made->label = labelOf(made->sketch);
        }
        found = m_built.insert(id, std::move(made));
    }
    return found->has_value() ? &**found : nullptr;
}

/** Makes the arrows, and the dashes of what a body may hide, for a size of a unit of the view in mm. */
void SketchInPlace::measure(Built &built, double unit) {
    if (built.unit > 0 && std::abs(built.unit - unit) <= built.unit * 1e-4)
        return;
    built.unit = unit;
    const auto &place = built.sketch.place;
    const std::array<render::Plane, 3> along{render::Plane{.origin = place.origin, .x = place.x, .normal = place.normal},
                                             render::Plane{.origin = place.origin, .x = place.y(), .normal = -place.normal},
                                             render::Plane{.origin = place.origin, .x = place.normal, .normal = place.x}};
    const double length = ARROW * unit, head = HEAD * unit, half = HEAD_HALF * unit, dash = DASH * unit, gap = DASH_GAP * unit;
    for (std::size_t i = 0; i < along.size(); ++i) {
        built.arrows[i] = arrow(along[i], length, head, half);
        built.hiddenArrows[i] = render::dashes(arrowLines(along[i], length, head, half), dash, gap);
        built.tips[i] = along[i].at({length, 0});
    }
    built.hiddenBorder = render::dashes(built.border, dash, gap);
    built.hiddenLines = render::dashes(built.lines, dash, gap);
}

void SketchInPlace::draw(render::View &view, const ViewColours &colours) {
    std::vector<Shown> shown;
    const double pixels = m_view.devicePixelRatio();
    for (const auto &id : m_open ? std::vector<QString>() : selectedSketches()) {
        if (view.layers.size() + LAYERS_EACH > render::LAYERS)
            break; // the renderer would leave some of it out
        auto *one = built(id);
        if (!one)
            continue;
        const double unit = view.camera.pixel(one->sketch.place.origin, view.size) * view.scale;
        if (!(unit > 0) || !std::isfinite(unit))
            continue;
        measure(*one, unit);
        const auto layer = [&view](const std::shared_ptr<const render::Body> &body, render::Colour fill, render::Colour line, double width, bool over) {
            if (body)
                view.layers.push_back({.body = body, .fill = fill, .line = line, .width = width, .over = over});
        };
        const render::Colour none{.red = 0, .green = 0, .blue = 0, .alpha = 0};
        layer(one->plane, colour(colours.plane, PLANE_FILL), colour(colours.planeEdge), PLANE_WIDTH, false);
        layer(one->fills, colour(colours.accent, REGION_FILL), none, LINE_WIDTH, false);
        const bool hot = id == m_hot; // the pointer is on it (C12): its curves are lit, not the face under them
        if (hot)
            view.hovered.reset();
        layer(one->curves, none, colour(hot ? colours.hoverEdge : colours.accent), hot ? HOVER_WIDTH : LINE_WIDTH, false);
        for (std::size_t i = 0; i < 3; ++i)
            layer(one->arrows[i], none, colour(colours.axes[i].strong), LINE_WIDTH, false);
        // Over the model, at half strength: where nothing hides them they lie on the solid lines of the same colour (C5).
        layer(one->hiddenBorder, none, colour(colours.planeEdge, HIDDEN), PLANE_WIDTH, true);
        layer(one->hiddenLines, none, colour(colours.accent, HIDDEN), LINE_WIDTH, true);
        for (std::size_t i = 0; i < 3; ++i)
            layer(one->hiddenArrows[i], none, colour(colours.axes[i].strong, HIDDEN), LINE_WIDTH, true);

        Shown seen{.id = id, .label = one->label, .corners = {}, .origin = one->sketch.place.origin, .tips = one->tips, .labelPlace = {}};
        for (std::size_t i = 0; i < 4; ++i)
            seen.corners[i] = one->sketch.place.at(one->corners[i]);
        const auto &text = paint(id, one->label, colours);
        seen.labelPlace = placeLabel(view, *one, text.size);
        if (!seen.labelPlace.isEmpty())
            view.labels.push_back({{std::round(seen.labelPlace.x() * pixels), std::round(seen.labelPlace.y() * pixels)}, text.image});
        shown.push_back(std::move(seen));
    }
    const auto said = [](const std::vector<Shown> &all) {
        std::vector<std::pair<QString, QRectF>> result;
        for (const auto &one : all)
            result.emplace_back(one.label, one.labelPlace.toAlignedRect());
        return result;
    };
    const bool changes = said(shown) != said(m_shown);
    m_shown = std::move(shown);
    if (changes && !m_follows) {
        m_follows = true; // the widgets are not touched while the view paints
        QMetaObject::invokeMethod(this, &SketchInPlace::follow, Qt::QueuedConnection);
    }
}

/** Under the corner of the rectangle that is lowest in the view, else over it; inside the view. Empty when the corner cannot be seen. */
QRectF SketchInPlace::placeLabel(const render::View &view, const Built &built, const QSizeF &size) const {
    const double pixels = m_view.devicePixelRatio(), apart = scaled(APART);
    std::optional<QPointF> lowest;
    for (const auto &corner : built.corners) {
        const auto seen = view.camera.project(built.sketch.place.at(corner), view.size);
        if (view.camera.perspective && seen.depth <= 0)
            continue;
        const QPointF at(seen.at.x / pixels, seen.at.y / pixels);
        if (!lowest || at.y() > lowest->y())
            lowest = at;
    }
    if (!lowest)
        return {};
    const QRectF room = QRectF(m_view.rect()).adjusted(apart, apart, -apart, -apart);
    double top = lowest->y() + apart;
    if (top + size.height() > room.bottom())
        top = lowest->y() - apart - size.height();
    const double left = std::clamp(lowest->x() - size.width() / 2, room.left(), std::max(room.left(), room.right() - size.width()));
    top = std::clamp(top, room.top(), std::max(room.top(), room.bottom() - size.height()));
    return {QPointF(left, top), size};
}

/** The label of a sketch in a small box, painted again when the words, the theme, the letters or the size of a pixel are others. */
const SketchInPlace::Text &SketchInPlace::paint(const QString &id, const QString &words, const ViewColours &colours) {
    const QFont font = smallFont(m_view.font());
    const double pixels = m_view.devicePixelRatio(), scale = interfaceScale();
    const QColor text = m_view.palette().color(QPalette::WindowText), ground = colours.background, edge = colours.planeEdge;
    auto &kept = m_texts[id];
    if (kept.image && kept.words == words && kept.pixels == pixels && kept.scale == scale && kept.font == font && kept.text == text &&
        kept.ground == ground && kept.edge == edge)
        return kept;
    const QFontMetricsF metrics(font);
    const QSizeF letters = metrics.size(Qt::TextSingleLine, words);
    const double around = scaled(2.0), beside = scaled(5.0), line = scaled(1.0);
    const QSizeF size(std::ceil(letters.width() + 2 * beside), std::ceil(letters.height() + 2 * around));
    QImage picture((size * pixels).toSize(), QImage::Format_RGBA8888_Premultiplied);
    picture.setDevicePixelRatio(pixels);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(edge, line));
    QColor box = ground;
    box.setAlphaF(0.85F); // the model shows through a little, so the label is light
    painter.setBrush(box);
    painter.drawRoundedRect(QRectF(QPointF(), size).adjusted(line / 2, line / 2, -line / 2, -line / 2), scaled(3.0), scaled(3.0));
    painter.setPen(text);
    painter.setFont(font);
    painter.drawText(QRectF(QPointF(), size), Qt::AlignCenter, words);
    painter.end();
    auto image = renderImage(picture);
    kept = {.words = words, .pixels = pixels, .scale = scale, .font = font, .text = text, .ground = ground, .edge = edge, .image = std::move(image), .size = size};
    return kept;
}

/** Lets screen readers and tests know what the picture shows: a label for each sketch, where its text is. */
void SketchInPlace::follow() {
    m_follows = false;
    m_labels.removeAll(nullptr);
    while (m_labels.size() < qsizetype(m_shown.size())) {
        auto *label = new SilentLabel(&m_view);
        label->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_view.keepUnseen(*label); // the picture has the text
        m_labels << label;
    }
    for (qsizetype i = 0; i < m_labels.size(); ++i) {
        auto &label = *m_labels[i];
        const bool shows = i < qsizetype(m_shown.size()) && !m_shown[std::size_t(i)].labelPlace.isEmpty();
        if (shows) {
            const auto &one = m_shown[std::size_t(i)];
            nameScreenPart(label, QLatin1StringView("SCR-MODEL-01.E7"), one.label);
            label.setText(one.label);
            label.setGeometry(one.labelPlace.toAlignedRect());
        }
        label.setVisible(shows);
    }
}

QString SketchInPlace::drawingAt(const QPointF &at) {
    if (m_open)
        return {};
    // What draw() shows of the selection, also when the selection has changed since the last picture.
    auto selected = selectedSketches();
    selected.resize(std::min(selected.size(), render::LAYERS / LAYERS_EACH));
    std::vector<SketchState> sketches;
    for (const auto &id : selected)
        if (const auto *made = built(id))
            sketches.push_back(made->sketch);
    if (sketches.empty())
        return {};
    const auto &camera = m_view.camera();
    const render::Size size{double(m_view.width()), double(m_view.height())};
    const render::Vec2 place{at.x(), at.y()};
    const auto ray = camera.ray(place, size);
    const auto alongTo = [&ray](const SketchState &sketch) -> std::optional<double> {
        const auto point = render::meet(ray, sketch.place);
        return point ? std::optional(render::dot(*point - ray.from, ray.direction)) : std::nullopt;
    };
    if (const auto curve = curveAt(m_view, sketches, at, scaled(render::Scene::REACH)); curve && !curve->isConstruction) {
        const auto sketch = std::find_if(sketches.begin(), sketches.end(), [&](const SketchState &one) { return one.id == curve->sketch; });
        const auto along = alongTo(*sketch);
        if (!along || !isHiddenAt(m_view, at, *along))
            return curve->sketch;
    }
    if (const auto region = visibleRegionAt(m_view, sketches, at))
        return region->sketch;
    for (const auto &one : m_shown)
        if (one.labelPlace.contains(at) && std::find(selected.begin(), selected.end(), one.id) != selected.end())
            return one.id;
    if (m_view.scene().pick(camera, size, place, scaled(render::Scene::REACH)))
        return {}; // the rectangle lets the model show through, so it takes nothing from it
    QString found;
    double nearest = 0;
    for (const auto &sketch : sketches) {
        const auto along = alongTo(sketch);
        if (!along || (camera.perspective && *along <= 0) || (!found.isEmpty() && *along >= nearest))
            continue;
        const auto &corners = built(sketch.id)->corners;
        const auto on = sketch.place.from(ray.from + ray.direction * *along);
        if (on.x < corners[0].x || on.x > corners[2].x || on.y < corners[0].y || on.y > corners[2].y)
            continue;
        found = sketch.id;
        nearest = *along;
    }
    return found;
}

void SketchInPlace::hover(const std::optional<QPointF> &at) {
    const auto now = at ? drawingAt(*at) : QString();
    if (std::exchange(m_hot, now) != now)
        m_view.update();
}

bool SketchInPlace::press(const QMouseEvent &event, bool twice) {
    if (event.button() != Qt::LeftButton)
        return false;
    m_shift = event.modifiers().testFlag(Qt::ShiftModifier);
    if (!twice)
        return false; // the click comes to click()
    const auto id = drawingAt(event.position());
    if (id.isEmpty())
        return false;
    QTimer::singleShot(0, this, [this, id] { emit openWanted(id); }); // not while the view handles the event
    return true;
}

bool SketchInPlace::click(const QPointF &at) {
    const auto id = drawingAt(at);
    if (id.isEmpty())
        return false;
    const std::vector<render::Item> item{{id.toStdString(), render::Kind::body, 0}};
    if (m_shift)
        m_selection.toggle(item);
    else
        m_selection.set(item);
    return true;
}
