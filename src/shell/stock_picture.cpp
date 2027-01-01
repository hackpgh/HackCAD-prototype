#include "stock_picture.h"

#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include <algorithm>
#include <array>
#include <utility>

QColor stockColour(const QString &material) {
    // By what the name says, so that a birch plywood of a space has the colour of birch too.
    static const std::array<std::pair<QLatin1StringView, QColor>, 10> COLOURS{{{QLatin1StringView("circuit board"), QColor(186, 116, 62)}, // copper
                                                                             {QLatin1StringView("walnut"), QColor(112, 78, 54)},
                                                                             {QLatin1StringView("cherry"), QColor(178, 110, 72)},
                                                                             {QLatin1StringView("maple"), QColor(228, 203, 164)},
                                                                             {QLatin1StringView("birch"), QColor(226, 204, 158)},
                                                                             {QLatin1StringView("oak"), QColor(198, 160, 108)},
                                                                             {QLatin1StringView("hardboard"), QColor(120, 82, 56)},
                                                                             {QLatin1StringView("mdf"), QColor(176, 146, 112)},
                                                                             {QLatin1StringView("ply"), QColor(212, 176, 122)},
                                                                             {QLatin1StringView("softwood"), QColor(224, 188, 134)}}};
    for (const auto &[word, colour] : COLOURS)
        if (material.contains(word, Qt::CaseInsensitive))
            return colour;
    return {210, 176, 126};
}

QPixmap stockPicture(const StockFacts &stock, QSize size, double ratio) {
    QPixmap picture(size * ratio);
    picture.setDevicePixelRatio(ratio);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    const bool isSheet = stock.form == QLatin1StringView("sheet");
    const double w = size.width(), h = size.height();
    // Seen from the front and above: the top is a leaning rectangle, with the front and the right side under it.
    const double deep = isSheet ? h * 0.62 : h * 0.34, lean = isSheet ? w * 0.22 : w * 0.16;
    const double part = stock.actual.width > 0 ? stock.actual.thickness / stock.actual.width : 0.1;
    const double thick = isSheet ? std::clamp(h * part * 6, h * 0.05, h * 0.14) : std::clamp(h * part * 0.8, h * 0.12, h * 0.36);
    const double top = (h - deep - thick) / 2, left = 1, right = w - 1;
    const QPointF a(left, top + deep), b(right - lean, top + deep), c(right, top), d(left + lean, top), down(0, thick);
    const auto wood = stockColour(stock.material);
    painter.setPen(QPen(wood.darker(190), 1));
    painter.setBrush(wood);
    painter.drawPolygon(QPolygonF{a, b, c, d});
    if (stock.grain) {
        painter.setPen(QPen(wood.darker(128), 0.8));
        for (const double at : {0.2, 0.42, 0.6, 0.82}) {
            const QPointF from = a + (d - a) * at, to = b + (c - b) * at;
            QPainterPath line(from);
            line.cubicTo(from + (to - from) * 0.35 + QPointF(0, h * 0.03), from + (to - from) * 0.65 - QPointF(0, h * 0.03), to);
            painter.drawPath(line);
        }
        painter.setPen(QPen(wood.darker(190), 1));
    }
    painter.setBrush(wood.darker(122));
    painter.drawPolygon(QPolygonF{a, b, b + down, a + down});
    painter.setBrush(wood.darker(145));
    painter.drawPolygon(QPolygonF{b, c, c + down, b + down});
    if (stock.material.contains(QLatin1StringView("ply"), Qt::CaseInsensitive)) { // its layers
        painter.setPen(QPen(wood.darker(180), 0.6));
        painter.drawLine(a + down / 2, b + down / 2);
        painter.drawLine(b + down / 2, c + down / 2);
    }
    return picture;
}
