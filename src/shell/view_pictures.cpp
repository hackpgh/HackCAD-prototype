#include "view_pictures.h"

#include <QPainter>
#include <QPainterPath>
#include <QPalette>

namespace {

QPen linePen(const QPalette &palette) {
    return QPen(palette.color(QPalette::ButtonText), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
}

} // namespace

void drawCube(QPainter &painter, const QPalette &palette) {
    painter.setPen(linePen(palette));
    painter.drawPolygon(QPolygonF{{10, 2}, {17, 6}, {17, 14}, {10, 18}, {3, 14}, {3, 6}});
    painter.drawPolyline(QPolygonF{{3, 6}, {10, 10}, {17, 6}});
    painter.drawLine(QPointF(10, 10), QPointF(10, 18));
}

void drawHand(QPainter &painter, const QPalette &palette) {
    const auto colour = palette.color(QPalette::ButtonText);
    painter.setPen(QPen(colour, 2.2, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(6.2, 10), QPointF(6.2, 5.2));
    painter.drawLine(QPointF(9.1, 10), QPointF(9.1, 3.2));
    painter.drawLine(QPointF(12, 10), QPointF(12, 3.6));
    painter.drawLine(QPointF(14.9, 10), QPointF(14.9, 5.8));
    painter.drawLine(QPointF(6.4, 14), QPointF(3, 10.8));
    QPainterPath palm(QPointF(5.1, 9.5));
    palm.lineTo(16, 9.5);
    palm.lineTo(16, 13);
    palm.cubicTo(16, 16.4, 14, 18, 11, 18);
    palm.cubicTo(8, 18, 6.6, 16.6, 5.1, 14);
    palm.closeSubpath();
    painter.fillPath(palm, colour);
}

void drawTurning(QPainter &painter, const QPalette &palette) { drawTurning(painter, palette.color(QPalette::ButtonText), 1.8); }

void drawTurning(QPainter &painter, const QColor &colour, double width) {
    const double outline = width - 1.8; // of the halo around the arrows
    for (int i = 0; i < 2; ++i) {
        painter.setPen(QPen(colour, width, Qt::SolidLine, Qt::RoundCap));
        painter.setBrush(Qt::NoBrush);
        painter.drawArc(QRectF(4, 4, 12, 12), 25 * 16, 108 * 16);
        painter.setPen(outline > 0 ? QPen(colour, outline, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin) : QPen(Qt::NoPen));
        painter.setBrush(colour);
        painter.drawPolygon(QPolygonF{{12.4, 8.2}, {19.6, 8.2}, {16, 13}});
        painter.translate(PICTURE_SIDE, PICTURE_SIDE); // the other one, half a turn further
        painter.rotate(180);
    }
}

// The edges of both boxes lie in the middle of pixels where a picture is 16 pixels wide, so that they are sharp on any display.

void drawPerspectiveBox(QPainter &painter, const QPalette &palette) {
    const QRectF front(QPointF(1.875, 1.875), QPointF(18.125, 18.125)), back(QPointF(6.875, 6.875), QPointF(13.125, 13.125));
    painter.setPen(linePen(palette));
    painter.drawRect(front);
    painter.drawRect(back);
    painter.drawLine(front.topLeft(), back.topLeft());
    painter.drawLine(front.topRight(), back.topRight());
    painter.drawLine(front.bottomLeft(), back.bottomLeft());
    painter.drawLine(front.bottomRight(), back.bottomRight());
}

void drawParallelBox(QPainter &painter, const QPalette &palette) {
    const QPointF deep(5, -5);
    const QRectF front(QPointF(1.875, 6.875), QPointF(13.125, 18.125));
    painter.setPen(linePen(palette));
    painter.drawRect(front);
    painter.drawPolyline(QPolygonF{front.topLeft(), front.topLeft() + deep, front.topRight() + deep, front.bottomRight() + deep, front.bottomRight()});
    painter.drawLine(front.topRight(), front.topRight() + deep);
}
