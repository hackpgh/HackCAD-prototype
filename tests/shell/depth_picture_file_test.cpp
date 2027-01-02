// Depth pictures from strangers (R-CAM-031 C1, C2, C3, C10, TC-4): read beside the window with all their bits, and refused in words when they are
// broken, huge or something else.
#include "depth_picture_file.h"
#include "photos.h"
#include "relief_pictures.h"

#include <QElapsedTimer>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include <optional>

using namespace Qt::StringLiterals;

class DepthPictureFileTest : public QObject {
    Q_OBJECT
private slots:
    void allBitsOfAPngAreKept();
    void aJpegIsReadAsItIs();
    void refusedInWords_data();
    void refusedInWords();
    void onlyTheLastOneComes();
    void aFolderIsNoPicture();

private:
    QString file(const QString &name, const QByteArray &bytes) const {
        QFile out(folder.filePath(name));
        return out.open(QIODevice::WriteOnly) && out.write(bytes) == bytes.size() ? out.fileName() : QString();
    }
    static DepthPicture read(const QString &path) {
        std::optional<DepthPicture> read;
        DepthPictureFile reader([&read](const DepthPicture &picture) { read = picture; });
        reader.read(path);
        return QTest::qWaitFor([&read] { return read.has_value(); }, 60000) ? *read : DepthPicture{.name = {}, .kept = {}, .report = {}, .thumbnail = {}, .problem = u"nothing came"_s};
    }

    QTemporaryDir folder;
};

// trace: R-CAM-031.C3
void DepthPictureFileTest::allBitsOfAPngAreKept() {
    const auto picture = read(file(u"dome.png"_s, relief_pictures::png(relief_pictures::dome(120, 80))));
    QCOMPARE(picture.problem, QString());
    QCOMPARE(picture.name, u"dome.png"_s);
    QCOMPARE(picture.report["levels"_L1].toInt(), 65536);
    QCOMPARE(picture.report["across"_L1].toInt(), 120);
    QCOMPARE(picture.report["down"_L1].toInt(), 80);
    QVERIFY(!picture.report["coloured"_L1].toBool());
    QVERIFY(!picture.thumbnail.isNull() && qGray(picture.thumbnail.pixel(picture.thumbnail.rect().center())) > 240);
    QVERIFY(!picture.kept.contains(u"dome"_s)); // nothing of the file goes along
    // And back as a file, whose heights are the same (R-CAM-032 C7).
    const auto again = read(file(u"again.png"_s, DepthPictureFile::pngOf(picture.kept)));
    QCOMPARE(again.kept, picture.kept);
}

// trace: R-CAM-031.C1, C2
void DepthPictureFileTest::aJpegIsReadAsItIs() {
    QImage red(90, 60, QImage::Format_RGB32);
    red.fill(QColor(200, 0, 0));
    for (int y = 0; y < 60; ++y)
        for (int x = 45; x < 90; ++x)
            red.setPixelColor(x, y, QColor(255, 255, 255));
    const auto picture = read(file(u"red.jpg"_s, photos::fromPhone(red))); // lying on its side, as it is stored: not turned
    QCOMPARE(picture.problem, QString());
    QCOMPARE(picture.report["across"_L1].toInt(), 60);
    QCOMPARE(picture.report["down"_L1].toInt(), 90);
    QVERIFY(picture.report["coloured"_L1].toBool());
    QCOMPARE(picture.report["levels"_L1].toInt(), 256);
}

void DepthPictureFileTest::refusedInWords_data() {
    QTest::addColumn<QByteArray>("bytes");
    QTest::addColumn<QString>("words");
    const auto png = relief_pictures::png(relief_pictures::dome(120, 80));
    const auto jpeg = photos::encoded(photos::board(), "jpeg");
    QTest::newRow("text") << QByteArray("This is a shopping list.") << u"PNG, JPEG and TIFF"_s;
    QTest::newRow("empty") << QByteArray() << u"empty"_s;
    QTest::newRow("half a PNG") << png.first(png.size() / 2) << u"incomplete"_s;
    QTest::newRow("half a JPEG") << jpeg.first(jpeg.size() / 2) << u"incomplete"_s;
    QTest::newRow("a JPEG of 65000 x 65000") << photos::withSize(jpeg, 65000, 65000) << u"100 million"_s;
}

// trace: R-CAM-031.C10, TC-4
void DepthPictureFileTest::refusedInWords() {
    QFETCH(QByteArray, bytes);
    QFETCH(QString, words);
    QElapsedTimer clock;
    clock.start();
    const auto picture = read(file(u"some.png"_s, bytes)); // told by what is in it, not by its name
    QVERIFY(picture.kept.isEmpty());
    QVERIFY2(picture.problem.contains(words), qPrintable(picture.problem));
    QVERIFY(clock.elapsed() < 10000);
}

void DepthPictureFileTest::onlyTheLastOneComes() {
    const auto large = file(u"large.png"_s, relief_pictures::png(relief_pictures::dome(3000, 2000)));
    const auto little = file(u"little.png"_s, relief_pictures::png(relief_pictures::dome(20, 10)));
    QStringList names;
    DepthPictureFile reader([&names](const DepthPicture &picture) { names << picture.name; });
    reader.read(large);
    reader.read(little);
    QVERIFY(QTest::qWaitFor([&] { return !names.isEmpty() && !reader.isReading(); }, 60000));
    QCOMPARE(names, QStringList{u"little.png"_s});
    reader.read(large);
    reader.cancel();
    QTest::qWait(300);
    QCOMPARE(names.size(), 1);
}

void DepthPictureFileTest::aFolderIsNoPicture() {
    QVERIFY(!read(folder.path()).problem.isEmpty());
    QVERIFY(!read(folder.filePath(u"nothing.png"_s)).problem.isEmpty());
}

QTEST_MAIN(DepthPictureFileTest)
#include "depth_picture_file_test.moc"
