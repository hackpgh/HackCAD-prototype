/**
 * @file
 * Pictures of the window after a step, and how they are compared with the accepted ones (R-APP-907 C1, C3).
 */
#pragma once

#include <QImage>
#include <QJsonObject>
#include <QString>

class StartWindow;

/** How every picture is taken: the size of the window and when two pixels count as different. */
namespace picture {
constexpr int width = 1440, height = 900;
/** A pixel differs when a channel differs by more than this, of 255. */
constexpr int channelTolerance = 8;
/** A picture differs when more than this many of each 1000 pixels differ: 0.1%. */
constexpr int differingPerMille = 1;
/** The side of the squares in which differences are also counted, at every half of it. */
constexpr int square = 32;
/** A picture also differs when more than this many pixels of one square differ: a small change in one place, such as a moved button. */
constexpr int differingInSquare = 64;
} // namespace picture

/** What a comparison found. */
struct Comparison {
    bool same = false;
    qint64 differing = 0; ///< Pixels that differ by more than the tolerance.
    qint64 pixels = 0;
    int densest = 0;      ///< The most of them in one square.
    QString reason;       ///< Why they are not the same; empty when they are.
    QImage difference;    ///< The baseline faded, with the pixels that differ in red; null when the sizes differ.
};

/** Compares a new picture with an accepted one. */
Comparison compare(const QImage &now, const QImage &baseline);

/** Makes every picture the same way: light theme, no animations, a text cursor that does not blink. Call once per program. */
void prepareForPictures();

/**
 * Shows the window at 1440 × 900 and takes its picture once it no longer changes, with the 3D view as the renderer drew it
 * (R-APP-907 C1). Null when the window could not be shown.
 */
QImage takeWindowPicture(StartWindow &window);

/** What the picture depends on beyond the code: compared only when the baseline's is the same. */
QJsonObject pictureSetup(StartWindow &window);

/** The name of this operating system as baselines use it: `macos`, `linux` or `windows`. */
QString operatingSystem();
