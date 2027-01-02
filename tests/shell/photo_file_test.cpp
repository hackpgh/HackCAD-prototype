// Photos from phones and from strangers (R-ELEC-039 C1, C6): upright, at a limited size and without what the camera wrote beside them; and
// files that are broken, huge, named wrongly or made to fill the memory are refused in words.
#include "photo_file.h"
#include "photo_system.h"
#include "photos.h"

#include <QColorSpace>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtEndian>
#include <QtTest>

#include <atomic>
#include <cmath>

namespace {

using namespace Qt::StringLiterals;
using photo_file::Photo;

const std::atomic<bool> GOES_ON{false};

Photo decoded(const QByteArray &bytes) { return photo_file::decoded(bytes, GOES_ON); }

/** A PNG of any size whose rows are all zero, which packs to a thousandth: made in pieces, as the whole does not fit. */
QByteArray pngOf(quint32 width, quint32 height, char depth, qint64 rows) {
    const auto crc = [](const QByteArray &bytes) {
        quint32 sum = 0xFFFFFFFF;
        for (const char byte : bytes) {
            sum ^= uchar(byte);
            for (int i = 0; i < 8; ++i)
                sum = sum & 1 ? sum >> 1 ^ 0xEDB88320 : sum >> 1;
        }
        return ~sum;
    };
    const auto four = [](quint32 value) {
        QByteArray bytes(4, '\0');
        qToBigEndian(value, bytes.data());
        return bytes;
    };
    const auto chunk = [&](const QByteArray &kind, const QByteArray &body) { return four(quint32(body.size())) + kind + body + four(crc(kind + body)); };
    const QByteArray raw(rows * (1 + qint64(width) * 3 * depth / 8), '\0');
    return "\x89PNG\r\n\x1A\n" + chunk("IHDR", four(width) + four(height) + depth + QByteArray("\x02\0\0\0", 4)) + chunk("IDAT", qCompress(raw).sliced(4)) + chunk("IEND", {});
}

/** The same JPEG with another size in its head. */
QByteArray withSize(QByteArray jpeg, quint16 width, quint16 height) {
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

} // namespace

class PhotoFileTest : public QObject {
    Q_OBJECT
private slots:
    void sidewaysPhotoOpensUpright();
    void largePhotoIsMadeSmaller();
    void nothingOfTheCameraIsLeft();
    void textsAndColoursOfAPngAreLeftOut();
    void brokenFilesAreRefused_data();
    void brokenFilesAreRefused();
    void hugePicturesAreRefusedFromTheirHead();
    void onlyFilesAreRead();
    void cancelledReadingEndsEarly();
    void heicWhereTheSystemReadsIt();
};

// R-ELEC-039.C1, with the pixels of the picture.
void PhotoFileTest::sidewaysPhotoOpensUpright() {
    const auto bytes = photos::fromPhone(photos::board());
    QImage lying;
    QVERIFY(lying.loadFromData(bytes)); // without its mark it lies on its side
    QCOMPARE(lying.size(), QSize(1200, 1600));
    const auto photo = decoded(bytes);
    QVERIFY2(photo.problem.isEmpty(), qPrintable(photo.problem));
    QCOMPARE(photo.image.size(), QSize(1600, 1200));
    const auto start = photos::boxOf(photo.image, photos::RULER_START).center(), end = photos::boxOf(photo.image, photos::RULER_END).center();
    QVERIFY2(QLineF(start, {200, 1000}).length() < 1 && QLineF(end, {1200, 1000}).length() < 1, qPrintable(u"%1, %2"_s.arg(start.x()).arg(start.y())));
}

void PhotoFileTest::largePhotoIsMadeSmaller() {
    const auto photo = decoded(photos::fromPhone(photos::board(3)));
    QVERIFY2(photo.problem.isEmpty(), qPrintable(photo.problem));
    QCOMPARE(photo.image.size(), QSize(2400, 1800));
    const auto start = photos::boxOf(photo.image, photos::RULER_START).center(), end = photos::boxOf(photo.image, photos::RULER_END).center();
    QVERIFY(std::abs(QLineF(start, end).length() - 1500) < 1);
}

// R-ELEC-039.C6
void PhotoFileTest::nothingOfTheCameraIsLeft() {
    const auto bytes = photos::fromPhone(photos::board());
    for (const auto &word : {photos::CAMERA, photos::WORDS, QByteArray("Exif")})
        QVERIFY(bytes.contains(word)); // they were there
    const auto photo = decoded(bytes);
    QVERIFY(photo.image.textKeys().isEmpty());
    const auto kept = QByteArray::fromBase64(photo.kept);
    const auto segments = photos::segmentsOf(kept);
    QVERIFY(segments.contains(0xC0) && segments.last() == 0xDA);
    for (const int kind : segments) // the head of the format, tables and the picture; no data of an app and no remark
        QVERIFY2(QList<int>({0xE0, 0xDB, 0xC0, 0xC4, 0xDA}).contains(kind), qPrintable(QString::number(kind, 16)));
    for (const auto &word : {photos::CAMERA, photos::WORDS, QByteArray("Exif")})
        QVERIFY(!kept.contains(word));
    const auto again = decoded(kept); // as it comes back from a project
    QCOMPARE(again.image.size(), photo.image.size());
}

void PhotoFileTest::textsAndColoursOfAPngAreLeftOut() {
    auto image = photos::board();
    image.setText(u"Author"_s, QString::fromLatin1(photos::CAMERA));
    image.setColorSpace(QColorSpace(QColorSpace::DisplayP3));
    image.setDotsPerMeterX(5000);
    const auto bytes = photos::encoded(image, "png");
    QVERIFY(bytes.contains("Author"));
    const auto photo = decoded(bytes);
    QVERIFY2(photo.problem.isEmpty(), qPrintable(photo.problem));
    QVERIFY(photo.image.textKeys().isEmpty() && !photo.image.colorSpace().isValid());
    QVERIFY(!QByteArray::fromBase64(photo.kept).contains("Spyphone"));
    for (const int kind : photos::segmentsOf(QByteArray::fromBase64(photo.kept)))
        QVERIFY(kind != 0xE1 && kind != 0xE2);

    QImage clear(200, 100, QImage::Format_ARGB32);
    clear.fill(Qt::transparent);
    QCOMPARE(decoded(photos::encoded(clear, "png")).image.pixelColor(50, 50), QColor(Qt::white)); // and not black
}

void PhotoFileTest::brokenFilesAreRefused_data() {
    QTest::addColumn<QByteArray>("bytes");
    QTest::addColumn<QString>("problem");
    const auto jpeg = photos::fromPhone(photos::board());
    const auto png = photos::encoded(photos::board(), "png");
    const auto damaged = u"The photo is damaged or not complete."_s, other = u"This is not a JPEG"_s;
    QTest::newRow("empty") << QByteArray() << other;
    QTest::newRow("text with the name of a photo") << QByteArray("Dear maker, this is no photo at all.") << other;
    QTest::newRow("GIF") << QByteArray("GIF89a\x10\0\x10\0\0\0\0", 13) << other;
    QTest::newRow("SVG, which can ask for other files") << QByteArray("<svg xmlns=\"http://www.w3.org/2000/svg\"><image href=\"file:///etc/passwd\"/></svg>") << other;
    QTest::newRow("half a JPEG") << jpeg.first(jpeg.size() / 2) << damaged;
    QTest::newRow("JPEG without its last tenth") << jpeg.first(jpeg.size() * 9 / 10) << damaged;
    QTest::newRow("only the first bytes of a JPEG") << jpeg.first(20) << damaged;
    QTest::newRow("half a PNG") << png.first(png.size() / 2) << damaged;
    QTest::newRow("PNG of a size that its rows do not have") << pngOf(4000, 4000, 8, 10) << damaged;
    QTest::newRow("tiny") << photos::encoded(QImage(20, 20, QImage::Format_RGB32), "png") << u"The picture is too small to measure on."_s;
    QTest::newRow("HEIC without a picture") << QByteArray("\0\0\0\x18""ftypheic\0\0\0\0mif1heic", 24) << (photo_system::reads("heic") ? damaged : u"HEIC"_s);
}

void PhotoFileTest::brokenFilesAreRefused() {
    QFETCH(const QByteArray, bytes);
    QFETCH(const QString, problem);
    const auto photo = decoded(bytes);
    QVERIFY2(photo.problem.contains(problem), qPrintable(photo.problem));
    QVERIFY(photo.image.isNull() && photo.kept.isEmpty());
}

// Small files that say they are, or that are, far larger than any photo.
void PhotoFileTest::hugePicturesAreRefusedFromTheirHead() {
    QElapsedTimer clock;
    clock.start();
    const auto tooLarge = u"The photo is too large: HackCAD opens photos of up to 64 megapixels."_s;
    QCOMPARE(decoded(withSize(photos::encoded(photos::board(), "jpeg"), 65000, 65000)).problem, tooLarge);
    const auto bomb = pngOf(30000, 30000, 8, 1000);
    QVERIFY2(bomb.size() < 1'000'000, qPrintable(QString::number(bomb.size())));
    QCOMPARE(decoded(bomb).problem, tooLarge);
    QCOMPARE(decoded(pngOf(0x7FFFFFFF, 2, 8, 0)).problem.isEmpty(), false);
    QCOMPARE(decoded(pngOf(7900, 7900, 16, 1)).problem, u"The photo needs too much memory. Save it as a JPEG file and open that."_s);
    QVERIFY2(clock.elapsed() < 5000, qPrintable(QString::number(clock.elapsed())));
}

void PhotoFileTest::onlyFilesAreRead() {
    const QTemporaryDir folder;
    const auto none = u"There is no photo with this name."_s;
    QCOMPARE(photo_file::read(folder.filePath(u"gone.jpg"_s), GOES_ON).problem, none);
    QCOMPARE(photo_file::read(folder.path(), GOES_ON).problem, none);
#ifdef Q_OS_UNIX
    QCOMPARE(photo_file::read(u"/dev/zero"_s, GOES_ON).problem, none); // it never ends
#endif
    QFile large(folder.filePath(u"large.jpg"_s));
    QVERIFY(large.open(QIODevice::WriteOnly) && large.resize(photo_file::LARGEST_FILE + 1)); // takes no room on the disk
    large.close();
    QCOMPARE(photo_file::read(large.fileName(), GOES_ON).problem, u"The file is too large: HackCAD opens photos of up to 100 MB."_s);

    QFile named(folder.filePath(u"really a png.jpg"_s)); // what it is counts, not its name
    QVERIFY(named.open(QIODevice::WriteOnly));
    named.write(photos::encoded(photos::board(), "png"));
    named.close();
    QCOMPARE(photo_file::read(named.fileName(), GOES_ON).image.size(), QSize(1600, 1200));
}

void PhotoFileTest::cancelledReadingEndsEarly() {
    const std::atomic<bool> isCancelled{true};
    const auto bytes = photos::fromPhone(photos::board(4));
    QElapsedTimer clock;
    clock.start();
    QVERIFY(photo_file::decoded(bytes, isCancelled).image.isNull());
    QVERIFY2(clock.elapsed() < 200, qPrintable(QString::number(clock.elapsed())));
}

// Only the system can make one, so the photo is written by its own tool.
void PhotoFileTest::heicWhereTheSystemReadsIt() {
    QCOMPARE(photo_file::endings().contains(u"heic"_s), photo_system::reads("heic"));
    const auto tool = QStandardPaths::findExecutable(u"sips"_s);
    if (!photo_system::reads("heic") || tool.isEmpty())
        QSKIP("this system reads no HEIC pictures");
    const QTemporaryDir folder;
    QFile jpeg(folder.filePath(u"photo.jpg"_s));
    QVERIFY(jpeg.open(QIODevice::WriteOnly));
    jpeg.write(photos::fromPhone(photos::board(2)));
    jpeg.close();
    const auto heic = folder.filePath(u"photo.heic"_s);
    if (QProcess::execute(tool, {u"-s"_s, u"format"_s, u"heic"_s, jpeg.fileName(), u"--out"_s, heic}) != 0 || !QFile::exists(heic))
        QSKIP("the system writes no HEIC pictures here");
    const auto photo = photo_file::read(heic, GOES_ON);
    QVERIFY2(photo.problem.isEmpty(), qPrintable(photo.problem));
    QCOMPARE(photo.image.size(), QSize(2400, 1800));
    const auto start = photos::boxOf(photo.image, photos::RULER_START).center(), end = photos::boxOf(photo.image, photos::RULER_END).center();
    QVERIFY2(std::abs(QLineF(start, end).length() - 1500) < 2 && end.x() > start.x(), qPrintable(QString::number(QLineF(start, end).length())));
    QVERIFY(!QByteArray::fromBase64(photo.kept).contains(photos::CAMERA));

    QFile file(heic);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto bytes = file.readAll();
    QCOMPARE(photo_file::decoded(bytes.first(bytes.size() / 2), GOES_ON).problem, u"The photo is damaged or not complete."_s);
    QVERIFY(photo_file::decoded(bytes + "more of the phone", GOES_ON).problem.isEmpty());
}

QTEST_GUILESS_MAIN(PhotoFileTest)
#include "photo_file_test.moc"
