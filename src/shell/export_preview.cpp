#include "export_preview.h"

#include "interface_scale.h"
#include "theme.h"

#include "camera.h"
#include "scene.h"

#include <QEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <QPointF>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

/** So much of the colour of an edge is in the sides of the triangles: thousands of them must not hide the shape. */
constexpr float FACET_LINE = 0.35F;
constexpr double BAR = 100;            ///< Millimetres of the bar.
constexpr double MOST_OF_WIDTH = 0.8;  ///< The bar takes no more of the picture than that: what is tiny looks tiny beside it.
constexpr int FOOT = 34;               ///< Height of the bar with its text and the room around them.

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

render::Colour between(const QColor &from, const QColor &to, float part) {
    const auto mix = [part](float a, float b) { return a + (b - a) * part; };
    return {mix(from.redF(), to.redF()), mix(from.greenF(), to.greenF()), mix(from.blueF(), to.blueF()), 1};
}

} // namespace

ExportPreview::ExportPreview(QSize least, QWidget *parent) : QWidget(parent), m_least(least) {}

QSize ExportPreview::sizeHint() const { return scaled(m_least); }

void ExportPreview::setBodies(std::vector<std::shared_ptr<const render::Body>> bodies) {
    m_bodies = std::move(bodies);
    m_picture = {};
    update();
}

void ExportPreview::setUnit(double millimetres) {
    m_unit = millimetres;
    m_picture = {};
    update();
}

void ExportPreview::changeEvent(QEvent *event) {
    if (event->type() == QEvent::PaletteChange)
        m_picture = {}; // Qt paints it after this event
    QWidget::changeEvent(event);
}

QImage ExportPreview::picture(double ratio) {
    if (!m_canDraw)
        m_canDraw = m_renderer.start({});
    if (!*m_canDraw)
        return {};
    render::Scene scene;
    std::optional<render::Bounds> box;
    for (std::size_t i = 0; i < m_bodies.size(); ++i) {
        scene.set(std::to_string(i), m_bodies[i]);
        const auto &[low, high] = m_bodies[i]->bounds;
        if (!box)
            box = render::Bounds{low, high};
        box->low = {std::min(box->low.x, low.x), std::min(box->low.y, low.y), std::min(box->low.z, low.z)};
        box->high = {std::max(box->high.x, high.x), std::max(box->high.y, high.y), std::max(box->high.z, high.z)};
    }
    render::View view;
    view.size = {double(qRound(width() * ratio)), double(qRound(height() * ratio))};
    view.scale = ratio * interfaceScale();
    const auto from = render::direction(render::StandardView::isometric); // front, right and above
    view.camera.azimuth = from.azimuth;
    view.camera.elevation = from.elevation;
    view.camera.perspective = false;
    m_barLength = 0;
    if (box) {
        const double foot = m_unit > 0 ? scaled(FOOT) * ratio : 0, free = view.size.height - 2 * foot;
        view.camera.fit(cornersOf(*box), {view.size.width, free});
        view.camera.height *= view.size.height / free;
        if (m_unit > 0) {
            view.camera.height = std::max(view.camera.height, BAR / m_unit * view.size.height / (view.size.width * MOST_OF_WIDTH));
            m_barLength = BAR / m_unit / view.camera.height * height();
        }
    }
    const auto colours = viewColours(palette());
    const auto face = colour(colours.face), side = between(colours.face, colours.edge, FACET_LINE);
    view.style = {colour(colours.background), face, side, face, side, face, side, colour(colours.plane), colour(colours.planeEdge)};
    const auto image = m_renderer.picture(scene, view);
    if (!image)
        return {};
    auto drawn = qtImage(*image);
    drawn.setDevicePixelRatio(ratio);
    return drawn;
}

void ExportPreview::paintEvent(QPaintEvent *) {
    const double ratio = devicePixelRatioF();
    if (m_picture.isNull() || m_picture.size() != QSize(qRound(width() * ratio), qRound(height() * ratio)))
        m_picture = picture(ratio);
    QPainter painter(this);
    if (!m_picture.isNull()) {
        painter.drawImage(rect(), m_picture);
        if (m_barLength > 0)
            drawBar(painter);
        return;
    }
    painter.setPen(palette().color(QPalette::PlaceholderText));
    painter.drawText(rect(), Qt::AlignCenter | Qt::TextWordWrap, tr("No picture: this computer has no graphics device for it"));
}

/** The bar with its length above it, in the lower left corner. */
void ExportPreview::drawBar(QPainter &painter) const {
    const double left = scaled(12), foot = height() - scaled(10), end = scaled(4);
    const double right = left + std::max(m_barLength, 1.0);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(palette().color(QPalette::WindowText), scaled(1.5)));
    painter.drawLine(QPointF(left, foot), QPointF(right, foot));
    painter.drawLine(QPointF(left, foot - end), QPointF(left, foot + end));
    painter.drawLine(QPointF(right, foot - end), QPointF(right, foot + end));
    painter.drawText(QPointF(left + end, foot - end), tr("%1 mm").arg(int(BAR)));
}
