#include "cutting_preview.h"

#include "interface_scale.h"
#include "theme.h"

#include <QColor>
#include <QLineF>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QSizeF>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr double MARGIN = 14;                 ///< Around the sheet, at 100 %.
constexpr double LEAST_ZOOM = 0.5, MOST_ZOOM = 400;
constexpr double REACH = 6;                   ///< How near a click must be to a contour, at 100 %.
constexpr double SPOT = 4;                    ///< The radius of the mark on a gap, at 100 %.
const QColor PALE(0xb8, 0xbe, 0xc4), KERF(0x6b, 0x72, 0x78), WRONG(0xd6, 0x33, 0x2a), SHEET(Qt::white), AROUND(0xf7, 0xf8, 0xfa);

/** The colour of an operation's layer. */
QColor colourOf(const QJsonObject &layers, const QString &operation) {
    const QColor colour(layers[operation][u"colour"].toString());
    return colour.isValid() ? colour : QColor(Qt::black);
}

/** The line of an operation: cut solid, score dashed, engrave dotted, as the mockup draws them. */
QPen penOf(const QJsonObject &layers, const QString &operation, double width) {
    if (operation == QLatin1String("leave_out")) {
        QPen pen(PALE, width, Qt::DashLine);
        pen.setDashPattern({2, 4});
        pen.setCapStyle(Qt::FlatCap); // a square end would fill the gaps
        return pen;
    }
    QPen pen(colourOf(layers, operation), width);
    if (operation == QLatin1String("score"))
        pen.setDashPattern({7 / width, 3 / width});
    else if (operation == QLatin1String("engrave"))
        pen.setDashPattern({2 / width, 3 / width});
    pen.setCapStyle(Qt::FlatCap);
    return pen;
}

QPainterPath pathOf(const QPolygonF &points, bool closed) {
    QPainterPath path;
    if (points.isEmpty())
        return path;
    path.addPolygon(points);
    if (closed)
        path.closeSubpath();
    return path;
}

} // namespace

QPixmap cutLineSample(const QJsonObject &layers, const QString &operation, qreal ratio) {
    const QSizeF size = scaled(QSize(30, 12));
    QPixmap picture((size * ratio).toSize());
    picture.setDevicePixelRatio(ratio);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(penOf(layers, operation, scaled(2.2)));
    painter.drawLine(QPointF(scaled(2.0), size.height() / 2), QPointF(size.width() - scaled(2.0), size.height() / 2));
    return picture;
}

CuttingPreview::CuttingPreview() {
    setObjectName(u"cuttingPreview"_s);
    setScaledMinimumSize(*this, QSize(320, 200));
    setFocusPolicy(Qt::NoFocus); // the list is the way to the contours from the keyboard (A1)
    setMouseTracking(false);
    setToolTip(tr("Wheel: zoom · drag: move · double-click: fit · click a line to choose it"));
}

QSize CuttingPreview::sizeHint() const { return scaled(QSize(480, 308)); }

void CuttingPreview::showReport(const CutReport &report, const QJsonObject &layers) {
    m_report = report;
    m_layers = layers;
    update();
}

void CuttingPreview::setChosen(const QString &key) {
    if (m_chosen == key)
        return;
    m_chosen = key;
    update();
}

void CuttingPreview::fit() {
    m_zoom = 1;
    m_shift = {};
    update();
}

/** From mm, y up, to pixels: the box of the contours fits the widget, then the zoom and the shift. */
QTransform CuttingPreview::toScreen() const {
    const auto box = m_report.box;
    const double margin = scaled(MARGIN);
    const double w = std::max(box.width(), 1e-3), h = std::max(box.height(), 1e-3);
    const double k = std::min((width() - 2 * margin) / w, (height() - 2 * margin) / h) * m_zoom;
    const QPointF middle(width() / 2.0 + m_shift.x(), height() / 2.0 + m_shift.y());
    QTransform result;
    result.translate(middle.x(), middle.y());
    result.scale(k, -k);
    result.translate(-box.center().x(), -box.center().y());
    return result;
}

void CuttingPreview::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), AROUND);
    if (m_report.contours.isEmpty())
        return;
    const auto screen = toScreen();
    const auto sheet = screen.mapRect(m_report.box);
    painter.fillRect(sheet, SHEET); // the material is white in any colours of the app
    QStringList troubled;
    for (const auto &trouble : std::as_const(m_report.troubles))
        troubled << trouble.contour;
    for (const auto &contour : std::as_const(m_report.contours)) {
        const bool chosen = contour.key == m_chosen;
        if (contour.operation == QLatin1String("cut") && contour.cut != contour.points && !contour.cut.isEmpty()) {
            QPen kerf(KERF, scaled(1.0));
            kerf.setDashPattern({4, 3});
            kerf.setCapStyle(Qt::FlatCap);
            painter.setPen(kerf);
            painter.drawPath(screen.map(pathOf(contour.cut, contour.closed)));
        }
        const double width = scaled(chosen ? 3.5 : 2.0);
        auto pen = troubled.contains(contour.name) ? QPen(WRONG, width) : penOf(m_layers, contour.operation, width);
        painter.setPen(pen);
        painter.drawPath(screen.map(pathOf(contour.points, contour.closed)));
    }
    const double spot = scaled(SPOT);
    painter.setFont(smallFont(font()));
    for (const auto &gap : std::as_const(m_report.gaps)) {
        const auto from = screen.map(gap.from), to = screen.map(gap.to);
        painter.setPen(QPen(WRONG, scaled(2.0)));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QLineF(from, to).center(), spot + QLineF(from, to).length() / 2, spot + QLineF(from, to).length() / 2);
        painter.drawLine(from, to);
        const auto text = tr("%1 mm").arg(QLocale().toString(gap.size, 'g', 3));
        painter.drawText(QLineF(from, to).center() + QPointF(spot * 2, -spot * 2), text);
    }
}

std::optional<QString> CuttingPreview::contourAt(const QPointF &at) const {
    const auto screen = toScreen();
    double best = scaled(REACH);
    std::optional<QString> result;
    for (const auto &contour : m_report.contours) {
        const auto points = screen.map(contour.points);
        const auto count = points.size() - (contour.closed ? 0 : 1);
        for (qsizetype i = 0; i < count; ++i) {
            const QPointF a = points[i], b = points[(i + 1) % points.size()];
            const QPointF along = b - a;
            const double length = QPointF::dotProduct(along, along);
            const double t = length > 0 ? std::clamp(QPointF::dotProduct(at - a, along) / length, 0.0, 1.0) : 0.0;
            const double distance = QLineF(at, a + along * t).length();
            if (distance < best) {
                best = distance;
                result = contour.key;
            }
        }
    }
    return result;
}

void CuttingPreview::wheelEvent(QWheelEvent *event) {
    const double old = m_zoom;
    m_zoom = std::clamp(m_zoom * std::pow(1.0015, event->angleDelta().y()), LEAST_ZOOM, MOST_ZOOM);
    // the point under the pointer stays there
    const QPointF middle(width() / 2.0 + m_shift.x(), height() / 2.0 + m_shift.y());
    m_shift += (event->position() - middle) * (1 - m_zoom / old);
    update();
    event->accept();
}

void CuttingPreview::mousePressEvent(QMouseEvent *event) {
    m_pressed = event->position().toPoint();
    m_shiftAtPress = m_shift;
    m_dragged = false;
}

void CuttingPreview::mouseMoveEvent(QMouseEvent *event) {
    if (!(event->buttons() & Qt::LeftButton))
        return;
    const auto moved = event->position().toPoint() - m_pressed;
    m_dragged = m_dragged || moved.manhattanLength() > scaled(4);
    if (m_dragged) {
        m_shift = m_shiftAtPress + moved;
        update();
    }
}

void CuttingPreview::mouseReleaseEvent(QMouseEvent *event) {
    if (m_dragged || event->button() != Qt::LeftButton)
        return;
    if (const auto key = contourAt(event->position()))
        emit clicked(*key);
}

void CuttingPreview::mouseDoubleClickEvent(QMouseEvent *) { fit(); }
