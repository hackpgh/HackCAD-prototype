#include "bit_picture.h"

#include "interface_scale.h"
#include "popups.h"
#include "theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

BitPicture::BitPicture(QWidget *parent) : QWidget(parent) {
    standOver(*this);
    setPalette(QToolTip::palette());
}

void BitPicture::setBit(const QString &width, const QString &radius) {
    m_width = width;
    m_radius = radius;
    setAccessibleName(words());
    resize(sizeHint());
    update();
}

QString BitPicture::words() const { return tr("A round %1 bit leaves inside corners with a radius of %2").arg(m_width, m_radius); }

QSize BitPicture::sizeHint() const { return {scaled(260), scaled(150)}; }

void BitPicture::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto text = palette().color(QPalette::ToolTipText), mark = checkColour(palette());
    painter.fillRect(rect(), palette().color(QPalette::ToolTipBase));
    painter.setPen(text);
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
    painter.scale(width() / 260.0, height() / 150.0);
    painter.setPen(QPen(text, 1.5));
    painter.drawRect(QRectF(50, 12, 20, 40)); // the shank
    painter.drawRect(QRectF(44, 52, 32, 62)); // the bit, with its cutting edges
    for (const double top : {54.0, 74.0, 94.0})
        painter.drawLine(QPointF(44, top + 18), QPointF(76, top));
    QPainterPath corner; // the wall of the pocket, seen from above
    corner.moveTo(150, 114);
    corner.lineTo(150, 50);
    corner.arcTo(QRectF(150, 18, 64, 64), 180, -90);
    corner.lineTo(246, 18);
    painter.setPen(QPen(text, 2.5));
    painter.drawPath(corner);
    painter.setPen(QPen(mark, 1.5, Qt::DashLine));
    painter.drawEllipse(QRectF(151.5, 19.5, 61, 61));
    painter.setPen(text);
    painter.drawText(QRectF(4, 118, 116, 26), Qt::AlignCenter | Qt::TextWordWrap, tr("%1 bit").arg(m_width));
    painter.drawText(QRectF(130, 118, 126, 26), Qt::AlignCenter | Qt::TextWordWrap, tr("R%1 corner").arg(m_radius));
}
