#include "turn_picture.h"

#include "cam_job.h"

#include <QCoreApplication>
#include <QFontMetricsF>
#include <QJsonArray>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QRectF>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <span>
#include <vector>

using namespace Qt::StringLiterals;

// trace: R-CAM-018.C1
std::optional<TurnPicture> TurnPicture::from(const QJsonObject &turn) {
    const auto drawn = turn["picture"_L1].toObject();
    if (drawn.isEmpty())
        return {};
    const auto axis = drawn["axis"_L1].toObject();
    TurnPicture picture{.kind = turn["kind"_L1].toString(), .sentence = turn["sentence"_L1].toString(), .low = vectorOf(drawn["low"_L1]), .high = vectorOf(drawn["high"_L1]),
                        .axisFrom = vectorOf(axis["from"_L1]), .axisTo = vectorOf(axis["to"_L1]), .marks = {}, .pins = {}};
    const auto marks = drawn["marks"_L1].toArray(), pins = turn["pins"_L1].toArray();
    for (const auto &mark : marks)
        picture.marks << Mark{.edge = mark["edge"_L1].toString(), .from = vectorOf(mark["from"_L1]), .to = vectorOf(mark["to"_L1])};
    for (const auto &pin : pins)
        picture.pins << Pin{.at = vectorOf(pin["at"_L1]), .diameter = pin["diameter"_L1].toDouble()};
    return picture;
}

/** Over, the watched edge rises first and goes over the top; half round, the blank stays on the table. */
render::Vec3 TurnPicture::turned(const render::Vec3 &point, double degrees) const {
    const double angle = degrees * std::numbers::pi / 180, c = std::cos(angle), s = std::sin(angle);
    const auto middle = (low + high) * 0.5, from = point - middle;
    if (kind == "over_x"_L1) // the front edge up and to the back
        return middle + render::Vec3{from.x, from.y * c + from.z * s, from.z * c - from.y * s};
    if (kind == "over_y"_L1) // the left edge up and to the right
        return middle + render::Vec3{from.x * c + from.z * s, from.y, from.z * c - from.x * s};
    if (kind == "half"_L1)
        return middle + render::Vec3{from.x * c - from.y * s, from.x * s + from.y * c, from.z};
    return point;
}

std::array<render::Vec3, 8> TurnPicture::corners(double degrees) const {
    std::array<render::Vec3, 8> all;
    for (unsigned i = 0; i < all.size(); ++i)
        all[i] = turned({i & 1U ? high.x : low.x, i & 2U ? high.y : low.y, i & 4U ? high.z : low.z}, degrees);
    return all;
}

QString TurnPicture::nameOf(const Mark &mark) {
    return mark.edge == "left"_L1 ? QCoreApplication::translate("TurnPicture", "Left edge") : QCoreApplication::translate("TurnPicture", "Front edge");
}

// trace: R-CAM-018.C3
void drawTurn(QPainter &painter, const QRectF &where, const TurnPicture &picture, double degrees) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    const auto ink = painter.pen().color();
    const double thin = QFontMetricsF(painter.font(), painter.device()).height() / 16;
    const render::Size size{where.width(), where.height()};
    render::Camera camera;
    camera.perspective = false;
    const auto from = render::direction(render::StandardView::isometric);
    camera.azimuth = from.azimuth;
    camera.elevation = from.elevation;
    std::vector<render::Vec3> reach; // the same for every still, so that they have one scale
    for (const double step : {0.0, 45.0, 90.0, 135.0})
        for (const auto &corner : picture.corners(step))
            reach.push_back(corner);
    camera.fit(std::span<const render::Vec3>(reach), size);
    camera.height *= 1.15; // room for the words
    const auto seen = [&](const render::Vec3 &point) {
        const auto at = camera.project(point, size).at;
        return where.topLeft() + QPointF(at.x, at.y);
    };
    const auto corners = picture.corners(degrees);
    auto pale = ink;
    pale.setAlphaF(0.12F);
    painter.setPen(QPen(ink, thin));
    painter.setBrush(pale);
    for (const auto &side : {std::array{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}}) { // from outside, counter-clockwise
        if (dot(cross(corners[side[1]] - corners[side[0]], corners[side[2]] - corners[side[1]]), camera.back()) <= 0)
            continue;
        QPolygonF shape;
        for (const int corner : side)
            shape << seen(corners[corner]);
        painter.drawPolygon(shape);
    }
    const auto middle = seen((picture.low + picture.high) * 0.5);
    painter.setPen(QPen(ink, thin, Qt::DashDotLine));
    painter.drawLine(seen(picture.axisFrom), seen(picture.axisTo));
    const QFontMetricsF metrics(painter.font(), painter.device());
    for (const auto &mark : picture.marks) {
        const auto start = seen(picture.turned(mark.from, degrees)), end = seen(picture.turned(mark.to, degrees));
        painter.setPen(QPen(ink, 4 * thin, Qt::SolidLine, Qt::FlatCap));
        painter.drawLine(start, end);
        const auto name = TurnPicture::nameOf(mark);
        const auto at = (start + end) / 2;
        QRectF box(QPointF(), QSizeF(metrics.horizontalAdvance(name) + 2, metrics.height()));
        // Beside the line, on the side away from the blank.
        box.moveCenter({at.x() + (at.x() < middle.x() ? -1 : 1) * box.width() * 0.62, at.y() + (at.y() < middle.y() ? -1 : 1) * box.height() * 0.8});
        box.moveLeft(std::max(where.left(), std::min(box.left(), where.right() - box.width())));
        box.moveTop(std::max(where.top(), std::min(box.top(), where.bottom() - box.height())));
        painter.setPen(ink);
        painter.drawText(box, Qt::AlignCenter, name);
    }
    painter.restore();
}
