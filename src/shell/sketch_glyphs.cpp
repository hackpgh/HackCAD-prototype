#include "sketch_glyphs.h"

#include "interface_scale.h"

#include <QHash>
#include <QImage>
#include <QLineF>
#include <QPainter>

#include <cmath>
#include <cstdint>
#include <memory>
#include <utility>

namespace {

constexpr double SIZE = 18;    ///< Of the box around a sign, in pixels at 100 %.
constexpr double BESIDE = 12;  ///< From its place to the box, right and up.

/** The signs of the rules. They are drawn, as not every system has letters for them. */
void drawRule(QPainter &painter, const QString &rule) { // in a box from 0 to 18
    const auto is = [&](const char *name) { return rule == QLatin1String(name); };
    const auto dot = [&](const QPointF &at, double radius) {
        painter.setBrush(painter.pen().color());
        painter.drawEllipse(at, radius, radius);
        painter.setBrush(Qt::NoBrush);
    };
    if (is("horizontal")) {
        painter.drawLine(QLineF(4, 9, 14, 9));
    } else if (is("vertical")) {
        painter.drawLine(QLineF(9, 4, 9, 14));
    } else if (is("parallel")) {
        painter.drawLine(QLineF(5, 14, 9, 4));
        painter.drawLine(QLineF(9, 14, 13, 4));
    } else if (is("perpendicular")) {
        painter.drawLine(QLineF(4, 14, 14, 14));
        painter.drawLine(QLineF(9, 14, 9, 4));
    } else if (is("tangent")) {
        painter.drawLine(QLineF(4, 5, 14, 5));
        painter.drawArc(QRectF(4.5, 5, 9, 9), 0, 360 * 16);
    } else if (is("midpoint")) {
        painter.drawPolygon(QPolygonF{{9, 4.5}, {14, 13}, {4, 13}});
    } else if (is("on")) {
        painter.drawArc(QRectF(2, 7, 14, 14), 30 * 16, 120 * 16);
        dot({9, 7}, 2.2);
    } else if (is("equal")) {
        painter.drawLine(QLineF(4, 7, 14, 7));
        painter.drawLine(QLineF(4, 11, 14, 11));
    } else if (is("symmetric")) {
        painter.drawLine(QLineF(3.5, 9, 14.5, 9));
        painter.drawPolyline(QPolygonF{{6, 6.5}, {3.5, 9}, {6, 11.5}});
        painter.drawPolyline(QPolygonF{{12, 6.5}, {14.5, 9}, {12, 11.5}});
    } else if (is("concentric")) {
        painter.drawEllipse(QPointF(9, 9), 5.2, 5.2);
        painter.drawEllipse(QPointF(9, 9), 2.2, 2.2);
    } else if (is("lock")) {
        painter.drawArc(QRectF(6, 3.5, 6, 8), 0, 180 * 16);
        painter.setBrush(painter.pen().color());
        painter.drawRect(QRectF(4.8, 8.2, 8.4, 5.6));
        painter.setBrush(Qt::NoBrush);
    } else { // two ends in one place
        dot({9, 9}, 3.2);
    }
}

std::shared_ptr<const render::Image> picture(const QString &rule, double pixels) {
    static QHash<std::pair<QString, int>, std::shared_ptr<const render::Image>> made;
    const int side = int(std::ceil(scaled(SIZE) * pixels));
    auto &known = made[{rule, side}];
    if (known)
        return known;
    QImage box(side, side, QImage::Format_RGBA8888_Premultiplied);
    box.fill(Qt::transparent);
    QPainter painter(&box);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(side / SIZE, side / SIZE);
    const QColor blue(0x1a5fb4); // on white in every theme, as it lies over the model
    painter.setPen(QPen(blue, 1));
    painter.setBrush(Qt::white);
    painter.drawRoundedRect(QRectF(0.5, 0.5, SIZE - 1, SIZE - 1), 3.5, 3.5);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(blue, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    drawRule(painter, rule);
    painter.end();
    auto image = std::make_shared<render::Image>();
    image->width = image->height = std::uint32_t(side);
    for (int y = 0; y < side; ++y)
        image->pixels.insert(image->pixels.end(), box.constScanLine(y), box.constScanLine(y) + side * 4);
    return known = std::move(image);
}

} // namespace

void addSigns(render::View &view, const std::vector<SketchSign> &signs, double pixels) {
    std::vector<QPointF> taken;
    for (const auto &sign : signs) {
        const double size = scaled(SIZE), beside = scaled(BESIDE);
        QPointF at = sign.at + QPointF(beside, -beside - size);
        for (bool isFree = false; !isFree;) { // next to those that are there already
            isFree = true;
            for (const auto &other : taken)
                if (std::abs(other.x() - at.x()) < size && std::abs(other.y() - at.y()) < size) {
                    at.setX(other.x() + size + scaled(2.0));
                    isFree = false;
                }
        }
        taken.push_back(at);
        view.labels.push_back({{std::round(at.x() * pixels), std::round(at.y() * pixels)}, picture(sign.rule, pixels)});
    }
}
