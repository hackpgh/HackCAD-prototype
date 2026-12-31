#include "gear_preview.h"

#include "interface_scale.h"

#include <QPainter>
#include <QPainterPath>
#include <QTransform>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr QSize SHEET{240, 150};
constexpr QRgb GROUND = 0xf1f3f5, LINE = 0x343a40, PINION = 0x8db9ec, GEAR = 0xd8cdb8, CENTRES = 0x1864ab, FITS = 0x2b8a3e, GLASS = 0x6b7278;
/** How many modules the magnifier shows from edge to edge: about three teeth. */
constexpr double SEEN = 8;

} // namespace

GearPreview::GearPreview(QWidget *parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    whenScaled(*this, [this] {
        setMinimumWidth(scaled(SHEET.width() * 3 / 4));
        updateGeometry();
    });
}

QSize GearPreview::sizeHint() const { return scaled(SHEET); }

QPolygonF GearPreview::outlineOf(const QJsonValue &numbers) {
    const auto all = numbers.toArray();
    QPolygonF outline;
    outline.reserve(all.size() / 2);
    for (qsizetype i = 0; i + 1 < all.size(); i += 2)
        outline << QPointF(all[i].toDouble(), all[i + 1].toDouble());
    return outline;
}

QPointF GearPreview::middleOf(const QPolygonF &outline) {
    QPointF sum;
    for (const auto &point : outline)
        sum += point;
    return outline.isEmpty() ? sum : sum / double(outline.size());
}

void GearPreview::show(const QJsonArray &outlines, double module, bool fits, const QString &words) {
    const auto pinion = outlineOf(outlines.at(0)), gear = outlineOf(outlines.at(1));
    const auto to = middleOf(pinion);
    // The pinion on the left, as in the panel and in "3 to 1", so the line of centres is turned to point there.
    QTransform turn;
    turn.rotateRadians(std::atan2(0.0, -1.0) - std::atan2(to.y(), to.x()));
    m_gears = {turn.map(pinion), turn.map(gear)};
    m_module = module;
    m_fits = fits;
    // Where the outside circles overlap, in the middle: there the teeth are in each other.
    double reach = 0, inner = 0;
    for (const auto &point : m_gears[1])
        reach = std::max(reach, std::hypot(point.x(), point.y()));
    for (const auto &point : pinion)
        inner = std::max(inner, std::hypot(point.x() - to.x(), point.y() - to.y()));
    m_contact = -(reach + std::hypot(to.x(), to.y()) - inner) / 2;
    setAccessibleName(words);
    update();
}

void GearPreview::paintEvent(QPaintEvent * /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(GROUND));
    if (isEmpty())
        return;
    const double edge = 0.04 * height(), glass = std::min(height() - 2 * edge, 0.42 * width());
    const auto draw = [&](double scale, double line) {
        for (const auto &[outline, fill] : {std::pair(&m_gears[1], GEAR), std::pair(&m_gears[0], PINION)}) {
            painter.setPen(QPen(QColor(LINE), line / scale));
            painter.setBrush(QColor(fill));
            painter.drawPolygon(*outline);
        }
    };
    const auto place = [&](const QPointF &at, const QPointF &middle, double scale) {
        painter.translate(at);
        painter.scale(scale, -scale); // y goes up in the drawing
        painter.translate(-middle);
    };

    const auto all = m_gears[0].boundingRect().united(m_gears[1].boundingRect());
    const QRectF left(edge, edge, width() - glass - 3 * edge, height() - 2 * edge);
    const double whole = std::min(left.width() / all.width(), left.height() / all.height());
    painter.save();
    place(left.center(), all.center(), whole);
    draw(whole, 0.7);
    painter.setPen(QPen(QColor(CENTRES), 1.4 / whole, Qt::DashLine));
    painter.drawLine(middleOf(m_gears[0]), QPointF(0, 0));
    painter.restore();

    const QRectF round(width() - glass - edge, (height() - glass) / 2, glass, glass);
    QPainterPath hole;
    hole.addEllipse(round);
    painter.save();
    painter.setClipPath(hole);
    const double magnified = glass / (SEEN * m_module);
    place(round.center(), {m_contact, 0}, magnified);
    draw(magnified, 1.2);
    painter.restore();
    painter.setPen(QPen(QColor(GLASS), 1.5));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(round);

    if (!m_fits)
        return;
    const double size = 0.13 * height();
    painter.setPen(QPen(QColor(FITS), 0.2 * size, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPolyline(QPolygonF{{edge * 1.5, edge + 0.55 * size}, {edge * 1.5 + 0.35 * size, edge + 0.9 * size}, {edge * 1.5 + size, edge + 0.15 * size}});
}
