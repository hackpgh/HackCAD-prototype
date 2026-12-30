#include "render_image.h"

#include "interface_scale.h"
#include "theme.h"

#include <QColor>
#include <QFont>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPalette>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

std::shared_ptr<render::Image> renderImage(const QImage &picture) {
    auto image = std::make_shared<render::Image>();
    image->width = std::uint32_t(picture.width());
    image->height = std::uint32_t(picture.height());
    for (int y = 0; y < picture.height(); ++y)
        image->pixels.insert(image->pixels.end(), picture.constScanLine(y), picture.constScanLine(y) + picture.width() * 4);
    return image;
}

QImage qtImage(const render::Image &image) {
    return QImage(image.pixels.data(), int(image.width), int(image.height), int(image.width * 4), QImage::Format_RGBX8888).copy();
}

std::vector<render::Vec3> cornersOf(const render::Bounds &box) {
    std::vector<render::Vec3> points;
    for (const int corner : {0, 1, 2, 3, 4, 5, 6, 7})
        points.push_back({corner & 1 ? box.high.x : box.low.x, corner & 2 ? box.high.y : box.low.y, corner & 4 ? box.high.z : box.low.z});
    return points;
}

QImage paintedPicture(const QSizeF &size, double ratio, const std::function<void(QPainter &)> &paint) {
    QImage picture((size * ratio).toSize(), QImage::Format_RGBA8888_Premultiplied);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.scale(ratio, ratio);
    painter.setRenderHint(QPainter::Antialiasing);
    paint(painter);
    painter.end();
    return picture;
}

/** The value in a small rounded box, after the icon of a cut when it cuts: a circle with a bar, as a minus. */
QImage valuePicture(const QString &text, bool cuts, double ratio) {
    QFont font = smallFont(QGuiApplication::font());
    const QFontMetricsF metrics(font);
    const double pad = scaled(4.0), icon = cuts ? metrics.height() : 0;
    const QSizeF size(metrics.horizontalAdvance(text) + icon + (cuts ? pad : 0) + 2 * pad, metrics.height() + pad);
    return paintedPicture(size, ratio, [&](QPainter &painter) {
        const auto palette = QGuiApplication::palette();
        painter.setPen(QPen(palette.mid().color(), 1));
        painter.setBrush(palette.base().color());
        painter.drawRoundedRect(QRectF(QPointF(0.5, 0.5), size - QSizeF(1, 1)), pad, pad);
        double x = pad;
        if (cuts) {
            const QRectF disc(x, pad / 2 + icon * 0.15, icon * 0.7, icon * 0.7);
            painter.setBrush(QColor(0xd32f2f));
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(disc);
            painter.setPen(QPen(Qt::white, std::max(1.5, icon / 9)));
            painter.drawLine(QPointF(disc.left() + disc.width() * 0.25, disc.center().y()), QPointF(disc.right() - disc.width() * 0.25, disc.center().y()));
            x += icon * 0.7 + pad;
        }
        painter.setFont(font);
        painter.setPen(palette.text().color());
        painter.drawText(QRectF(x, 0, size.width() - x, size.height()), Qt::AlignVCenter | Qt::AlignLeft, text);
    });
}

QImage wordPicture(const QString &text, double size, const QColor &ink) {
    auto font = QGuiApplication::font();
    font.setPixelSize(std::max(1, qRound(size)));
    font.setBold(true);
    const QFontMetricsF metrics(font);
    const auto tight = metrics.tightBoundingRect(text);
    QImage picture(int(std::ceil(tight.width())) + 2, int(std::ceil(tight.height())) + 2, QImage::Format_RGBA8888_Premultiplied);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.setFont(font);
    painter.setPen(ink);
    painter.drawText(QPointF(1, 1) - tight.topLeft(), text);
    painter.end();
    return picture;
}
