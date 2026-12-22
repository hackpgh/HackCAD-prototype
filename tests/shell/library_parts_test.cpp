// The shell's reading of the library (R-LIB-002 TC-1): LibraryParts alone, with no rail: the parts and the problems, the lookup by ID,
// the search that finds a part on a shelf that is not shown, the settings of a size and the picture.
#include "library_parts.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

namespace {

using Qt::StringLiterals::operator""_s;

// The 608 bearing of the built-in library, made into a NEMA 17 stepper on the Motion shelf (as library_rail_test does until #66).
QByteArray nema17() {
    QFile file(u"" HACKCAD_DATA "/library/ball-bearing-608.json"_s);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    auto part = QJsonDocument::fromJson(file.readAll()).object();
    part[u"id"_s] = u"nema-17-stepper"_s;
    part[u"name"_s] = u"NEMA 17 stepper motor"_s;
    auto metadata = part[u"metadata"_s].toObject();
    metadata[u"tags"_s] = QJsonArray{u"stepper"_s, u"motor"_s};
    metadata[u"standard"_s] = u"NEMA ICS 16"_s;
    metadata[u"source"_s] = u"NEMA ICS 16 (42.3 mm frame, 31 mm hole spacing)"_s;
    metadata[u"bom"_s] = u"NEMA 17 stepper motor"_s;
    part[u"metadata"_s] = metadata;
    auto sizes = part[u"sizes"_s].toArray();
    auto size = sizes[0].toObject();
    size[u"name"_s] = u"42 × 40 mm"_s;
    sizes[0] = size;
    part[u"sizes"_s] = sizes;
    return QJsonDocument(part).toJson();
}

void putFile(const QString &path, const QByteArray &text) {
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(text);
}

// A member's library folder in a folder of the test: NEMA 17 and a file that would run something.
struct Folders {
    QTemporaryDir folder;
    QString member = QDir(folder.path()).filePath(u"member"_s);
    Folders() {
        const QDir library(QDir(member).filePath(u"library"_s)); // the member's folder holds `library`, as the profile folder does
        QDir().mkpath(library.path());
        putFile(library.filePath(u"nema-17.json"_s), nema17());
        putFile(library.filePath(u"macro.json"_s), R"({"format": 1, "id": "macro", "script": "rm -rf /"})");
    }
};

} // namespace

class LibraryPartsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void readsTheBuiltInAndTheMembersParts();
    void aFileThatWouldRunSomethingIsAProblem();
    void searchFindsAPartOnAShelfThatIsNotShown();
    void anEmptyFolderGivesTheBuiltInParts();
    void settingsOfASize();
    void pictureOfAPart();
};

// R-LIB-002 TC-1: the parts as the shell has them: built in, and the member's own with its shelf, tags, standard and source.
void LibraryPartsTest::readsTheBuiltInAndTheMembersParts() {
    const Folders at;
    const LibraryParts library(QString(), at.member);
    QVERIFY(library.parts().size() > 10);
    const auto *bearing = library.part(u"ball-bearing-608"_s);
    QVERIFY(bearing);
    QVERIFY(!bearing->name.isEmpty());
    QVERIFY(!bearing->sizes.isEmpty());
    QVERIFY(library.part(u"nema-17-stepper"_s));
    const auto *nema = library.part(u"nema-17-stepper"_s);
    QCOMPARE(nema->name, u"NEMA 17 stepper motor"_s);
    QCOMPARE(nema->shelf, u"motion"_s); // the shelf's ID
    QCOMPARE(nema->standard, u"NEMA ICS 16"_s);
    QVERIFY(nema->tags.contains(u"stepper"_s));
    QVERIFY(nema->sourceStated);
    QCOMPARE(nema->shownSize, u"42 × 40 mm"_s);
    QCOMPARE(nema->sizes, QStringList{u"42 × 40 mm"_s});
    QVERIFY(!library.part(u"no-such-part"_s));
}

// R-LIB-001 C3: a file that would run something is not read, and is named with its reason.
void LibraryPartsTest::aFileThatWouldRunSomethingIsAProblem() {
    const Folders at;
    const LibraryParts library(QString(), at.member);
    QCOMPARE(library.problems().size(), 1);
    QCOMPARE(QFileInfo(library.problems().first().file).fileName(), u"macro.json"_s);
    QVERIFY(!library.problems().first().reason.isEmpty());
    QVERIFY(!library.part(u"macro"_s));
}

// R-LIB-002 TC-1: "nema17", "NEMA 17" and "17 stepper" find the motor although its shelf is not shown, the ones of the shown shelf first.
void LibraryPartsTest::searchFindsAPartOnAShelfThatIsNotShown() {
    const Folders at;
    const LibraryParts library(QString(), at.member);
    const QStringList shown{u"Lumber"_s, u"Sheet goods"_s, u"Hardware"_s};
    for (const auto &text : {u"nema17"_s, u"NEMA 17"_s, u"17 stepper"_s}) {
        const auto found = library.search(text, shown);
        QVERIFY2(!found.isEmpty(), qPrintable(text));
        QVERIFY2(found.contains(u"nema-17-stepper"_s), qPrintable(text));
    }
    QCOMPARE(library.search(u"nema17"_s, shown).first(), u"nema-17-stepper"_s);
    QVERIFY(library.search(u"nema 99"_s, shown).isEmpty());
    QCOMPARE(library.search(QString(), shown).size(), library.parts().size()); // every part for an empty text
}

// A library with no folders of its own has the built-in parts and no problem.
void LibraryPartsTest::anEmptyFolderGivesTheBuiltInParts() {
    const QTemporaryDir empty;
    const LibraryParts library(QString(), empty.path());
    QVERIFY(library.parts().size() > 10);
    QVERIFY(library.problems().isEmpty());
    QVERIFY(!library.part(u"nema-17-stepper"_s));
}

// UXR-LIB-001 C1: the settings of a size as the part exposes them; none for a part or a size that is not there.
void LibraryPartsTest::settingsOfASize() {
    const QTemporaryDir empty;
    const LibraryParts library(QString(), empty.path());
    const auto *screw = library.part(u"socket-head-cap-screw-metric"_s);
    QVERIFY(screw);
    QVERIFY(screw->sizes.contains(u"M3 × 10"_s));
    const auto settings = library.settings(screw->id, u"M3 × 10"_s);
    QVERIFY(!settings.isEmpty());
    bool tenMillimetres = false;
    for (const auto &setting : settings) {
        QVERIFY(!setting.name.isEmpty());
        tenMillimetres = tenMillimetres || setting.text == u"10 mm"_s;
    }
    QVERIFY(tenMillimetres);
    QVERIFY(library.settings(u"no-such-part"_s, u"M3 × 10"_s).isEmpty());
}

// SCR-LIB-01 E3: a picture of a part is drawn in its colour on a clear ground; none for a part that is not there.
void LibraryPartsTest::pictureOfAPart() {
    const QTemporaryDir empty;
    const LibraryParts library(QString(), empty.path());
    const auto *bearing = library.part(u"ball-bearing-608"_s);
    QVERIFY(bearing);
    const QSize pixels(64, 64);
    const auto image = library.picture(bearing->id, bearing->shownSize, pixels, QColor(200, 30, 30));
    QCOMPARE(image.size(), pixels);
    QCOMPARE(qAlpha(image.pixel(0, 0)), 0); // a clear ground at the corner
    int drawn = 0, red = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) {
            const auto pixel = image.pixel(x, y);
            drawn += qAlpha(pixel) > 0 ? 1 : 0;
            red += qAlpha(pixel) > 0 && qRed(pixel) > qBlue(pixel) ? 1 : 0;
        }
    QVERIFY2(drawn > 64 * 64 / 5, qPrintable(QString::number(drawn)));
    QCOMPARE(red, drawn); // all of it in the colour given, only shaded
    QVERIFY(library.picture(u"no-such-part"_s, u"x"_s, pixels, Qt::red).isNull());
}

QTEST_MAIN(LibraryPartsTest)
#include "library_parts_test.moc"
