// Photos of a board beside a ruler as a phone makes them, drawn by the tests: what is on them is found again by its colour, in the pixels
// that the app shows.
#pragma once

#include <QBuffer>
#include <QByteArray>
#include <QColor>
#include <QImage>
#include <QImageWriter>
#include <QPainter>
#include <QPointF>
#include <QRectF>
#include <QTransform>
#include <QtEndian>

#include <algorithm>
#include <cstdlib>

namespace photos {

using namespace Qt::StringLiterals;

inline const QColor RULER_START(255, 0, 0), RULER_END(0, 0, 255), CORNER(255, 0, 255), HOLE(0, 255, 255), PORT(255, 255, 0);

constexpr double PIXELS = 10; ///< For one mm, in a photo that is not enlarged.
const QRectF BOARD(300, 200, 986, 600);                    ///< 98.6 × 60 mm.
const QRectF USB(700, 770, 90, 60);                        ///< 9 mm wide, on the front edge, 40 mm from the left.
constexpr double RULER = 1000;                             ///< 100 mm.

/** A board with a dot on each corner, four holes 4 mm from the edges and 3.2 mm wide, a port and a ruler with its marks at 0 and 100 mm. */
inline QImage board(double times = 1) {
    QImage photo(int(1600 * times), int(1200 * times), QImage::Format_RGB32);
    photo.fill(QColor(150, 150, 150));
    QPainter painter(&photo);
    painter.scale(times, times);
    painter.setPen(Qt::NoPen);
    painter.fillRect(BOARD, QColor(0, 70, 30));
    painter.fillRect(USB, PORT);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto dot = [&painter](const QPointF &at, double diameter, const QColor &colour) {
        painter.setBrush(colour);
        painter.drawEllipse(at, diameter / 2, diameter / 2);
    };
    for (const auto &corner : {BOARD.topLeft(), BOARD.topRight(), BOARD.bottomLeft(), BOARD.bottomRight()})
        dot(corner, 16, CORNER);
    const auto inner = BOARD.adjusted(40, 40, -40, -40);
    for (const auto &hole : {inner.topLeft(), inner.topRight(), inner.bottomLeft(), inner.bottomRight()})
        dot(hole, 32, HOLE);
    painter.fillRect(QRectF(150, 950, 1100, 150), QColor(235, 235, 235));
    dot({200, 1000}, 12, RULER_START);
    dot({200 + RULER, 1000}, 12, RULER_END);
    return photo;
}

/** The box around what has a colour, within a part of a photo; empty when there is none. A JPEG changes the colours a little. */
inline QRectF boxOf(const QImage &photo, const QColor &colour, const QRect &within) {
    int left = photo.width(), top = photo.height(), right = -1, bottom = -1;
    const auto area = within.intersected(photo.rect());
    for (int y = area.top(); y <= area.bottom(); ++y)
        for (int x = area.left(); x <= area.right(); ++x) {
            const auto point = photo.pixelColor(x, y);
            if (std::abs(point.red() - colour.red()) > 70 || std::abs(point.green() - colour.green()) > 70 || std::abs(point.blue() - colour.blue()) > 70)
                continue;
            left = std::min(left, x);
            right = std::max(right, x);
            top = std::min(top, y);
            bottom = std::max(bottom, y);
        }
    return right < 0 ? QRectF() : QRectF(left, top, right - left + 1, bottom - top + 1);
}
inline QRectF boxOf(const QImage &photo, const QColor &colour) { return boxOf(photo, colour, photo.rect()); }

/** One of the four quarters of a photo, as the corners and the holes are: 0 and 1 at the top, 2 and 3 below. */
inline QRect quarter(const QImage &photo, int which) {
    const int width = photo.width() / 2, height = photo.height() / 2;
    return {which % 2 * width, which / 2 * height, width, height};
}

inline QByteArray encoded(const QImage &image, const char *kind) {
    QByteArray bytes;
    QBuffer buffer(&bytes);
    QImageWriter writer(&buffer, kind);
    writer.setQuality(95);
    writer.write(image);
    return bytes;
}

inline const QByteArray CAMERA = "Spyphone 9000", WORDS = "Kitchen of the owner";

/** The segment in which a camera writes its name, which way up it was held, and the place: 40°26'46" north. */
inline QByteArray exif(char orientation) {
    const auto two = [](int value) { return QByteArray(1, char(value >> 8)) + char(value); };
    const auto four = [&two](int value) { return two(value >> 16) + two(value & 0xFFFF); };
    const auto entry = [&](int tag, int type, int count, const QByteArray &value) { return two(tag) + two(type) + four(count) + value; };
    const int words = 8 + 2 + 3 * 12 + 4; // after the first list
    const auto camera = CAMERA + '\0';
    const int place = words + int(camera.size());
    const int degrees = place + 2 + 2 * 12 + 4;
    QByteArray tiff = "MM" + two(42) + four(8) + two(3) + entry(0x010F, 2, int(camera.size()), four(words)) +
                      entry(0x0112, 3, 1, two(orientation) + two(0)) + entry(0x8825, 4, 1, four(place)) + four(0) + camera;
    tiff += two(2) + entry(1, 2, 2, QByteArray("N\0\0\0", 4)) + entry(2, 5, 3, four(degrees)) + four(0);
    tiff += four(40) + four(1) + four(26) + four(1) + four(46) + four(1);
    const auto body = QByteArray("Exif\0\0", 6) + tiff;
    return "\xFF\xE1" + two(int(body.size()) + 2) + body;
}

/** A photo as a phone saves it: with the camera, the place and a remark, and lying on its side with a mark that says so. */
inline QByteArray fromPhone(const QImage &upright, bool isSideways = true) {
    const auto lying = isSideways ? upright.transformed(QTransform().rotate(-90)) : upright;
    auto jpeg = encoded(lying, "jpeg");
    const QByteArray remark = QByteArray("\xFF\xFE\x00", 3) + char(WORDS.size() + 2) + WORDS;
    jpeg.insert(2, exif(isSideways ? 6 : 1) + remark);
    return jpeg;
}

/** The kinds of the segments before the picture of a JPEG, and -1 where it is none. */
inline QList<int> segmentsOf(const QByteArray &jpeg) {
    QList<int> kinds;
    for (qsizetype at = 2; at + 4 <= jpeg.size();) {
        if (uchar(jpeg[at]) != 0xFF)
            return {-1};
        const int kind = uchar(jpeg[at + 1]);
        kinds.append(kind);
        if (kind == 0xDA)
            return kinds;
        at += 2 + uchar(jpeg[at + 2]) * 256 + uchar(jpeg[at + 3]);
    }
    return {-1};
}

/** The same JPEG with another size in its head. */
inline QByteArray withSize(QByteArray jpeg, quint16 width, quint16 height) {
    for (qsizetype at = 2; at + 9 < jpeg.size();) {
        if (uchar(jpeg[at + 1]) == 0xC0) {
            qToBigEndian(height, jpeg.data() + at + 5);
            qToBigEndian(width, jpeg.data() + at + 7);
            break;
        }
        at += 2 + uchar(jpeg[at + 2]) * 256 + uchar(jpeg[at + 3]);
    }
    return jpeg;
}

} // namespace photos
