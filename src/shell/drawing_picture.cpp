#include "drawing_picture.h"

#include "interface_scale.h"
#include "theme.h"

#include <QPainter>
#include <QTransform>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

DrawingPicture::DrawingPicture(QWidget *parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAccessibleName(tr("The drawing"));
}

void DrawingPicture::setLines(const QJsonArray &lines) {
    m_closed = m_open = QPainterPath();
    m_ends.clear();
    for (const auto &line : lines) {
        const auto points = line["points"_L1].toArray();
        const bool isOpen = line["open"_L1].toBool();
        auto &path = isOpen ? m_open : m_closed;
        QPointF at;
        for (qsizetype i = 0; i < points.size(); ++i) {
            at = {points[i][0].toDouble(), -points[i][1].toDouble()}; // up is down on a screen
            i == 0 ? path.moveTo(at) : path.lineTo(at);
            if (isOpen && (i == 0 || i == points.size() - 1))
                m_ends << at;
        }
    }
    setAccessibleDescription(m_ends.isEmpty() ? QString() : tr("The ends of open outlines are marked"));
    update();
}

QSize DrawingPicture::sizeHint() const { return {scaled(200), scaled(140)}; }

void DrawingPicture::paintEvent(QPaintEvent * /*event*/) {
    const auto box = m_closed.boundingRect().united(m_open.boundingRect());
    if (box.isEmpty() && m_ends.isEmpty())
        return;
    const double edge = scaled(10), circle = scaled(5);
    const double by = std::min((width() - 2 * edge) / std::max(box.width(), 1e-6), (height() - 2 * edge) / std::max(box.height(), 1e-6));
    QTransform place;
    place.translate(width() / 2.0, height() / 2.0);
    place.scale(by, by);
    place.translate(-box.center().x(), -box.center().y());
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(palette().color(QPalette::WindowText), scaled(1)));
    painter.drawPath(place.map(m_closed));
    painter.setPen(QPen(checkColour(palette()), scaled(2)));
    painter.drawPath(place.map(m_open));
    for (const auto &end : m_ends)
        painter.drawEllipse(place.map(end), circle, circle);
}
