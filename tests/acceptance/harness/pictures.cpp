#include "pictures.h"

#include "start_window.h"
#include "theme.h"
#include "viewport.h"

#include <QApplication>
#include <QFontInfo>
#include <QPainter>
#include <QStyleHints>
#include <QSysInfo>
#include <QtTest>

#include <algorithm>
#include <cstdlib>

using Qt::StringLiterals::operator""_s;

namespace {
constexpr QRgb differs = qRgb(230, 0, 0);
}

Comparison compare(const QImage &now, const QImage &baseline) {
    Comparison result;
    if (now.size() != baseline.size()) {
        result.reason = u"the picture is %1 × %2 pixels, the baseline %3 × %4"_s.arg(now.width()).arg(now.height())
                            .arg(baseline.width()).arg(baseline.height());
        return result;
    }
    const auto a = now.convertToFormat(QImage::Format_ARGB32), b = baseline.convertToFormat(QImage::Format_ARGB32);
    result.pixels = qint64(a.width()) * a.height();
    result.difference = QImage(a.size(), QImage::Format_ARGB32);
    for (int y = 0; y < a.height(); ++y) {
        const auto *one = reinterpret_cast<const QRgb *>(a.constScanLine(y));
        const auto *other = reinterpret_cast<const QRgb *>(b.constScanLine(y));
        auto *out = reinterpret_cast<QRgb *>(result.difference.scanLine(y));
        for (int x = 0; x < a.width(); ++x) {
            const auto p = one[x], q = other[x];
            const int most = std::max({std::abs(qRed(p) - qRed(q)), std::abs(qGreen(p) - qGreen(q)), std::abs(qBlue(p) - qBlue(q)),
                                       std::abs(qAlpha(p) - qAlpha(q))});
            if (most > picture::channelTolerance) {
                ++result.differing;
                out[x] = differs;
            } else { // the baseline, faded, so that the red stands out and the place can still be recognised
                const auto grey = qGray(q);
                out[x] = qRgb(255 - (255 - grey) / 4, 255 - (255 - grey) / 4, 255 - (255 - grey) / 4);
            }
        }
    }
    // Counted in squares of half the size first, then in each square of four of them.
    constexpr int half = picture::square / 2;
    const int columns = (a.width() + half - 1) / half, rows = (a.height() + half - 1) / half;
    QList<int> counts(qsizetype(columns) * rows);
    for (int y = 0; y < a.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(result.difference.constScanLine(y));
        for (int x = 0; x < a.width(); ++x)
            counts[(y / half) * columns + x / half] += line[x] == differs;
    }
    QPoint densest;
    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column) {
            const auto at = [&](int c, int r) { return c < columns && r < rows ? counts[r * columns + c] : 0; };
            if (const int sum = at(column, row) + at(column + 1, row) + at(column, row + 1) + at(column + 1, row + 1); sum > result.densest) {
                result.densest = sum;
                densest = {column * half, row * half};
            }
        }

    const auto percent = 100.0 * double(result.differing) / double(result.pixels);
    if (result.differing * 1000 > result.pixels * picture::differingPerMille)
        result.reason = u"%1 of %2 pixels differ by more than %3 of 255 (%4%), more than 0.1%"_s.arg(result.differing).arg(result.pixels)
                            .arg(picture::channelTolerance).arg(percent, 0, 'f', 3);
    else if (result.densest > picture::differingInSquare)
        result.reason = u"%1 pixels differ by more than %2 of 255 in the %3 × %3 square at %4, %5, more than %6"_s.arg(result.densest)
                            .arg(picture::channelTolerance).arg(picture::square).arg(densest.x()).arg(densest.y()).arg(picture::differingInSquare);
    result.same = result.reason.isEmpty();
    return result;
}

void prepareForPictures() {
    useTheme(Theme::Light);
    for (const auto effect : {Qt::UI_AnimateMenu, Qt::UI_FadeMenu, Qt::UI_AnimateCombo, Qt::UI_AnimateTooltip, Qt::UI_FadeTooltip,
                              Qt::UI_AnimateToolBox})
        QApplication::setEffectEnabled(effect, false);
    QGuiApplication::styleHints()->setCursorFlashTime(0); // the cursor stays, instead of being there in one picture and not the next
}

namespace {

QImage grabOnce(StartWindow &window) {
    auto image = window.grab().toImage().convertToFormat(QImage::Format_RGB32);
    auto &view = window.viewport();
    // In a window of the system the view draws on a surface of its own, which a grab does not see (A-REND-1).
    if (view.isVisible() && view.drawsIntoWindow()) {
        QPainter painter(&image);
        painter.drawImage(QRect(view.mapTo(&window, QPoint()), view.size()), view.capture());
    }
    image.setDevicePixelRatio(1);
    return image;
}

} // namespace

QImage takeWindowPicture(StartWindow &window) {
    window.resize(picture::width, picture::height);
    window.show();
    if (!QTest::qWaitForWindowExposed(&window))
        return {};
    // Whatever still moves, such as the view turning to a project that just opened, comes to rest first.
    (void)QTest::qWaitFor([&] { return !window.viewport().isMoving(); }, 5000); // a view that keeps turning is in the picture as it is
    auto last = grabOnce(window);
    for (int round = 0; round < 40; ++round) {
        QTest::qWait(25);
        auto next = grabOnce(window);
        if (next == last)
            return next;
        last = std::move(next);
    }
    return last;
}

QString operatingSystem() {
#if defined(Q_OS_MACOS)
    return u"macos"_s;
#elif defined(Q_OS_WIN)
    return u"windows"_s;
#else
    return u"linux"_s;
#endif
}

QJsonObject pictureSetup(StartWindow &window) {
    QString graphics = u"none"_s;
    if (const auto *device = window.viewport().renderer().device())
        graphics = QString::fromStdString(device->name) + (device->software ? u" (processor)"_s : QString());
    const QFontInfo font(QApplication::font());
    return {{u"os"_s, operatingSystem()},
            {u"qt"_s, QString::fromLatin1(qVersion())},
            {u"graphics"_s, graphics},
            {u"font"_s, u"%1 %2 px"_s.arg(font.family()).arg(font.pixelSize())}};
}
