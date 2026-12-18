#include "render_image.h"

#include <QImage>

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
