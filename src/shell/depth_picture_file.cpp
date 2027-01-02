#include "depth_picture_file.h"

#include "hackcad/hc_api.h"
#include "photo_system.h"
#include "picture_bytes.h"

#include <QColorSpace>
#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonDocument>
#include <QPixelFormat>
#include <QUrl>

#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr qint64 LARGEST_JPEG = 200'000'000;     ///< Bytes; 100 million pixels need less.
constexpr std::chrono::seconds LONGEST_WAIT{120}; ///< For the largest picture on a slow computer.
constexpr int SMALL_WIDTH = 192, SMALL_HEIGHT = 132; ///< Twice what the panel shows, for screens with fine pixels.

struct Texts {
    Q_DECLARE_TR_FUNCTIONS(DepthPictureFile)
};
using Depths = std::shared_ptr<hc_depths>;

QString reason() { return QString::fromUtf8(hc_last_error()); }

/** Fills in what the panel needs of a picture. */
void describe(const Depths &depths, DepthPicture &read) {
    const char *kept = nullptr, *report = nullptr;
    hc_get_depths(depths.get(), &kept, &report);
    read.kept = QString::fromUtf8(kept);
    read.report = QJsonDocument::fromJson(report).object();
    const unsigned char *pixels = nullptr;
    size_t columns = 0, rows = 0;
    if (hc_grey_of_depths(depths.get(), &pixels, &columns, &rows) == HC_OK)
        read.thumbnail = QImage(pixels, int(columns), int(rows), qsizetype(columns), QImage::Format_Grayscale8)
                         .scaled(SMALL_WIDTH, SMALL_HEIGHT, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

QString refusalFor(const QSize &size) {
    hc_depths *none = nullptr;
    return hc_take_pixels(nullptr, size_t(size.width()), size_t(size.height()), 0, &none) == HC_OK ? QString() : reason();
}

/** As large as it is, neither turned nor converted to other colours: these values are heights. */
QImage jpegWithQt(const QByteArray &bytes, const JobToken &token, QString &problem) {
    picture_bytes::PictureBytes pieces(bytes, token.flag());
    QImageReader reader(&pieces, "jpeg");
    reader.setAutoDetectImageFormat(false);
    const auto size = reader.size(); // from the head, before anything is unpacked
    const auto damaged = Texts::tr("The picture is damaged. Save it again as a PNG picture.");
    if (size.isEmpty()) {
        problem = damaged;
        return {};
    }
    problem = refusalFor(size);
    const auto format = reader.imageFormat();
    if (problem.isEmpty() && format == QImage::Format_CMYK8888)
        problem = Texts::tr("The picture has the colours of a printing press. Save it as a PNG picture.");
    const qint64 needed = qint64(size.width()) * size.height() * QImage::toPixelFormat(format).bitsPerPixel() / 8;
    if (problem.isEmpty() && needed > qint64(QImageReader::allocationLimit()) * 1024 * 1024)
        problem = Texts::tr("The picture needs too much memory as a JPEG file. Save it as a PNG picture, or make it smaller.");
    if (!problem.isEmpty())
        return {};
    pieces.startAgain();
    auto image = reader.read();
    if (pieces.isStopped())
        problem = Texts::tr("The picture takes too long to open.");
    else if (image.isNull() || pieces.isShort())
        problem = damaged;
    return problem.isEmpty() ? image : QImage();
}

Depths readJpeg(const QString &path, const JobToken &token, QString &problem) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        problem = Texts::tr("HackCAD may not read this file.");
        return {};
    }
    if (file.size() > LARGEST_JPEG) {
        problem = Texts::tr("The picture is larger than %1 MB. Make it smaller in a picture editor.").arg(LARGEST_JPEG / 1'000'000);
        return {};
    }
    const auto bytes = picture_bytes::contentOf(file, LARGEST_JPEG, token.flag());
    if (token.isCancelled())
        return {};
    if (!picture_bytes::isWholeJpeg(bytes)) { // readers fill the rest with grey, without a word
        problem = Texts::tr("The picture is incomplete: the file ends too early.");
        return {};
    }
    auto image = QImageReader::supportedImageFormats().contains("jpeg") ? jpegWithQt(bytes, token, problem) : photo_system::readExact(bytes, refusalFor, problem);
    if (!problem.isEmpty() || token.isCancelled())
        return {};
    image.setColorSpace({});
    image.convertTo(QImage::Format_RGB888);
    hc_depths *made = nullptr;
    if (hc_take_pixels(image.constBits(), size_t(image.width()), size_t(image.height()), size_t(image.bytesPerLine()), &made) != HC_OK)
        problem = reason();
    return {made, &hc_free_depths};
}

/** Whether the file is a JPEG picture that can be read here; the core says what is wrong with others. */
bool isReadableJpeg(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) && file.read(3) == "\xFF\xD8\xFF" &&
           (QImageReader::supportedImageFormats().contains("jpeg") || photo_system::reads("jpeg"));
}

/** What the core asks while it reads. */
struct Watch {
    const JobToken &token;
    QDeadlineTimer until{LONGEST_WAIT};
};

int isToStop(void *user, double /*done*/) {
    const auto *watch = static_cast<const Watch *>(user);
    return watch->token.isCancelled() || watch->until.hasExpired() ? 1 : 0;
}

} // namespace

// trace: R-CAM-031.C1, C10
DepthPicture DepthPictureFile::readFile(const QString &path, const JobToken &token) {
    DepthPicture read;
    read.name = QFileInfo(path).fileName();
    if (!QFileInfo(path).isFile()) { // a folder, a device or a pipe, which may never end
        read.problem = Texts::tr("There is no picture with this name.");
        return read;
    }
    Depths depths;
    if (isReadableJpeg(path)) {
        depths = readJpeg(path, token, read.problem);
    } else {
        Watch watch{.token = token};
        hc_depths *made = nullptr;
        const auto status = hc_read_depths(path.toUtf8().constData(), &isToStop, &watch, &made);
        if (status != HC_OK)
            read.problem = status == HC_STOPPED ? Texts::tr("The picture takes too long to open.") : reason();
        depths = {made, &hc_free_depths};
    }
    if (depths && read.problem.isEmpty())
        describe(depths, read);
    return read;
}

DepthPictureFile::DepthPictureFile(std::function<void(const DepthPicture &)> done)
    : m_job(
          [](const Wanted &wanted, const JobToken &token) {
              if (!wanted.path.isEmpty())
                  return readFile(wanted.path, token);
              DepthPicture read;
              hc_depths *made = nullptr;
              if (hc_open_depths(wanted.kept.toUtf8().constData(), &made) != HC_OK)
                  read.problem = reason();
              else
                  describe(Depths(made, &hc_free_depths), read);
              return read;
          },
          [](const Wanted & /*wanted*/) { return true; }, [done = std::move(done)](const Wanted & /*wanted*/, const DepthPicture &read) { done(read); }) {}

void DepthPictureFile::read(const QString &path) { m_job.start({.path = path, .kept = {}}); }

void DepthPictureFile::open(const QString &kept) { m_job.start({.path = {}, .kept = kept}); }

QStringList DepthPictureFile::filesIn(const QMimeData &data) {
    QStringList files;
    for (const auto &url : data.urls()) {
        const auto ending = QFileInfo(url.toLocalFile()).suffix().toLower();
        if (url.isLocalFile() && QStringList{u"png"_s, u"jpg"_s, u"jpeg"_s, u"tif"_s, u"tiff"_s}.contains(ending))
            files << url.toLocalFile();
    }
    return files;
}

QString DepthPictureFile::filter() { return Texts::tr("Pictures (*.png *.jpg *.jpeg *.tif *.tiff)"); }

QByteArray DepthPictureFile::pngOf(const QString &kept) {
    hc_depths *made = nullptr;
    if (hc_open_depths(kept.toUtf8().constData(), &made) != HC_OK)
        return {};
    const Depths depths(made, &hc_free_depths);
    const unsigned char *bytes = nullptr;
    size_t size = 0;
    return hc_write_depths(made, &bytes, &size) == HC_OK ? QByteArray(reinterpret_cast<const char *>(bytes), qsizetype(size)) : QByteArray();
}
