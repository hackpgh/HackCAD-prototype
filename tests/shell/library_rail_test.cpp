// The library rail (SCR-LIB-01): R-LIB-002 TC-1 and TC-2, the shelves of C1, the states S1 to S3 and the details of UXR-LIB-001.
#include "library_details.h"
#include "library_rail.h"
#include "project.h"
#include "project_types.h"
#include "settings.h"

#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// NEMA 17 comes with #66: until then a part of the member's own library stands in for it, made from the 608 bearing.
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

// A rail beside no window, with a member whose profile folder is a folder of the test, holding NEMA 17 and a refused file.
struct Rail {
    QTemporaryDir folder;
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    ProjectTypes types{settings};
    Project project;
    std::unique_ptr<LibraryRail> rail;

    explicit Rail(const QStringList &toolSets = {}) {
        const QDir profile(QDir(folder.path()).filePath(u"profile"_s));
        QDir().mkpath(profile.filePath(u"library"_s));
        write(profile.filePath(u"library/nema-17.json"_s), nema17());
        write(profile.filePath(u"library/macro.json"_s), R"({"format": 1, "id": "macro", "script": "rm -rf /"})");
        settings.setProfileFolder(profile.path());
        project.create(Project::Start{u"woodworking"_s, u"bookshelf"_s, {}, toolSets});
        rail = std::make_unique<LibraryRail>(project, types, settings);
        rail->resize(300, 700);
        rail->showShelves({});
        rail->show();
        QVERIFY(QTest::qWaitFor([this] { return !rail->isReading(); }, 20000));
        QVERIFY(rail->parts());
    }
    static void write(const QString &path, const QByteArray &text) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    }
    template <typename T = QWidget> T *find(const QString &name) const { return rail->findChild<T *>(name); }
    QLineEdit *search() const { return find<QLineEdit>(u"SCR-LIB-01.E1"_s); }
    QTreeWidget *shelves() const { return find<QTreeWidget>(u"SCR-LIB-01.E2"_s); }
    QListWidget *cards() const { return find<QListWidget>(u"SCR-LIB-01.E3"_s); }
    LibraryDetails *details() const { return find<LibraryDetails>(u"SCR-LIB-01.E4"_s); }
    QStringList shelfNames() const {
        QStringList names;
        for (int i = 0; i < shelves()->topLevelItemCount(); ++i)
            names << shelves()->topLevelItem(i)->text(0);
        return names;
    }
    QPushButton *button(const QString &text) const {
        for (auto *button : rail->findChildren<QPushButton *>())
            if (button->text() == text && button->isVisibleTo(rail.get()))
                return button;
        return nullptr;
    }
    // How many pixels of a card's picture are drawn, once every picture asked for is there.
    int drawn(int card) const {
        if (!QTest::qWaitFor([this] { return !rail->isDrawing(); }, 20000))
            return -1;
        const auto picture = cards()->item(card)->icon().pixmap(cards()->iconSize()).toImage();
        int count = 0;
        for (int y = 0; y < picture.height(); ++y)
            for (int x = 0; x < picture.width(); ++x)
                count += qAlpha(picture.pixel(x, y)) > 0 ? 1 : 0;
        return count;
    }
    QString source() const { return details()->findChild<QLabel *>(u"librarySource"_s)->text(); }
};

} // namespace

class LibraryRailTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void findsAPartOnAShelfThatIsNotShown();
    void saysWhenNothingMatches();
    void shelvesOfTheTypeAndItsToolSets();
    void anEmptyShelfSaysSo();
    void detailsShowSizesSettingsAndSource();
    void refusedFilesAreNamed();
    void cardsGetPictures();
};

// R-LIB-002 TC-1: in a Woodworking project, whose shelves have no Motion, three ways of writing NEMA 17 find it first.
void LibraryRailTest::findsAPartOnAShelfThatIsNotShown() {
    Rail rail;
    QVERIFY(!rail.shelfNames().contains(u"Motion"_s));
    for (const auto &text : {u"nema17"_s, u"NEMA 17"_s, u"17 stepper"_s}) {
        rail.search()->setText(text);
        QVERIFY2(rail.cards()->isVisible(), qPrintable(text));
        QVERIFY2(rail.cards()->count() >= 1, qPrintable(text));
        const auto *first = rail.cards()->item(0);
        QCOMPARE(first->text(), u"NEMA 17 stepper motor\n42 × 40 mm · Motion"_s); // S3: it names its shelf
        QVERIFY2(rail.drawn(0) > 0, qPrintable(text)); // its picture
    }
    QTest::keyClick(rail.search(), Qt::Key_Return); // I2: Enter opens the first
    QVERIFY(rail.details()->isVisible());
    QCOMPARE(rail.details()->part(), u"nema-17-stepper"_s);
    QCOMPARE(rail.source(), u"Dimensions from NEMA ICS 16 (42.3 mm frame, 31 mm hole spacing)"_s);
    const auto *check = rail.find<QLabel>(u"SCR-LIB-01.E5"_s);
    QVERIFY(check->isVisible());
    QCOMPARE(check->text(), u"Check against the maker's datasheet before you cut."_s);
}

// R-LIB-002 TC-2: nothing found says so, with three ways on; the one that is not built yet says why it does nothing.
void LibraryRailTest::saysWhenNothingMatches() {
    Rail rail;
    rail.search()->setText(u"nema 99"_s);
    QVERIFY(!rail.cards()->isVisible());
    const auto *noMatch = rail.find(u"libraryNoMatch"_s);
    QVERIFY(noMatch->isVisible());
    QVERIFY(noMatch->findChild<QLabel *>()->text() == u"No match for 'nema 99'"_s);
    auto *all = rail.button(u"Show all shelves"_s), *import = rail.button(u"Import STEP"_s), *box = rail.button(u"Reference box"_s);
    QVERIFY(all && import && box);
    QVERIFY(all->isEnabled() && import->isEnabled());
    QVERIFY(!box->isEnabled());
    QCOMPARE(box->toolTip(), u"Comes in a later version"_s);

    QSignalSpy imports(rail.rail.get(), &LibraryRail::importWanted);
    import->click();
    QCOMPARE(imports.size(), 1);
    all->click();
    QVERIFY(rail.search()->text().isEmpty());
    QCOMPARE(rail.shelves()->currentItem()->text(0), u"All shelves"_s);
    QCOMPARE(rail.cards()->count(), int(rail.rail->parts()->parts().size()));
}

// R-LIB-002 C1, R-TYPE-006 C2: the shelves of the type and of the tool sets that are on, or those of the tool set chosen, with "All shelves" at the end.
void LibraryRailTest::shelvesOfTheTypeAndItsToolSets() {
    Rail rail;
    QCOMPARE(rail.shelfNames(), (QStringList{u"Lumber"_s, u"Sheet goods"_s, u"Hardware"_s, u"All shelves"_s}));
    Rail motion({u"motion"_s});
    QCOMPARE(motion.shelfNames(), (QStringList{u"Lumber"_s, u"Sheet goods"_s, u"Hardware"_s, u"Motion"_s, u"All shelves"_s}));
    motion.rail->showShelves(u"motion"_s);
    QCOMPARE(motion.shelfNames(), (QStringList{u"Motion"_s, u"Hardware"_s, u"All shelves"_s}));

    motion.shelves()->setCurrentItem(motion.shelves()->topLevelItem(0));
    QCOMPARE(motion.cards()->count(), 2); // the 608 bearing and NEMA 17
    QCOMPARE(motion.cards()->item(0)->text().section(u'\n', 1), u"608"_s); // without a search, no shelf is named
}

// SCR-LIB-01 S2: a shelf with nothing on it.
void LibraryRailTest::anEmptyShelfSaysSo() {
    Rail rail;
    rail.shelves()->setCurrentItem(rail.shelves()->topLevelItem(0)); // Lumber
    QVERIFY(!rail.cards()->isVisible());
    QVERIFY(rail.find(u"libraryEmptyShelf"_s)->isVisible());
    auto *publish = rail.button(u"Publish a part to this shelf"_s);
    QVERIFY(publish && publish->isEnabled()); // DLG-LIB-01.I1 (R-LIB-009)
    QSignalSpy wanted(rail.rail.get(), &LibraryRail::publishWanted);
    publish->click();
    QCOMPARE(wanted.count(), 1);
}

// SCR-LIB-01 E4, UXR-LIB-001 C1 to C3: a size, its settings, and where its dimensions come from, before anything is placed.
void LibraryRailTest::detailsShowSizesSettingsAndSource() {
    Rail rail;
    rail.search()->setText(u"SHCS M3"_s);
    QVERIFY(rail.cards()->count() >= 1);
    QTest::mouseClick(rail.cards()->viewport(), Qt::LeftButton, {}, rail.cards()->visualItemRect(rail.cards()->item(0)).center());
    auto *details = rail.details();
    QVERIFY(details->isVisible());
    QCOMPARE(details->part(), u"socket-head-cap-screw-metric"_s);
    auto *sizes = details->findChild<QComboBox *>();
    QVERIFY(sizes->count() > 10);
    sizes->setCurrentText(u"M3 × 10"_s);
    QCOMPARE(details->size(), u"M3 × 10"_s);
    QApplication::processEvents(); // rows added to a shown form are shown a moment later
    QStringList settings;
    for (const auto *field : details->findChildren<QLineEdit *>())
        if (field->isVisibleTo(details))
            settings << field->text();
    QVERIFY2(settings.contains(u"10 mm"_s), qPrintable(settings.join(u" | "_s)));
    QVERIFY(rail.source().startsWith(u"Dimensions from ISO 4762"_s));
    QVERIFY(rail.find<QLabel>(u"SCR-LIB-01.E5"_s)->isVisible());
    const auto *insert = details->findChild<QComboBox *>(u"libraryMode"_s);
    QVERIFY(insert->isEnabled()); // SCR-LIB-02 E3 (#56)
    QCOMPARE(insert->currentData().toString(), u"footprint"_s); // a screw cuts its hole (R-LIB-004 C4)

    rail.button(u"Back to the parts"_s)->click();
    QVERIFY(rail.cards()->isVisible());
}

// R-LIB-001 C3: a file that would run something is not read, and the rail says which and why.
void LibraryRailTest::refusedFilesAreNamed() {
    Rail rail;
    const auto *problems = rail.find<QLabel>(u"libraryProblems"_s);
    QVERIFY(problems->isVisible());
    QCOMPARE(problems->text(), u"1 library file not read: fix or remove it in the library folder."_s);
    QVERIFY2(problems->toolTip().startsWith(u"macro.json: "_s), qPrintable(problems->toolTip()));
}

// SCR-LIB-01 E3: each card gets a picture of its part, drawn beside the window.
void LibraryRailTest::cardsGetPictures() {
    Rail rail;
    rail.search()->setText(u"608"_s);
    QCOMPARE(rail.cards()->count(), 1);
    const int drawn = rail.drawn(0);
    const auto pixels = rail.cards()->item(0)->icon().pixmap(rail.cards()->iconSize()).size();
    QVERIFY2(drawn > pixels.width() * pixels.height() / 5, qPrintable(QString::number(drawn)));
}

QTEST_MAIN(LibraryRailTest)
#include "library_rail_test.moc"
