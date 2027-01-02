// Photos where the Qt beside HackCAD has no picture plugins, as in a build of the packages: PNG always opens, JPEG where the system reads it,
// and otherwise the refusal says what to do (R-ELEC-039 C1).
#include "photo_file.h"
#include "photo_system.h"
#include "photos.h"

#include <QCoreApplication>
#include <QFile>
#include <QImageReader>
#include <QLineF>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>

using namespace Qt::StringLiterals;

namespace {
const std::atomic<bool> GOES_ON{false};
} // namespace

class PhotoPlainTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void pngIsKeptAsPng();
    void jpegIsReadByTheSystemOrRefused();
};

void PhotoPlainTest::initTestCase() {
    QCoreApplication::setLibraryPaths({}); // before Qt looks for its plugins the first time
    if (QImageReader::supportedImageFormats().contains("jpeg"))
        QSKIP("this Qt has JPEG built in");
}

void PhotoPlainTest::pngIsKeptAsPng() {
    const auto photo = photo_file::decoded(photos::encoded(photos::board(), "png"), GOES_ON);
    QVERIFY2(photo.problem.isEmpty(), qPrintable(photo.problem));
    const auto kept = QByteArray::fromBase64(photo.kept);
    QVERIFY(kept.startsWith("\x89PNG"));
    QCOMPARE(QImage::fromData(kept), photo.image);
}

void PhotoPlainTest::jpegIsReadByTheSystemOrRefused() {
    if (!photo_system::reads("jpeg")) {
        QCOMPARE(photo_file::endings(), u"*.png"_s);
        const auto refused = photo_file::decoded(QByteArray("\xFF\xD8\xFF\xE0", 4), GOES_ON);
        QCOMPARE(refused.problem, u"HackCAD can't open JPEG photos on this computer. Save the photo as PNG on your phone or in a photo app, and open that."_s);
        return;
    }
    const auto tool = QStandardPaths::findExecutable(u"sips"_s);
    if (tool.isEmpty())
        QSKIP("there is no tool that writes a JPEG");
    const QTemporaryDir folder;
    QFile png(folder.filePath(u"photo.png"_s)), jpeg(folder.filePath(u"photo.jpg"_s));
    QVERIFY(png.open(QIODevice::WriteOnly));
    png.write(photos::encoded(photos::board(2).transformed(QTransform().rotate(-90)), "png"));
    png.close();
    QCOMPARE(QProcess::execute(tool, {u"-s"_s, u"format"_s, u"jpeg"_s, png.fileName(), u"--out"_s, jpeg.fileName()}), 0);
    QVERIFY(jpeg.open(QIODevice::ReadOnly));
    auto bytes = jpeg.readAll();
    bytes.insert(2, photos::exif(6)); // lying on its side, with the camera and the place
    const auto photo = photo_file::decoded(bytes, GOES_ON);
    QVERIFY2(photo.problem.isEmpty(), qPrintable(photo.problem));
    QCOMPARE(photo.image.size(), QSize(2400, 1800));
    const auto start = photos::boxOf(photo.image, photos::RULER_START).center(), end = photos::boxOf(photo.image, photos::RULER_END).center();
    QVERIFY2(std::abs(QLineF(start, end).length() - 1500) < 2 && end.x() > start.x(), qPrintable(QString::number(QLineF(start, end).length())));
    QVERIFY(!QByteArray::fromBase64(photo.kept).contains(photos::CAMERA));
    QCOMPARE(photo_file::decoded(bytes.first(bytes.size() / 2), GOES_ON).problem, u"The photo is damaged or not complete."_s);
    QCOMPARE(photo_file::decoded(bytes.chopped(2), GOES_ON).problem, u"The photo is damaged or not complete."_s);
    QVERIFY(photo_file::decoded(bytes + "more of the phone", GOES_ON).problem.isEmpty());
    QVERIFY(!photo_file::decoded(bytes.first(20), GOES_ON).problem.isEmpty());
}

QTEST_GUILESS_MAIN(PhotoPlainTest)
#include "photo_plain_test.moc"
