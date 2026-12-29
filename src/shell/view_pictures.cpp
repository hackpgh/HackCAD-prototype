#include "view_pictures.h"

#include "renderer.h"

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

void drawDisplay(QPainter &painter, const QPalette &palette, render::Display display) {
    using render::Display;
    // Not from the corner as drawCube(), where the edges behind would lie on those in front.
    const QPolygonF front{{2, 7}, {13, 7}, {13, 18}, {2, 18}}, top{{2, 7}, {7, 2}, {18, 2}, {13, 7}}, side{{13, 7}, {18, 2}, {18, 13}, {13, 18}};
    const auto fill = [&](const QPolygonF &face, double strength) {
        auto colour = palette.color(QPalette::ButtonText);
        colour.setAlphaF(static_cast<float>(strength));
        painter.setPen(Qt::NoPen);
        painter.setBrush(colour);
        painter.drawPolygon(face);
    };
    if (display != Display::wireframe) {
        const bool isPlain = display == Display::shaded; // lines have to stand out from what is filled
        const bool isEven = display == Display::xray;
        fill(front, isPlain ? 0.6 : isEven ? 0.3 : 0.2);
        fill(top, isPlain ? 0.3 : isEven ? 0.3 : 0.1);
        fill(side, isPlain ? 1 : isEven ? 0.3 : 0.24);
    }
    if (display == Display::shaded)
        return;
    auto pen = linePen(palette);
    pen.setWidthF(1.4);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(pen);
    for (const auto &face : {front, top, side})
        painter.drawPolygon(face);
    if (display == Display::shaded_edges)
        return;
    pen.setWidthF(1.0); // those behind
    painter.setPen(pen);
    for (const auto &to : {QPointF(2, 18), QPointF(7, 2), QPointF(18, 13)})
        painter.drawLine(QPointF(7, 13), to);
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

// The projection button: a floor grid. All its lines lie on the middle of pixels where a picture is 16 pixels wide (a unit of the picture
// is then 0.8 pixel), the sideways ones as far as slanting lines can, so that they stay apart on any display.

namespace {

/** The grid between the given sides, in pixels of a 16 pixel picture, drawn thin so that the lines do not run together at 16 px. */
void drawGrid(QPainter &painter, const QPalette &palette, const QList<double> &back, const QList<double> &front, const QList<double> &rows,
              double top, double bottom) {
    constexpr double TO_UNITS = double(PICTURE_SIDE) / 16;
    painter.save();
    painter.scale(TO_UNITS, TO_UNITS);
    painter.setPen(QPen(palette.color(QPalette::ButtonText), 1.0, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    for (qsizetype i = 0; i < back.size(); ++i)
        painter.drawLine(QPointF(back[i], top), QPointF(front[i], bottom));
    const double reach = (front.last() - front.first()) - (back.last() - back.first());
    for (const double y : rows) {
        const double by = (y - top) / (bottom - top), half = ((back.last() - back.first()) + reach * by) / 2, middle = (front.first() + front.last()) / 2;
        painter.drawLine(QPointF(middle - half - 0.5, y), QPointF(middle + half + 0.5, y));
    }
    painter.restore();
}

} // namespace

void drawFloorGrid(QPainter &painter, const QPalette &palette) {
    drawGrid(painter, palette, {4.5, 6.5, 9.5, 11.5}, {1.5, 5.5, 10.5, 14.5}, {3.5, 6.5, 9.5, 13.5}, 3.5, 13.5);
}

void drawFlatGrid(QPainter &painter, const QPalette &palette) {
    drawGrid(painter, palette, {1.5, 5.5, 10.5, 14.5}, {1.5, 5.5, 10.5, 14.5}, {3.5, 6.5, 10.5, 13.5}, 3.5, 13.5);
}
