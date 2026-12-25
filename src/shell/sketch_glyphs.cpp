#include "sketch_glyphs.h"

#include "interface_scale.h"
#include "mark_room.h"
#include "render_image.h"

#include <QFontMetricsF>
#include <QGuiApplication>
#include <QHash>
#include <QImage>
#include <QLineF>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

namespace {

constexpr double SIZE = 18;    ///< Of the box around a sign, in pixels at 100 %.
constexpr double BESIDE = 12;  ///< From its place to the box, right and up.

} // namespace

/** They are drawn, as not every system has letters for them. */
void drawRule(QPainter &painter, const QString &rule) {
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
    } else if (is("collinear")) {
        painter.drawLine(QLineF(1.8, 7.4, 16.2, 7.4)); // as wide as there is room; that of an equal set is short and has a letter
        painter.drawLine(QLineF(1.8, 10.6, 16.2, 10.6));
    } else if (is("construction")) {
        for (const double x : {2.5, 7.5, 12.5})
            painter.drawLine(QLineF(x, 9, x + 2.8, 9));
    } else if (is("warning")) {
        painter.drawPolygon(QPolygonF{{9, 3}, {15.5, 14.5}, {2.5, 14.5}});
        painter.drawLine(QLineF(9, 7.2, 9, 10.2));
        dot({9, 12.3}, 0.4);
    } else if (is("link")) {
        painter.drawRoundedRect(QRectF(2.5, 6.5, 7.5, 5), 2.5, 2.5);
        painter.drawRoundedRect(QRectF(8, 6.5, 7.5, 5), 2.5, 2.5);
    } else if (is("broken link")) { // its halves apart, with a stroke through the gap
        painter.drawArc(QRectF(2, 6.5, 6, 5), 90 * 16, 180 * 16);
        painter.drawArc(QRectF(10, 6.5, 6, 5), -90 * 16, 180 * 16);
        painter.drawLine(QLineF(11, 3.5, 7, 14.5));
    } else if (is("coincident")) { // two ends in one place
        dot({9, 9}, 3.2);
    } else { // a size, between two arrows
        painter.drawLine(QLineF(3, 4, 3, 14));
        painter.drawLine(QLineF(15, 4, 15, 14));
        painter.drawLine(QLineF(5, 9, 13, 9));
    }
}

namespace {

/** A picture of a sign in its box, as many pixels high as the box is. */
std::shared_ptr<const render::Image> picture(const SketchSign &sign, double pixels) {
    using Key = std::tuple<QString, QString, int, bool, bool, bool, bool, int>;
    static std::map<Key, std::shared_ptr<const render::Image>> made;
    const int side = int(std::ceil(scaled(SIZE) * pixels));
    if (made.size() > 2000) // sizes that were typed, and no longer are
        made.clear();
    auto &known = made[{sign.rule, sign.text, int(sign.tone), sign.named, sign.measured, sign.drafted, sign.faded, side}];
    if (known)
        return known;
    auto font = QGuiApplication::font();
    const bool isSize = sign.rule.isEmpty(), isGroup = sign.rule == QLatin1String("group");
    const bool isReference = sign.rule == QLatin1String("reference"); // only its text, R-SKT-041 C1
    font.setPixelSize(isSize ? 12 : 11);
    const bool isGhost = sign.tone == SketchSign::Tone::ghost;
    font.setBold(!isSize || isGhost);
    const double before = isGroup ? 0 : isReference ? 5 : sign.drafted ? 3 : isSize ? 7 : SIZE - 2;
    const double units = sign.text.isEmpty() || isGroup ? SIZE : std::ceil(before + QFontMetricsF(font).horizontalAdvance(sign.text) + (isSize ? before : 5));
    const int width = int(std::ceil(side * units / SIZE));
    QImage box(width, side, QImage::Format_RGBA8888_Premultiplied);
    box.fill(Qt::transparent);
    QPainter painter(&box);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(side / SIZE, side / SIZE);
    if (sign.faded)
        painter.setOpacity(DIMMED);
    const bool isLit = sign.tone == SketchSign::Tone::lit;
    if (sign.drafted) { // as on a drawing: dark text on a white halo, blue when it is lit (R-SKT-032 C9)
        const QColor ink = sign.tone == SketchSign::Tone::wrong ? QColor(0xc62828)
                           : isLit                              ? QColor(0x1a5fb4)
                           : sign.measured                      ? QColor(0x5f6670)
                                                                : QColor(0x26292d);
        QPainterPath text;
        const QFontMetricsF metrics(font);
        text.addText(before, (SIZE + metrics.ascent() - metrics.descent()) / 2, font, sign.text);
        painter.strokePath(text, QPen(QColor(Qt::white), 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.fillPath(text, ink);
    } else {
        // On white in every theme, as it lies over the model; what is lit has the colours the other way round.
        const QColor ink = sign.tone == SketchSign::Tone::wrong ? QColor(0xc62828)
                           : isGhost && sign.measured           ? QColor(0x5f6670) // it would only measure (R-SKT-049 C5)
                           : isGhost                            ? QColor(0x1a5fb4)
                           : sign.tone == SketchSign::Tone::quiet ? QColor(0x5f6670)
                           : sign.named                         ? QColor(0x7a2a9c)
                           : sign.measured                      ? QColor(0x5f6670)
                           : isReference                        ? QColor(0x7d3cb5)
                           : isSize                             ? QColor(0x26292d)
                                                                : QColor(0x1a5fb4);
        painter.setPen(QPen(isLit ? QColor(Qt::white) : isSize && sign.tone == SketchSign::Tone::plain && !sign.named ? QColor(0x8a929a) : ink, 1));
        painter.setBrush(isLit ? ink : isGhost && !sign.measured ? QColor(0xeef5ff) : isGhost ? QColor(0xf1f2f4) : QColor(Qt::white));
        if (isGhost) {
            auto dashes = painter.pen();
            dashes.setDashPattern({4, 2});
            painter.setPen(dashes);
        }
        if (isGroup) // a letter in a ring, at the centre of the arc that its size measures
            painter.drawEllipse(QRectF(1, 1, SIZE - 2, SIZE - 2));
        else
            painter.drawRoundedRect(QRectF(0.5, 0.5, units - 1, SIZE - 1), isSize ? 8.5 : 3.5, isSize ? 8.5 : 3.5);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(isLit ? QColor(Qt::white) : ink, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        if (!sign.rule.isEmpty() && !isGroup && !isReference)
            drawRule(painter, sign.rule);
        painter.setFont(font);
        if (isGroup)
            painter.drawText(QRectF(0, 0, SIZE, SIZE), Qt::AlignCenter, sign.text);
        else if (!sign.text.isEmpty())
            painter.drawText(QRectF(before, 0, units - before, SIZE), Qt::AlignLeft | Qt::AlignVCenter, sign.text);
    }
    painter.end();
    auto image = renderImage(box);
    return known = std::move(image);
}

} // namespace

QSizeF sizeOf(const SketchSign &sign, double pixels) {
    const auto image = picture(sign, pixels);
    return {image->width / pixels, image->height / pixels};
}

std::vector<QRectF> addSigns(render::View &view, const std::vector<SketchSign> &signs, double pixels) {
    return placeSigns(view, signs, std::vector<bool>(signs.size(), false), pixels);
}

std::vector<QRectF> placeSigns(render::View &view, const std::vector<SketchSign> &signs, const std::vector<bool> &mayGiveWay, double pixels) {
    std::vector<QRectF> taken, out(signs.size());
    const double size = scaled(SIZE), beside = scaled(BESIDE), gap = scaled(2.0), reach = markRoom::REACH * size;
    QHash<std::pair<int, int>, std::vector<std::size_t>> cells; // as large as a sign, so that only near ones are compared
    const auto inCells = [&](const QRectF &box, const auto &use) {
        for (int x = int(std::floor(box.left() / size)); x <= int(std::floor(box.right() / size)); ++x)
            for (int y = int(std::floor(box.top() / size)); y <= int(std::floor(box.bottom() / size)); ++y)
                use(cells[{x, y}]);
    };
    /** What a box lies over of those that are there already; null when nothing. */
    const auto overlapped = [&](const QRectF &box) {
        const QRectF *over = nullptr;
        inCells(box, [&](const std::vector<std::size_t> &others) {
            for (const auto other : others)
                if (!over && taken[other].intersects(box))
                    over = &taken[other];
        });
        return over;
    };
    std::vector<QRectF> fixed; // the centred ones, which a sign that gives way keeps clear of also before they are placed (R-SKT-046 C4)
    for (const auto &sign : signs)
        if (sign.centred) {
            const auto image = picture(sign, pixels);
            QRectF box(QPointF(), QSizeF(image->width / pixels, size));
            box.moveCenter(sign.at);
            fixed.push_back(box);
        }
    const auto isNear = [&](const QRectF &box, const QPointF &at) {
        const double dx = std::max({box.left() - at.x(), 0.0, at.x() - box.right()}), dy = std::max({box.top() - at.y(), 0.0, at.y() - box.bottom()});
        return std::hypot(dx, dy) <= reach + 1e-9;
    };
    /** A free place beside a sign that gives way, first right and up as for the others, then right and down, left and up, left and down. */
    const auto findPlace = [&](const SketchSign &sign, double width) -> std::optional<QRectF> {
        for (const auto &[right, up] : {std::pair(true, true), {true, false}, {false, true}, {false, false}}) {
            QRectF box(sign.at + QPointF(right ? beside : -beside - width, up ? -beside - size : beside), QSizeF(width, size));
            while (isNear(box, sign.at)) {
                const QRectF *over = overlapped(box);
                for (const auto &other : fixed)
                    if (!over && other.intersects(box))
                        over = &other;
                if (!over)
                    return box;
                if (right)
                    box.moveLeft(over->right() + gap);
                else
                    box.moveRight(over->left() - gap);
            }
        }
        return std::nullopt;
    };
    for (std::size_t i = 0; i < signs.size(); ++i) {
        const auto &sign = signs[i];
        const auto image = picture(sign, pixels);
        const bool givesWay = i < mayGiveWay.size() && mayGiveWay[i];
        QRectF box(sign.at + QPointF(beside, -beside - size), QSizeF(image->width / pixels, size));
        if (sign.centred) {
            box.moveCenter(sign.at);
            if (givesWay && overlapped(box))
                continue;
        } else if (givesWay) {
            const auto place = findPlace(sign, box.width());
            if (!place)
                continue;
            box = *place;
        } else {
            while (const QRectF *over = overlapped(box)) // next to those that are there already
                box.moveLeft(over->right() + gap);
        }
        inCells(box, [&](std::vector<std::size_t> &others) { others.push_back(taken.size()); });
        taken.push_back(box);
        out[i] = box;
        view.labels.push_back({{std::round(box.x() * pixels), std::round(box.y() * pixels)}, image});
    }
    return out;
}
