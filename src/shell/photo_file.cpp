#include "photo_file.h"

#include "photo_system.h"

#include <QBuffer>
#include <QColorSpace>
#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QImageReader>
#include <QImageWriter>
#include <QPainter>
#include <QPixelFormat>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>

using namespace Qt::StringLiterals;

namespace {

constexpr int JPEG_QUALITY = 88;
constexpr qint64 PIECE = 1'000'000;
constexpr std::chrono::seconds LONGEST_WAIT{30}; ///< A usual photo takes less than one.

QString words(const char *text) { return QCoreApplication::translate("PhotoFile", text); }
QString damaged() { return words(QT_TRANSLATE_NOOP("PhotoFile", "The photo is damaged or not complete.")); }

/**
 * Gives a reader its bytes in small pieces until somebody cancels or it takes too long, as a small file can be made to keep a reader busy
 * for very long. It also tells whether the reader wanted more than there is: Qt draws a cut off JPEG with a grey rest and calls it good.
 */
class Pieces : public QIODevice {
public:
    Pieces(const QByteArray &bytes, const std::atomic<bool> &isCancelled) : m_bytes(bytes), m_isCancelled(isCancelled), m_until(LONGEST_WAIT) {
        open(QIODevice::ReadOnly | QIODevice::Unbuffered);
    }
    bool isSequential() const override { return false; }
    qint64 size() const override { return m_bytes.size(); }
    bool seek(qint64 to) override {
        m_at = to;
        return QIODevice::seek(to);
    }
    bool isStopped() const { return m_isStopped; }
    bool isShort() const { return m_isShort; }
    void startAgain() { m_isShort = false; }

protected:
    qint64 readData(char *to, qint64 most) override {
        m_isStopped = m_isStopped || m_isCancelled.load() || m_until.hasExpired();
        if (m_isStopped)
            return -1;
        const qint64 given = std::clamp<qint64>(m_bytes.size() - m_at, 0, most);
        m_isShort = m_isShort || (given == 0 && most > 0);
        std::memcpy(to, m_bytes.constData() + m_at, size_t(given));
        m_at += given;
        return given;
    }
    qint64 writeData(const char * /*from*/, qint64 /*most*/) override { return -1; }

private:
    const QByteArray &m_bytes;
    const std::atomic<bool> &m_isCancelled;
    QDeadlineTimer m_until;
    qint64 m_at = 0;
    bool m_isStopped = false, m_isShort = false;
};

/** The kind of picture by its first bytes, as a name can say anything; empty for one that is not opened. */
QByteArray kindOf(const QByteArray &bytes) {
    if (bytes.startsWith("\xFF\xD8\xFF"))
        return "jpeg";
    if (bytes.startsWith("\x89PNG\r\n\x1A\n"))
        return "png";
    if (bytes.size() > 12 && bytes.sliced(4, 4) == "ftyp")
        for (const char *brand : {"heic", "heix", "heim", "heis", "hevc", "hevx", "mif1", "msf1"})
            if (bytes.sliced(8, 4) == brand)
                return "heic";
    return {};
}

/** How a kind is called; the same in all languages. */
QString nameOf(const QByteArray &kind) { return QString::fromLatin1(kind).toUpper(); }

bool opens(const QByteArray &kind) { return QImageReader::supportedImageFormats().contains(kind) || photo_system::reads(kind); }

QImage readWithQt(const QByteArray &bytes, const QByteArray &kind, const std::atomic<bool> &isCancelled, QString &problem) {
    Pieces pieces(bytes, isCancelled);
    QImageReader reader(&pieces, kind);
    reader.setAutoDetectImageFormat(false);
    reader.setAutoTransform(true); // upright, as the camera marked it
    const auto size = reader.size(); // from the head, before anything is decoded
    if (!size.isValid()) {
        problem = damaged();
        return {};
    }
    problem = photo_file::refusalFor(size);
    const qint64 bits = qint64(size.width()) * size.height() * QImage::toPixelFormat(reader.imageFormat()).bitsPerPixel();
    if (problem.isEmpty() && bits / 8 > qint64(QImageReader::allocationLimit()) * 1024 * 1024) // 16 bits for each colour
        problem = words(QT_TRANSLATE_NOOP("PhotoFile", "The photo needs too much memory. Save it as a JPEG file and open that."));
    if (!problem.isEmpty())
        return {};
    if (std::max(size.width(), size.height()) > photo_file::LONGEST_EDGE)
        reader.setScaledSize(size.scaled(photo_file::LONGEST_EDGE, photo_file::LONGEST_EDGE, Qt::KeepAspectRatio));
    pieces.startAgain();
    auto image = reader.read();
    if (pieces.isStopped())
        problem = words(QT_TRANSLATE_NOOP("PhotoFile", "The photo takes too long to open."));
    else if (image.isNull() || pieces.isShort())
        problem = damaged();
    return problem.isEmpty() ? image : QImage();
}

/** A number of `size` bytes, the highest first; 0 behind the end. */
quint64 numberAt(const QByteArray &bytes, qint64 at, int size) {
    quint64 number = 0;
    for (int i = 0; i < size && at + size <= bytes.size(); ++i)
        number = number << 8 | uchar(bytes[at + i]);
    return number;
}

/** Whether a JPEG has its end mark: the lists are skipped by their length, as one can hold a small JPEG, and the points are searched for marks. */
bool isWholeJpeg(const QByteArray &bytes) {
    bool isInPoints = false;
    for (qint64 at = 2; at + 1 < bytes.size();) {
        const int mark = uchar(bytes[at + 1]);
        if (uchar(bytes[at]) != 0xFF || mark == 0xFF) { // a point, or filling before a mark
            at = isInPoints ? bytes.indexOf('\xFF', at + 1) : at + 1;
            if (at < 0)
                return false;
        } else if (mark == 0xD9) {
            return true;
        } else if (mark == 0 || (mark >= 0xD0 && mark <= 0xD7)) { // within the points
            at += 2;
        } else {
            isInPoints = isInPoints || mark == 0xDA;
            at += 2 + std::max<qint64>(2, qint64(numberAt(bytes, at + 2, 2)));
        }
    }
    return false;
}

/** Whether the lists and the points of a HEIC picture are there in full; what some phones write behind them does not matter. */
bool isWholeHeic(const QByteArray &bytes) {
    for (qint64 at = 0; at + 8 <= bytes.size();) {
        const auto kind = bytes.sliced(at + 4, 4);
        const auto shortSize = numberAt(bytes, at, 4);
        const auto size = shortSize == 1 ? numberAt(bytes, at + 8, 8) : shortSize;
        if (size < 8) // 0 goes to the end of the file, and the rest is no list
            break;
        if (size > quint64(bytes.size() - at))
            return kind != "meta" && kind != "mdat";
        at += qint64(size);
    }
    return true;
}

/** The system opens a cut off photo and draws a grey rest, without a word, so the end is looked for first. */
QImage readWithSystem(const QByteArray &bytes, const QByteArray &kind, QString &problem) {
    if (kind == "jpeg" ? isWholeJpeg(bytes) : isWholeHeic(bytes))
        return photo_system::read(bytes, problem);
    problem = damaged();
    return {};
}

/** A new picture with the same points and nothing else: no texts, no colour profile. */
QImage bare(const QImage &image) {
    const auto profile = image.colorSpace();
    auto plain = profile.isValid() && profile != QColorSpace(QColorSpace::SRgb) ? image.convertedToColorSpace(QColorSpace::SRgb, QImage::Format_ARGB32_Premultiplied) : image;
    if (plain.isNull()) // a profile that does not suit the picture
        plain = image;
    QImage fresh(plain.size(), QImage::Format_RGB32);
    if (fresh.isNull())
        return {};
    fresh.fill(Qt::white);
    plain.setDevicePixelRatio(1);
    QPainter painter(&fresh);
    painter.drawImage(0, 0, plain);
    return fresh;
}

} // namespace

QString photo_file::refusalFor(const QSize &size) {
    if (size.width() <= 0 || size.height() <= 0)
        return damaged();
    if (qint64(size.width()) * size.height() > MOST_PIXELS)
        return words(QT_TRANSLATE_NOOP("PhotoFile", "The photo is too large: HackCAD opens photos of up to %1 megapixels.")).arg(MOST_PIXELS / 1'000'000);
    return std::min(size.width(), size.height()) < SHORTEST_EDGE ? words(QT_TRANSLATE_NOOP("PhotoFile", "The picture is too small to measure on.")) : QString();
}

QString photo_file::endings() {
    QStringList all;
    if (opens("jpeg"))
        all << u"*.jpg"_s << u"*.jpeg"_s;
    all << u"*.png"_s;
    if (opens("heic"))
        all << u"*.heic"_s << u"*.heif"_s;
    return all.join(u' ');
}

photo_file::Photo photo_file::read(const QString &path, const std::atomic<bool> &isCancelled) {
    const auto refused = [](const QString &why) { return Photo{.image = {}, .kept = {}, .problem = why}; };
    if (!QFileInfo(path).isFile()) // a folder, a device or a pipe, which may never end
        return refused(words(QT_TRANSLATE_NOOP("PhotoFile", "There is no photo with this name.")));
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return refused(words(QT_TRANSLATE_NOOP("PhotoFile", "HackCAD may not read this file.")));
    if (file.size() > LARGEST_FILE)
        return refused(words(QT_TRANSLATE_NOOP("PhotoFile", "The file is too large: HackCAD opens photos of up to %1 MB.")).arg(LARGEST_FILE / 1'000'000));
    QByteArray bytes;
    while (!file.atEnd() && bytes.size() < LARGEST_FILE && !isCancelled.load()) { // a drive in the network can be slow
        const auto piece = file.read(PIECE);
        if (piece.isEmpty())
            break;
        bytes += piece;
    }
    return decoded(bytes, isCancelled);
}

photo_file::Photo photo_file::decoded(const QByteArray &bytes, const std::atomic<bool> &isCancelled) {
    Photo photo;
    if (const auto kind = kindOf(bytes); kind.isEmpty())
        photo.problem = words(QT_TRANSLATE_NOOP("PhotoFile", "This is not a JPEG, PNG or HEIC picture, whatever its name says."));
    else if (!opens(kind))
        photo.problem = words(QT_TRANSLATE_NOOP("PhotoFile", "HackCAD can't open %1 photos on this computer. Save the photo as %2 on your phone or in a photo app, and open that."))
                            .arg(nameOf(kind), nameOf(opens("jpeg") ? "jpeg" : "png"));
    else
        photo.image = QImageReader::supportedImageFormats().contains(kind) ? readWithQt(bytes, kind, isCancelled, photo.problem) : readWithSystem(bytes, kind, photo.problem);
    if (!photo.problem.isEmpty() || isCancelled.load())
        return photo;
    photo.image = bare(photo.image);
    QByteArray kept;
    QBuffer buffer(&kept);
    const bool isJpeg = QImageWriter::supportedImageFormats().contains("jpeg");
    QImageWriter writer(&buffer, isJpeg ? "jpeg" : "png");
    if (isJpeg)
        writer.setQuality(JPEG_QUALITY);
    if (photo.image.isNull() || !writer.write(photo.image))
        return {.image = {}, .kept = {}, .problem = words(QT_TRANSLATE_NOOP("PhotoFile", "There is not enough memory to open the photo."))};
    photo.kept = kept.toBase64();
    return photo;
}
