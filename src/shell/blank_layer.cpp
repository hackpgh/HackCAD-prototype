#include "blank_layer.h"

#include "ghosts.h"
#include "interface_scale.h"
#include "render_image.h"
#include "theme.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QGuiApplication>
#include <QImage>
#include <QMouseEvent>
#include <QPalette>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

namespace {

using namespace Qt::StringLiterals;

constexpr double INSET = 0.3; ///< Of the box that is drawn, in mm: the faces of a part as large as its blank lie on top.
// In units of the desktop at 100 %.
constexpr double ARM = 40;    ///< The length of an axis of the zero.
constexpr double HEAD = 8;    ///< That of its arrowhead.
constexpr double TYPE = 12;   ///< The height of the letters.
constexpr double BESIDE = 5;  ///< Between the end of an axis and the middle of its letter, and between the zero and its word.
constexpr double GRAB = 12;   ///< How near to the zero or a place the pointer has to be.
constexpr double SAME = 2;    ///< Places as near to each other as this look like one; the one in front counts.

constexpr std::array<std::array<const char *, 3>, 3> PLACES{{{"front_left", "front", "front_right"}, {"left", "center", "right"}, {"back_left", "back", "back_right"}}};

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

render::Size sizeOf(const Viewport &view) { return {double(view.width()), double(view.height())}; }

/** An axis as an arrow, with a head that is seen from every side. */
render::Lines arrow(const render::Vec3 &from, const render::Vec3 &along, const std::array<render::Vec3, 2> &across, double arm, double head) {
    const auto tip = from + along * arm;
    render::Lines lines{{from, tip}};
    for (const auto &side : {across[0], -across[0], across[1], -across[1]})
        lines.push_back({tip, tip - along * head + side * (head * 0.4)});
    return lines;
}

} // namespace

BlankLayer::BlankLayer(Viewport &viewport, WorkspaceSwitch &workspaces, QObject *parent) : QObject(parent), m_viewport(viewport), m_workspaces(workspaces) {
    m_viewport.addLayer(*this, Rank::Blank);
    m_viewport.keep(*this);
    connect(&workspaces, &WorkspaceSwitch::shown, this, [this] { m_viewport.update(); });
}

void BlankLayer::showBlank(const std::optional<BlankPlace> &place, bool isTooLarge, const QString &size) {
    if (std::exchange(m_size, size) != size)
        m_sizeLabel.reset();
    m_isTooLarge = isTooLarge;
    if (place && (!m_place || m_place->low != place->low || m_place->high != place->high)) {
        std::array<render::Vec3, 8> corners;
        std::ranges::copy(cornersOf({.low = place->low, .high = place->high}), corners.begin());
        const auto inside = [](double value, double low, double high) { return high - low > 2 * INSET ? std::clamp(value, low + INSET, high - INSET) : value; };
        for (auto &corner : corners)
            corner = {inside(corner.x, place->low.x, place->high.x), inside(corner.y, place->low.y, place->high.y), inside(corner.z, place->low.z, place->high.z)};
        m_box = boxShape(corners, render::length(place->high - place->low), 0);
    }
    m_place = place;
    if (!place)
        m_drag.reset();
    m_viewport.update();
}

void BlankLayer::showHolds(const QList<SimulatedBox> &holds) {
    m_holds.set(holds);
    m_viewport.update();
}

bool BlankLayer::isDrawn() const { return m_place && m_workspaces.workspace() == WorkspaceSwitch::Cam; }

render::Vec3 BlankLayer::pointAt(int x, int y, int z) const {
    const auto middle = (m_place->low + m_place->high) * 0.5, half = (m_place->high - m_place->low) * 0.5;
    const auto reach = [&half](const render::Vec3 &axis) { return std::abs(half.x * axis.x) + std::abs(half.y * axis.y) + std::abs(half.z * axis.z); };
    return middle + m_place->x * (x * reach(m_place->x)) + m_place->y * (y * reach(m_place->y)) + m_place->z * (z * reach(m_place->z));
}

std::optional<QPointF> BlankLayer::seen(const render::Vec3 &point) const {
    const auto &camera = m_viewport.camera();
    const auto projected = camera.project(point, sizeOf(m_viewport));
    if (camera.perspective && projected.depth <= 0)
        return {};
    return QPointF(projected.at.x, projected.at.y);
}

std::optional<QPointF> BlankLayer::placeAt(int x, int y, bool isTop) const { return isDrawn() ? seen(pointAt(x, y, isTop ? 1 : -1)) : std::nullopt; }

std::optional<std::array<QPointF, 4>> BlankLayer::marker() const {
    if (!isDrawn())
        return {};
    const auto origin = m_drag ? m_drag->point : m_place->origin;
    const double arm = scaled(ARM) * m_viewport.camera().pixel(origin, sizeOf(m_viewport));
    std::array<QPointF, 4> points;
    const std::array ends{origin, origin + m_place->x * arm, origin + m_place->y * arm, origin + m_place->z * arm};
    for (std::size_t i = 0; i < ends.size(); ++i) {
        const auto at = seen(ends[i]);
        if (!at)
            return {};
        points[i] = *at;
    }
    return points;
}

std::pair<BlankLayer::Place, double> BlankLayer::nearest(const QPointF &at) const {
    Place best;
    double closest = std::numeric_limits<double>::max(), front = 0;
    for (const bool isTop : {true, false})
        for (int y = -1; y <= 1; ++y)
            for (int x = -1; x <= 1; ++x) {
                const auto point = pointAt(x, y, isTop ? 1 : -1);
                const auto place = seen(point);
                if (!place)
                    continue;
                const double away = std::hypot(place->x() - at.x(), place->y() - at.y());
                const double depth = m_viewport.camera().project(point, sizeOf(m_viewport)).depth;
                const bool isSame = std::abs(away - closest) <= SAME;
                if (isSame ? depth >= front : away > closest)
                    continue;
                closest = away;
                front = depth;
                best = {.point = point, .zero = {{u"height"_s, isTop ? u"top"_s : u"bottom"_s}, {u"place"_s, QLatin1StringView(PLACES[y + 1][x + 1])}}};
            }
    return {best, closest};
}

std::optional<render::Vec3> BlankLayer::hit(const QPointF &at) const {
    const auto ray = m_viewport.camera().ray({at.x(), at.y()}, sizeOf(m_viewport));
    double enters = 0, leaves = std::numeric_limits<double>::max();
    for (const auto axis : {&render::Vec3::x, &render::Vec3::y, &render::Vec3::z}) {
        const double from = ray.from.*axis, along = ray.direction.*axis, low = m_place->low.*axis, high = m_place->high.*axis;
        if (std::abs(along) < 1e-12) {
            if (from < low || from > high)
                return {};
            continue;
        }
        const auto [first, last] = std::minmax({(low - from) / along, (high - from) / along});
        enters = std::max(enters, first);
        leaves = std::min(leaves, last);
    }
    if (enters > leaves)
        return {};
    return ray.from + ray.direction * enters;
}

void BlankLayer::hover(const std::optional<QPointF> &at) {
    const bool isPointedAt = at && isDrawn() && hit(*at);
    if (std::exchange(m_isPointedAt, isPointedAt) != isPointedAt)
        m_viewport.update();
}

bool BlankLayer::press(const QMouseEvent &event, bool twice) {
    if (twice || event.button() != Qt::LeftButton || event.modifiers() != Qt::NoModifier || !isDrawn())
        return false;
    const auto zero = seen(m_place->origin);
    if (!zero || std::hypot(zero->x() - event.position().x(), zero->y() - event.position().y()) > scaled(GRAB))
        return false;
    m_drag = Place{.point = m_place->origin, .zero = {}};
    return true;
}

bool BlankLayer::move(const QMouseEvent &event) {
    if (!m_drag)
        return false;
    // A small move of the hand on a click leaves the zero where it is.
    const auto zero = seen(m_place->origin);
    if (m_drag->zero.isEmpty() && zero && std::hypot(zero->x() - event.position().x(), zero->y() - event.position().y()) <= scaled(GRAB))
        return true;
    m_drag = nearest(event.position()).first;
    m_viewport.update();
    return true;
}

bool BlankLayer::release(const QMouseEvent &) {
    if (!m_drag)
        return false;
    const auto dropped = *std::exchange(m_drag, std::nullopt);
    m_viewport.update();
    if (!dropped.zero.isEmpty() && dropped.point != m_place->origin) {
        m_place->origin = dropped.point; // until the core has said the same
        emit zeroWanted(dropped.zero);
    }
    return true;
}

bool BlankLayer::click(const QPointF &at) {
    if (m_click == Click::Nothing || !isDrawn())
        return false;
    if (const auto [place, away] = nearest(at); away <= scaled(GRAB)) {
        emit zeroWanted(place.zero);
        return true;
    }
    const auto point = m_click == Click::AnyPoint ? hit(at) : std::nullopt;
    if (!point)
        return false;
    const auto from = *point - m_place->low;
    emit zeroWanted({{u"at"_s, QJsonObject{{u"x"_s, from.x}, {u"y"_s, from.y}, {u"z"_s, from.z}}}});
    return true;
}

// trace: R-CAM-002.C9
void BlankLayer::draw(render::View &view, const ViewColours &colours) {
    if (!isDrawn())
        return;
    const auto &tint = m_isTooLarge ? colours.ghostFailed : colours.reference;
    view.layers.push_back({.body = m_box.sides, .fill = colour(tint, 0.18F), .line = {}, .width = 1, .over = false});
    view.layers.push_back({.body = m_box.edges, .fill = {}, .line = colour(tint, 1), .width = 1.5, .over = true});
    m_holds.draw(view, colours);
    drawZero(view, colours);
}

/** The axes as long on the screen at every zoom, their letters at their ends, and what they mark. */
// trace: R-CAM-003.C4
void BlankLayer::drawZero(render::View &view, const ViewColours &colours) {
    const auto origin = m_drag ? m_drag->point : m_place->origin;
    const double pixel = view.camera.pixel(origin, view.size) * view.scale;
    const std::array along{m_place->x, m_place->y, m_place->z};
    if (!m_axes[0] || pixel != m_pixel || origin != m_madeAt) {
        m_pixel = pixel;
        m_madeAt = origin;
        for (std::size_t i = 0; i < 3; ++i)
            m_axes[i] = render::dashes(arrow(origin, along[i], {along[(i + 1) % 3], along[(i + 2) % 3]}, ARM * pixel, HEAD * pixel), ARM * pixel, 0);
    }
    if (const auto ink = QGuiApplication::palette().text().color(); !m_word || ink != m_ink || view.scale != m_scale) {
        m_ink = ink;
        m_scale = view.scale;
        const auto word = [&](const QString &text, const QColor &in) { return renderImage(wordPicture(text, TYPE * view.scale, in)); };
        m_word = word(tr("Zero"), ink);
        m_letters = {word(u"X"_s, colours.axes[0].strong), word(u"Y"_s, colours.axes[1].strong), word(u"Z"_s, colours.axes[2].strong)};
        m_sizeLabel.reset();
    }
    const auto seenAt = [&view](const render::Vec3 &point) -> std::optional<render::Vec2> {
        const auto projected = view.camera.project(point, view.size);
        return !view.camera.perspective || projected.depth > 0 ? std::optional(projected.at) : std::nullopt;
    };
    const auto put = [&view](const render::Vec2 &at, const std::shared_ptr<const render::Image> &image) {
        view.labels.push_back({{std::round(at.x), std::round(at.y)}, image});
    };
    const double beside = BESIDE * view.scale;
    for (std::size_t i = 0; i < 3; ++i) {
        view.layers.push_back({.body = m_axes[i], .fill = {}, .line = colour(colours.axes[i].strong, 1), .width = 2.5, .over = true});
        if (const auto tip = seenAt(origin + along[i] * ((ARM + 2 * BESIDE) * pixel)))
            put({tip->x - m_letters[i]->width / 2.0, tip->y - m_letters[i]->height / 2.0}, m_letters[i]);
    }
    if (const auto at = seenAt(origin))
        put({at->x - beside - m_word->width, at->y + beside}, m_word); // clear of X to the right and Z up, as the view opens
    if (!m_isPointedAt || m_size.isEmpty())
        return;
    if (!m_sizeLabel)
        m_sizeLabel = renderImage(valuePicture(m_size, false, m_viewport.devicePixelRatio()));
    if (const auto at = seenAt(pointAt(0, 0, 1)))
        put({at->x - m_sizeLabel->width / 2.0, at->y - m_sizeLabel->height / 2.0}, m_sizeLabel);
}
