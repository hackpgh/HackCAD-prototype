#include "warning_sign.h"

#include "interface_scale.h"
#include "theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>

void drawWarningSign(QPainter &painter, const QPointF &corner, const QPalette &palette) {
    const double side = scaled(WARNING_SIGN);
    const auto ground = palette.color(QPalette::Base);
    QPainterPath triangle;
    triangle.moveTo(corner.x() + side / 2, corner.y() - side * 0.87);
    triangle.lineTo(corner.x() + side, corner.y());
    triangle.lineTo(corner);
    triangle.closeSubpath();
    painter.setPen(QPen(ground, scaled(1.0)));
    painter.setBrush(wrongColour(palette));
    painter.drawPath(triangle);
    painter.setPen(QPen(ground, scaled(1.6), Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(corner.x() + side / 2, corner.y() - side * 0.6), QPointF(corner.x() + side / 2, corner.y() - side * 0.3));
    painter.drawPoint(QPointF(corner.x() + side / 2, corner.y() - side * 0.14));
}
