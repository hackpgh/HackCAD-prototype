// The space library on the rail (SCR-LIB-01 E8, S4, S5; R-LIB-007 TC-2, V1) and the review of requests (DLG-LIB-04, R-LIB-008).
#include "library_details.h"
#include "library_rail.h"
#include "library_review.h"
#include "project.h"
#include "project_types.h"
#include "settings.h"
#include "sketch_command.h"

#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QAbstractButton>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// A part of the built-in library under another ID, name and version, as a space part.
QByteArray spacePart(const QString &id, const QString &name, const QString &version = u"1.0.0"_s) {
    QFile file(u"" HACKCAD_DATA "/library/disc-magnet.json"_s);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    auto part = QJsonDocument::fromJson(file.readAll()).object();
    part[u"id"_s] = id;
    part[u"name"_s] = name;
    part[u"version"_s] = version;
    return QJsonDocument(part).toJson();
}

// A rail beside no window with a space folder of the test, which the member may write to and so is its admin (R-LIB-008 C2).
struct Space {
    QTemporaryDir folder;
    QString space = QDir(folder.path()).filePath(u"space"_s);
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    ProjectTypes types{settings};
    Project project;
    std::unique_ptr<LibraryRail> rail;

    Space() {
        const QDir profile(QDir(folder.path()).filePath(u"profile"_s));
        QDir().mkpath(profile.filePath(u"library"_s));
        QDir().mkpath(QDir(space).filePath(u"library"_s));
        write(QDir(space).filePath(u"library/space-magnet.json"_s), spacePart(u"space-magnet"_s, u"Space magnet"_s));
        write(QDir(space).filePath(u"library/space-washer.json"_s), spacePart(u"space-washer"_s, u"Space washer"_s));
        settings.setProfileFolder(profile.path());
        settings.setSpaceFolder(space);
        project.create(Project::Start{u"print3d"_s, u"box"_s, {}, {}});
        rail = std::make_unique<LibraryRail>(project, types, settings);
        rail->resize(320, 700);
        rail->showShelves({});
        rail->show();
        waitForRead();
    }
    void waitForRead() {
        QVERIFY(QTest::qWaitFor([this] { return !rail->isReading(); }, 20000));
        QVERIFY(rail->parts());
    }
    static void write(const QString &path, const QByteArray &text) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    }
    template <typename T = QWidget> T *find(const QString &name) const { return rail->findChild<T *>(name); }
    QStringList cards(const QString &text) const {
        rail->findChild<QLineEdit *>(u"SCR-LIB-01.E1"_s)->setText(text);
        QStringList names;
        const auto *list = find<QListWidget>(u"SCR-LIB-01.E3"_s);
        for (int i = 0; list->isVisible() && i < list->count(); ++i)
            names << list->item(i)->text().section(u'\n', 0, 0);
        return names;
    }
    QString origin(const QString &id) const { return rail->parts()->part(id) ? rail->parts()->part(id)->origin : QString(); }
};

} // namespace

class LibrarySpaceTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void aSpaceThatIsGoneKeepsItsList();
    void chipsChooseTheLibrariesShown();
    void theAdminReviewsARequest();
    void anEarlierVersionComesBack();
};

// R-LIB-007 TC-2, V1, SCR-LIB-01 S4: the space folder goes away while HackCAD runs; the rail says the space library is offline,
// still lists its parts from the local copy, and a project that uses two of them stays complete.
void LibrarySpaceTest::aSpaceThatIsGoneKeepsItsList() {
    Space space;
    QCOMPARE(space.origin(u"space-magnet"_s), u"space"_s);
    for (const auto *id : {"space-magnet", "space-washer"}) {
        const auto file = space.rail->parts()->file(QString::fromLatin1(id));
        QVERIFY(space.project.execute(commandText(u"insert_part"_s, {{u"file"_s, file}, {u"as"_s, u"part"_s}}, newId())));
    }
    QVERIFY(!space.find(u"spaceOffline"_s)->isVisible());

    QVERIFY(QDir(space.space).removeRecursively());
    space.rail->readLibrary();
    space.waitForRead();
    QVERIFY(space.find(u"spaceOffline"_s)->isVisible());
    const auto shown = space.cards(u"space"_s);
    QVERIFY(shown.contains(u"Space magnet"_s) && shown.contains(u"Space washer"_s));
    QCOMPARE(space.origin(u"space-washer"_s), u"space"_s);
    const auto view = space.project.query(u"inserted_parts"_s);
    QVERIFY(view);
    QCOMPARE(QJsonDocument::fromJson(*view).object()[u"parts"_s].toArray().size(), 2); // kept in the project (#56)

    QDir().mkpath(QDir(space.space).filePath(u"library"_s)); // Retry once it is back
    for (auto *button : space.find(u"spaceOffline"_s)->findChildren<QPushButton *>())
        button->click();
    space.waitForRead();
    QVERIFY(!space.find(u"spaceOffline"_s)->isVisible());
}

// SCR-LIB-01 E8: each chip shows or hides the parts of one library.
void LibrarySpaceTest::chipsChooseTheLibrariesShown() {
    Space space;
    QVERIFY(space.cards(u"magnet"_s).contains(u"Space magnet"_s));
    QVERIFY(space.cards(u"magnet"_s).contains(u"Disc magnet"_s));
    space.find<QAbstractButton>(u"originSpace"_s)->click();
    QCOMPARE(space.cards(u"magnet"_s).contains(u"Space magnet"_s), false);
    QVERIFY(space.cards(u"magnet"_s).contains(u"Disc magnet"_s));
    space.find<QAbstractButton>(u"originBuiltIn"_s)->click();
    QVERIFY(space.cards(u"magnet"_s).isEmpty());
}

// R-LIB-008 C1, C3, C4, DLG-LIB-04 I1, E1 to E4, S1, SCR-LIB-01 S5: a part sent to the space waits for its owner and the admin; a
// return needs a reason; the approved part is on the shelf; the badge then goes.
void LibrarySpaceTest::theAdminReviewsARequest() {
    Space space;
    auto *badge = space.find<QAbstractButton>(u"DLG-LIB-04.I1"_s);
    QVERIFY(badge->isVisible()); // the admin's way to the review, and to "Ask for approval", even with nothing waiting
    QCOMPARE(badge->text(), u"0"_s);
    space.rail->changeSpace({{u"do"_s, u"send"_s}, {u"file"_s, QString::fromUtf8(spacePart(u"bin-6x4"_s, u"Bin 6 x 4"_s))}});
    space.waitForRead();
    QVERIFY(space.find(u"spaceRefusal"_s)->isHidden());
    QVERIFY(badge->isVisible());
    QCOMPARE(badge->text(), u"1"_s);
    QCOMPARE(space.find<QLabel>(u"spaceSent"_s)->text(), u"Bin 6 x 4: Waiting for approval"_s);
    QVERIFY(!space.cards(u"bin"_s).contains(u"Bin 6 x 4"_s)); // not on a shelf yet

    badge->click();
    auto *review = space.rail->review();
    QVERIFY(review && review->isVisible());
    auto *list = review->findChild<QListWidget *>(u"DLG-LIB-04.E1"_s);
    QCOMPARE(list->count(), 1);
    QVERIFY(list->item(0)->text().startsWith(u"Bin 6 x 4\n"_s));
    QVERIFY(review->findChild<QCheckBox *>()->isChecked()); // Ask for approval, on by default (C6)
    QPushButton *returning = nullptr, *approve = nullptr;
    for (auto *button : review->findChildren<QPushButton *>()) {
        if (button->text() == u"Return with reason"_s)
            returning = button;
        if (button->text() == u"Approve"_s)
            approve = button;
    }
    QVERIFY(returning && approve);
    QVERIFY(!returning->isEnabled()); // not without a reason (C3)
    QVERIFY(approve->isEnabled());
    QVERIFY(review->findChild<QTreeWidget *>(u"DLG-LIB-04.E3"_s)->topLevelItemCount() > 0);
    QVERIFY(QTest::qWaitFor([review] { return !review->isDrawing(); }, 20000));

    approve->click();
    space.waitForRead();
    QVERIFY(space.cards(u"bin"_s).contains(u"Bin 6 x 4"_s));
    QCOMPARE(space.origin(u"bin-6x4"_s), u"space"_s);
    QCOMPARE(badge->text(), u"0"_s);
    QCOMPARE(list->count(), 0);
    QVERIFY(review->findChild<QLabel *>(u"reviewEmpty"_s)->isVisible()); // S1
    QVERIFY(!space.find<QLabel>(u"spaceSent"_s)->isVisible());
    review->close();
}

// R-LIB-008 C7, SCR-LIB-01 E4: a version that a newer one replaced is kept, and the admin brings it back from the part's details.
void LibrarySpaceTest::anEarlierVersionComesBack() {
    Space space;
    space.rail->changeSpace({{u"do"_s, u"send"_s}, {u"file"_s, QString::fromUtf8(spacePart(u"space-magnet"_s, u"Space magnet"_s, u"2.0.0"_s))}});
    space.waitForRead();
    space.rail->changeSpace({{u"do"_s, u"approve"_s}, {u"id"_s, u"space-magnet"_s}});
    space.waitForRead();
    QCOMPARE(space.rail->parts()->part(u"space-magnet"_s)->version, u"2.0.0"_s);

    space.cards(u"space magnet"_s);
    auto *cards = space.find<QListWidget>(u"SCR-LIB-01.E3"_s);
    QVERIFY(cards->count() > 0);
    emit cards->itemActivated(cards->item(0));
    auto *bringBack = space.find<QPushButton>(u"libraryBringBack"_s);
    QVERIFY(bringBack && bringBack->isVisible());
    QCOMPARE(bringBack->text(), u"Bring back version 1.0.0"_s);
    bringBack->click();
    space.waitForRead();
    QVERIFY(QTest::qWaitFor([&space] { return space.rail->parts()->part(u"space-magnet"_s)->version == u"1.0.0"_s; }, 20000));
}

QTEST_MAIN(LibrarySpaceTest)
#include "library_space_test.moc"
