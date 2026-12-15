#include "lock.h"

#include "interface_scale.h"

#include <QPainter>
#include <QPixmap>

namespace {

/** Draws the padlock at the top left of what is painted. */
void drawLock(QPainter &painter, const QColor &colour) {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(interfaceScale(), interfaceScale());
    painter.setPen(QPen(colour, 1.5));
    painter.drawArc(QRectF(3, 1, 6, 8), 0, 180 * 16);
    painter.drawLine(QPointF(3, 5), QPointF(3, 7));
    painter.drawLine(QPointF(9, 5), QPointF(9, 7));
    painter.setPen(Qt::NoPen);
    painter.setBrush(colour);
    painter.drawRoundedRect(QRectF(1, 6, 10, 7), 1.5, 1.5);
}

} // namespace

Lock::Lock() { setScaledFixedSize(*this, LOCK_SIZE); }

void Lock::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    drawLock(painter, palette().color(QPalette::PlaceholderText));
}

QIcon lockIcon(const QWidget &shownOn) {
    QPixmap picture(scaled(LOCK_SIZE) * shownOn.devicePixelRatio());
    picture.setDevicePixelRatio(shownOn.devicePixelRatio());
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    drawLock(painter, shownOn.palette().color(QPalette::PlaceholderText));
    painter.end();
    return QIcon(picture);
}
