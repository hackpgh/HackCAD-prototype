#include "shape_picture.h"

#include "interface_scale.h"
#include "sketch_geometry.h"
#include "theme.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QPointF>
#include <QPolygonF>
#include <QRectF>

#include <algorithm>
#include <utility>
#include <vector>

QPixmap shapePicture(const QJsonArray &entities, bool isReference, const QSize &size, double margin, const QPalette &palette, double ratio) {
    const auto colours = viewColours(palette);
    QPixmap picture(size * ratio);
    picture.setDevicePixelRatio(ratio);
    picture.fill(colours.background);
    std::vector<std::pair<QPolygonF, bool>> lines;
    QRectF box;
    for (const auto &value : entities) {
        const auto entity = value.toObject();
        QPolygonF line;
        for (const auto &point : outlineOf(entity))
            line << QPointF(point.x, -point.y); // up is up
        if (line.size() < 2)
            continue;
        box = box.isNull() ? line.boundingRect() : box.united(line.boundingRect());
        lines.emplace_back(line, entity[QLatin1String("construction")].toBool());
    }
    if (lines.empty())
        return picture;
    const double scale = std::min((size.width() - 2 * margin) / std::max(box.width(), 1e-6), (size.height() - 2 * margin) / std::max(box.height(), 1e-6));
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(size.width() / 2.0, size.height() / 2.0);
    painter.scale(scale, scale);
    painter.translate(-box.center());
    for (const auto &[line, isConstruction] : lines) {
        QPen pen(isReference ? colours.overlay : colours.sketchFree, scaled(isConstruction && !isReference ? 1.0 : 2.0));
        pen.setCosmetic(true);
        if (isReference || isConstruction)
            pen.setDashPattern({4, 3});
        painter.setPen(pen);
        painter.drawPolyline(line);
    }
    return picture;
}
