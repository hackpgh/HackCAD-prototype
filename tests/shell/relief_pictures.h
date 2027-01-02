// Depth pictures as somebody draws them for a relief: bright is high.
#pragma once

#include "photos.h"

#include <QImage>

#include <algorithm>
#include <cmath>

namespace relief_pictures {

/** A dome on a dark ground, with all the levels of 16 bits or with those of 8. */
inline QImage dome(int width, int height, bool isFine = true) {
    QImage picture(width, height, isFine ? QImage::Format_Grayscale16 : QImage::Format_Grayscale8);
    const double radius = std::min(width, height) * 0.45;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const double off = std::hypot(x - (width - 1) / 2.0, y - (height - 1) / 2.0) / radius;
            const double high = off < 1 ? std::sqrt(1 - off * off) : 0;
            if (isFine)
                reinterpret_cast<quint16 *>(picture.scanLine(y))[x] = quint16(std::lround(high * 65535));
            else
                picture.scanLine(y)[x] = uchar(std::lround(high * 255));
        }
    return picture;
}

inline QByteArray png(const QImage &picture) { return photos::encoded(picture, "png"); }

} // namespace relief_pictures
