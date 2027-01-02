#include "numbered_measures.h"

#include "interface_scale.h"

#include <QPainter>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QWidget>

#include <algorithm>
#include <cmath>

namespace {
constexpr double TICK = 5; ///< Half as long as the stroke at the end of a measure, in units of the desktop at 100 %.
}

NumberedMeasures::NumberedMeasures(QPainter &painter, const QWidget &widget)
    : m_painter(painter), m_palette(widget.palette()), m_line(m_palette.color(QPalette::Text)),
      m_ring(std::max(9.0 * interfaceScale(), widget.fontMetrics().height() * 0.62)) {}

QPen NumberedMeasures::pen(bool isKnown, double width) const {
    QPen pen(isKnown ? m_line : m_palette.color(QPalette::PlaceholderText), scaled(width));
    if (!isKnown)
        pen.setDashPattern({4, 3});
    return pen;
}

QPen NumberedMeasures::leader(bool isNext, double width) const {
    return {isNext ? m_palette.color(QPalette::Highlight) : m_line, scaled(width)};
}

void NumberedMeasures::badge(const QPointF &at, int number, bool isNext) {
    m_painter.setPen(leader(isNext, 1.2));
    m_painter.setBrush(m_palette.color(isNext ? QPalette::Highlight : QPalette::Base));
    m_painter.drawEllipse(at, m_ring, m_ring);
    if (isNext) {
        m_painter.setBrush(Qt::NoBrush);
        m_painter.drawEllipse(at, m_ring + scaled(3.0), m_ring + scaled(3.0));
    }
    m_painter.setPen(m_palette.color(isNext ? QPalette::HighlightedText : QPalette::Text));
    const QRectF box(at - QPointF(m_ring, m_ring), QSizeF(2 * m_ring, 2 * m_ring));
    m_painter.drawText(box, Qt::AlignCenter, QString::number(number));
}

void NumberedMeasures::measure(const QPointF &from, const QPointF &to, int number, bool isNext, double along) {
    const auto way = to - from;
    const double length = std::hypot(way.x(), way.y());
    m_painter.setPen(leader(isNext, isNext ? 2.5 : 1.0));
    m_painter.drawLine(from, to);
    if (length > 0) {
        const auto tick = QPointF(-way.y(), way.x()) / length * scaled(TICK);
        m_painter.drawLine(from - tick, from + tick);
        m_painter.drawLine(to - tick, to + tick);
    }
    badge(from + way * along, number, isNext);
}
