#include "sketch_origin_mark.h"

#include "render_image.h"
#include "theme.h"

#include <QFont>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPalette>

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <optional>

namespace {

// In units of the desktop at 100 %.
constexpr double RADIUS = 5;     ///< Of the circle; the arms of the cross are twice as long.
constexpr double ZERO_ARM = 6;   ///< The arms of the cross at the 0,0 of the plane.
constexpr double TYPE = 12;      ///< The height of the letter.
constexpr double BESIDE = 5;     ///< From the origin to the box of the letter, to the right and down: clear of the arms and the circle, and at the
                                 ///< lower left corner of a rectangle clear of the badge of its rules.

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

void cross(render::Drawing &drawing, const render::Vec2 &at, double arm) {
    drawing.line({{at.x - arm, at.y}, {at.x + arm, at.y}});
    drawing.line({{at.x, at.y - arm}, {at.x, at.y + arm}});
}

std::shared_ptr<const render::Image> letterO(double scale, const QColor &ink) {
    const QString text(QLatin1Char('O'));
    auto font = QGuiApplication::font();
    font.setPixelSize(std::max(1, qRound(TYPE * scale)));
    font.setBold(true);
    const QFontMetricsF metrics(font);
    const auto tight = metrics.tightBoundingRect(text);
    QImage picture(int(std::ceil(tight.width())) + 2, int(std::ceil(tight.height())) + 2, QImage::Format_RGBA8888_Premultiplied);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.setFont(font);
    painter.setPen(ink);
    painter.drawText(QPointF(1, 1) - tight.topLeft(), text);
    painter.end();
    return renderImage(picture);
}

} // namespace

void SketchOriginMark::draw(render::View &view, const ViewColours &colours, const render::Plane &place, const std::optional<render::Vec2> &local) {
    const auto at = local.value_or(render::Vec2{});
    const double pixel = view.camera.pixel(place.at(at), view.size) * view.scale;
    if (!m_mark || m_place != place || m_local != local || pixel != m_pixel) {
        m_place = place;
        m_local = local;
        m_pixel = pixel;
        const double radius = RADIUS * pixel;
        render::Drawing mark(place);
        mark.arc(at, {radius, 0}, radius, 0, 2 * std::numbers::pi);
        cross(mark, at, 2 * radius);
        m_mark = mark.body();
        render::Drawing zero(place);
        cross(zero, {}, ZERO_ARM * pixel);
        m_cross = zero.body();
    }
    if (local)
        view.layers.push_back({.body = m_cross, .fill = {}, .line = colour(colours.grid), .width = 1.5, .over = true});
    view.layers.push_back({.body = m_mark, .fill = {}, .line = colour(colours.planeEdge), .width = 1.25, .over = true});

    m_letterBox.reset();
    const auto seen = view.camera.project(place.at(at), view.size);
    if (!local || (view.camera.perspective && seen.depth <= 0))
        return;
    if (const auto ink = QGuiApplication::palette().text().color(); !m_letter || ink != m_ink || view.scale != m_scale) {
        m_ink = ink;
        m_scale = view.scale;
        m_letter = letterO(view.scale, ink);
    }
    const double beside = BESIDE * view.scale;
    const render::Vec2 corner{std::round(seen.at.x + beside), std::round(seen.at.y + beside)};
    m_letterBox = {corner, {corner.x + m_letter->width, corner.y + m_letter->height}};
    view.labels.push_back({corner, m_letter, view.layers.size()});
}
