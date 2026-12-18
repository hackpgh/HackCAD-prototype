#include "extrude_arrow.h"

#include "drawing.h"
#include "interface_scale.h"
#include "render_image.h"
#include "theme.h"

#include <QFontMetricsF>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace {

constexpr double LENGTH = 28; ///< Of the arrow, in pixels at 100 %: small, so that it hides little of the model.
constexpr double HEAD = 7;    ///< Of the lines of its head.
constexpr double REACH = 8;   ///< How near to it a press takes it.

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), 1}; }

/** How far a point is from the line between two others, all on the screen. */
double distanceTo(const render::Vec2 &point, const render::Vec2 &from, const render::Vec2 &to) {
    const auto along = to - from;
    const double squared = along.x * along.x + along.y * along.y;
    const double part = squared > 0 ? std::clamp(((point.x - from.x) * along.x + (point.y - from.y) * along.y) / squared, 0.0, 1.0) : 0;
    const auto nearest = from + along * part;
    return std::hypot(point.x - nearest.x, point.y - nearest.y);
}

/** The value in a small rounded box, after the icon of a cut when it cuts: a circle with a bar, as a minus. */
QImage valuePicture(const QString &text, bool cuts, double ratio) {
    QFont font = smallFont(QGuiApplication::font());
    const QFontMetricsF metrics(font);
    const double pad = scaled(4.0), icon = cuts ? metrics.height() : 0;
    const QSizeF size(metrics.horizontalAdvance(text) + icon + (cuts ? pad : 0) + 2 * pad, metrics.height() + pad);
    QImage picture((size * ratio).toSize(), QImage::Format_RGBA8888_Premultiplied);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.scale(ratio, ratio);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto palette = QGuiApplication::palette();
    painter.setPen(QPen(palette.mid().color(), 1));
    painter.setBrush(palette.base().color());
    painter.drawRoundedRect(QRectF(QPointF(0.5, 0.5), size - QSizeF(1, 1)), pad, pad);
    double x = pad;
    if (cuts) {
        const QRectF disc(x, pad / 2 + icon * 0.15, icon * 0.7, icon * 0.7);
        painter.setBrush(QColor(0xd32f2f));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(disc);
        painter.setPen(QPen(Qt::white, std::max(1.5, icon / 9)));
        painter.drawLine(QPointF(disc.left() + disc.width() * 0.25, disc.center().y()), QPointF(disc.right() - disc.width() * 0.25, disc.center().y()));
        x += icon * 0.7 + pad;
    }
    painter.setFont(font);
    painter.setPen(palette.text().color());
    painter.drawText(QRectF(x, 0, size.width() - x, size.height()), Qt::AlignVCenter | Qt::AlignLeft, text);
    painter.end();
    return picture;
}

} // namespace

void ExtrudeArrow::place(const render::Vec3 &base, const render::Vec3 &normal) {
    m_base = base;
    m_normal = normal;
    m_placed = true;
}

ExtrudeArrow::Seen ExtrudeArrow::seen(const render::Camera &camera, const render::Size &size, double distance) const {
    const auto foot = m_base + m_normal * distance;
    const double way = distance < 0 ? -1 : 1;
    return {.foot = foot, .tip = foot + m_normal * (way * scaled(LENGTH) * camera.pixel(foot, size))};
}

bool ExtrudeArrow::isOn(const QPointF &at, const render::Camera &camera, const render::Size &size, double distance) const {
    if (!m_placed)
        return false;
    const auto arrow = seen(camera, size, distance);
    const auto foot = camera.project(arrow.foot, size).at, tip = camera.project(arrow.tip, size).at;
    // An arrow seen end on cannot be dragged: a click there picks what is under it.
    if (std::hypot(tip.x - foot.x, tip.y - foot.y) < scaled(REACH))
        return false;
    return distanceTo({at.x(), at.y()}, foot, tip) <= scaled(REACH);
}

std::optional<double> ExtrudeArrow::distanceAt(const QPointF &at, const render::Camera &camera, const render::Size &size) const {
    // The point of the line of the arrow that is nearest to the line of sight under the pointer.
    const auto ray = camera.ray({at.x(), at.y()}, size);
    const double across = render::dot(m_normal, ray.direction), parallel = 1 - across * across;
    if (!m_placed || parallel < 1e-4)
        return std::nullopt;
    const auto between = m_base - ray.from;
    return (across * render::dot(ray.direction, between) - render::dot(m_normal, between)) / parallel;
}

double ExtrudeArrow::step(double pixel, bool inches) {
    constexpr std::array<double, 4> MILLIMETRES{0.1, 0.5, 1, 5}, INCHES{25.4 / 32, 25.4 / 16, 25.4 / 8, 25.4 / 4};
    const auto &steps = inches ? INCHES : MILLIMETRES;
    const auto fits = std::ranges::find_if(steps, [&](double step) { return step >= 4 * pixel; });
    return fits == steps.end() ? steps.back() : *fits;
}

void ExtrudeArrow::draw(render::View &view, const ViewColours &colours, const render::Size &size, double ratio, double distance,
                        const QString &value, bool cuts) {
    if (!m_placed)
        return;
    const auto arrow = seen(view.camera, size, distance);
    // The head lies across the arrow as the eye sees it.
    auto across = render::cross(m_normal, view.camera.back());
    if (render::length(across) < 1e-6)
        across = view.camera.right();
    across = across * (1 / render::length(across));
    const double head = scaled(HEAD) * view.camera.pixel(arrow.tip, size);
    const auto back = arrow.tip + (arrow.foot - arrow.tip) * (head / std::max(render::length(arrow.foot - arrow.tip), 1e-9));
    render::Drawing lines(render::Plane{});
    lines.line_in_space({arrow.foot, arrow.tip});
    lines.line_in_space({back + across * (head * 0.6), arrow.tip, back - across * (head * 0.6)});
    view.layers.push_back({.body = lines.body(), .fill = {}, .line = colour(colours.accent), .width = 2, .over = true});

    if (value != m_text || cuts != m_cuts || ratio != m_ratio || !m_value) {
        m_text = value;
        m_cuts = cuts;
        m_ratio = ratio;
        m_value = renderImage(valuePicture(value, cuts, ratio));
    }
    const auto tip = view.camera.project(arrow.tip, size).at;
    const double gap = scaled(6.0);
    view.labels.push_back({{std::round((tip.x + gap) * ratio), std::round((tip.y - gap) * ratio - m_value->height / 2.0)}, m_value});
}
