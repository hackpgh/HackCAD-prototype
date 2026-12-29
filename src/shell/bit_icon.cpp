#include "bit_icon.h"

#include "interface_scale.h"

#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

using namespace Qt::StringLiterals;

namespace {

constexpr int SIZE = 16;
constexpr double TOP = 7, TIP = 15; ///< Where the cutting part begins and ends.

/** The outline of the part that cuts, in a square of 16. */
QPainterPath cutterOf(const QString &type) {
    QPainterPath path;
    if (type == "surfacing"_L1) {
        path.addRect(1, 10, 14, 5);
        return path;
    }
    const bool isCone = type == "v_bit"_L1 || type == "countersink"_L1;
    const double half = isCone ? 6 : 3;
    path.moveTo(8 - half, TOP);
    if (isCone) {
        path.lineTo(8 - half, TOP + 2);
        path.lineTo(type == "v_bit"_L1 ? 8 : 6.5, TIP);
        path.lineTo(type == "v_bit"_L1 ? 8 : 9.5, TIP);
        path.lineTo(8 + half, TOP + 2);
    } else if (type == "ball"_L1) {
        path.lineTo(8 - half, TIP - half);
        path.arcTo(8 - half, TIP - 2 * half, 2 * half, 2 * half, 180, 180);
    } else if (type == "bull_nose"_L1) {
        path.lineTo(8 - half, TIP - 1.5);
        path.quadTo(8 - half, TIP, 8 - half + 1.5, TIP);
        path.lineTo(8 + half - 1.5, TIP);
        path.quadTo(8 + half, TIP, 8 + half, TIP - 1.5);
    } else if (type == "tapered_ball"_L1) {
        path.lineTo(7, TIP - 1);
        path.quadTo(8, TIP + 1, 9, TIP - 1);
    } else if (type == "drill"_L1) {
        path.lineTo(8 - half, TIP - 2);
        path.lineTo(8, TIP);
        path.lineTo(8 + half, TIP - 2);
    } else {
        path.lineTo(8 - half, TIP);
        path.lineTo(8 + half, TIP);
    }
    path.lineTo(8 + half, TOP);
    path.closeSubpath();
    return path;
}

} // namespace

QIcon bitIcon(const QString &type, const QPalette &palette) {
    const int side = scaled(SIZE);
    const double ratio = qGuiApp->devicePixelRatio();
    QPixmap picture(QSize(side, side) * ratio);
    picture.setDevicePixelRatio(ratio);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(side / double(SIZE), side / double(SIZE));
    painter.setPen(QPen(palette.color(QPalette::Text), 1));
    painter.setBrush(palette.color(QPalette::Mid));
    painter.drawRect(QRectF(6.5, 1, 3, TOP - 1));
    painter.setBrush(palette.color(QPalette::Midlight));
    const auto cutter = cutterOf(type);
    painter.drawPath(cutter);
    if (type == "tap"_L1)
        for (const double y : {8.5, 10.5, 12.5})
            painter.drawLine(QPointF(5, y + 1), QPointF(11, y));
    return QIcon(picture);
}
