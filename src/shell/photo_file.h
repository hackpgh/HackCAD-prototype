/**
 * @file
 * Photos that people open to measure on (R-ELEC-039 C1). They come from phones and from strangers, so a file is read with limits and never as
 * what its name says, and what comes out is a picture without anything that the camera wrote beside it.
 */
#pragma once

#include <QByteArray>
#include <QImage>
#include <QSize>
#include <QString>

#include <atomic>

namespace photo_file {

constexpr qint64 LARGEST_FILE = 100'000'000; ///< Bytes; the photo of a phone has 2 to 30 million.
constexpr qint64 MOST_PIXELS = 64'000'000;   ///< In the file, as its head says.
constexpr int LONGEST_EDGE = 2400;           ///< Of the picture that is kept in memory: a board of 100 mm has more than 20 pixels for each mm.
constexpr int SHORTEST_EDGE = 50;

/** An opened photo, or why there is none. */
struct Photo {
    QImage image;     ///< Upright, in sRGB, its longest edge at most LONGEST_EDGE, without texts or a colour profile.
    QByteArray kept;  ///< The same picture as a project keeps it, as a JPEG in Base64, or PNG where Qt has no JPEG: without place, date, device or the name of the file.
    QString problem;  ///< In words; empty when the picture is there.
};

/** Opens a file. Made for a thread beside the window: it stops early when `isCancelled` says so, and its result means nothing then. */
Photo read(const QString &path, const std::atomic<bool> &isCancelled);

/** Opens what a file or a project holds, with the same limits. */
Photo decoded(const QByteArray &bytes, const std::atomic<bool> &isCancelled);

/** What the dialog for choosing a file shows, as HEIC is read only where the system does it. */
QString endings();

/** Whether a picture of this size may be decoded; the reason when not. */
QString refusalFor(const QSize &size);

} // namespace photo_file
