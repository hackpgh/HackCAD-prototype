#include "sheet_cuts.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QLineF>
#include <QPainter>
#include <QPen>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr double LETTER = 5; ///< The height of the letters of a cutting line, in mm.

} // namespace

void drawHatching(QPainter &painter, const QJsonArray &cuts, const PaperToScreen &at, const QPen &pen) {
    painter.setPen(pen);
    for (const auto &cut : cuts) {
        QList<QLineF> strokes;
        for (const auto &stroke : cut.toObject()[u"strokes"].toArray())
            if (const auto n = numbersIn(stroke); n.size() >= 4)
                strokes << QLineF(at({n[0], n[1]}), at({n[2], n[3]}));
        painter.drawLines(strokes);
    }
}

void drawCutting(QPainter &painter, const QJsonObject &cutting, const PaperToScreen &at, double perMm, const QPen &pen) {
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    if (const auto n = numbersIn(cutting[u"numbers"]); cutting[u"form"].toString() == u"circle"_s && n.size() >= 3)
        painter.drawEllipse(at({n[0], n[1]}), n[2] * perMm, n[2] * perMm);
    else if (n.size() >= 4)
        painter.drawLine(at({n[0], n[1]}), at({n[2], n[3]}));
    for (const auto &arrow : cutting[u"arrows"].toArray())
        if (const auto n = numbersIn(arrow); n.size() >= 4) {
            const QPointF from(n[0], n[1]), tip(n[2], n[3]);
            const double length = QLineF(from, tip).length();
            if (length <= 0)
                continue;
            const auto way = (tip - from) / length;
            painter.setPen(QPen(pen.color(), pen.widthF(), Qt::SolidLine, Qt::FlatCap));
            painter.setBrush(Qt::NoBrush);
            painter.drawLine(at(from), at(tip - way));
            painter.setPen(Qt::NoPen);
            painter.setBrush(pen.color());
            drawArrowHead(painter, tip, way, at);
        }
    painter.setPen(pen.color());
    painter.setBrush(Qt::NoBrush);
    setPaperFont(painter, LETTER, perMm);
    for (const auto &letter : cutting[u"letters"].toArray())
        if (const auto n = numbersIn(letter); n.size() >= 2) {
            const auto middle = at({n[0], n[1]});
            const double half = LETTER * perMm;
            painter.drawText(QRectF(middle.x() - half, middle.y() - half, 2 * half, 2 * half), Qt::AlignCenter | Qt::TextDontClip,
                             cutting[u"letter"].toString());
        }
}
