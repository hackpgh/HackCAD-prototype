#include "render_image.h"

#include "interface_scale.h"
#include "theme.h"

#include <QFontMetricsF>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPalette>

#include <algorithm>

#include <cstdint>
#include <memory>

std::shared_ptr<render::Image> renderImage(const QImage &picture) {
    auto image = std::make_shared<render::Image>();
    image->width = std::uint32_t(picture.width());
    image->height = std::uint32_t(picture.height());
    for (int y = 0; y < picture.height(); ++y)
        image->pixels.insert(image->pixels.end(), picture.constScanLine(y), picture.constScanLine(y) + picture.width() * 4);
    return image;
}

/** The value in a small rounded box, after the icon of a cut when it cuts: a circle with a bar, as a minus. */
QImage valuePicture(const QString &text, bool cuts, double ratio) {
    QFont font = smallFont(QGuiApplication::font());
    const QFontMetricsF metrics(font);
    const double pad = scaled(4.0), icon = cuts ? metrics.height() : 0;
    const QSizeF size(metrics.horizontalAdvance(text) + icon + (cuts ? pad : 0) + 2 * pad, metrics.height() + pad);
    QImage picture((size * ratio).toSize(), QImage::Format_RGBA8888_Premultiplied);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.scale(ratio, ratio);
    painter.setRenderHint(QPainter::Antialiasing);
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
    painter.end();
    return picture;
}
