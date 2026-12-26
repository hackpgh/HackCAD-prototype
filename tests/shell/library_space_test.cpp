// The space library on the rail (SCR-LIB-01 E8, S4, S5; R-LIB-007 TC-2, V1), the review of requests (DLG-LIB-04, R-LIB-008) and
// "Ask for approval" in the settings (DLG-SHELL-03 E8).
#include "left_behind.h"
#include "library_details.h"
#include "library_rail.h"
#include "library_review.h"
#include "project.h"
#include "project_types.h"
#include "publish_dialog.h"
#include "settings.h"
#include "settings_dialog.h"
#include "sketch_command.h"

#include <QCheckBox>
#include <QDir>
#include <QElapsedTimer>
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

#ifndef Q_OS_WIN
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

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
    // Turns approval on, which is off until somebody does (R-LIB-008 C6).
    void askForApproval() {
        rail->changeSpace({{u"do"_s, u"askForApproval"_s}, {u"ask"_s, true}});
        waitForRead();
        QVERIFY(rail->parts()->space().askForApproval);
    }
    QByteArray stored() const {
        QFile file(QDir(space).filePath(u"library/approval.settings"_s));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }
    // Who may not write to the approved folder is no admin (C2); false where permissions keep nobody out.
    bool letWrite(bool allowed) const {
        const auto shelf = QDir(space).filePath(u"library"_s);
        QFile::setPermissions(shelf, allowed ? QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner : QFile::ReadOwner | QFile::ExeOwner);
        QFile probe(QDir(shelf).filePath(u"probe"_s));
        return probe.open(QIODevice::WriteOnly) == allowed && (!allowed || probe.remove());
    }
    ~Space() { letWrite(true); }
    QString origin(const QString &id) const { return rail->parts()->part(id) ? rail->parts()->part(id)->origin : QString(); }
};

// The settings opened on the page "Files", where approval is switched.
struct FilesPage {
    SettingsDialog dialog;
    QCheckBox *ask = nullptr;
    explicit FilesPage(Space &space) : dialog(space.settings, space.types) {
        dialog.findChild<QListWidget *>(u"settingsPages"_s)->setCurrentRow(3);
        dialog.show();
        ask = dialog.findChild<QCheckBox *>(u"askForApproval"_s);
        QVERIFY(ask);
        QVERIFY(ask->isVisible());
    }
};

const QString NOT_THE_ADMIN = u"Only an admin of the space library can change this"_s;

} // namespace

class LibrarySpaceTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void aSpaceThatIsGoneKeepsItsList();
    void chipsChooseTheLibrariesShown();
    void theAdminReviewsARequest();
    void anEarlierVersionComesBack();
    void approvalIsSwitchedInTheSettings();
    void aChoiceOutlivesTheDialog();
    void aRefusedChoiceIsTakenBack();
    void withoutASpaceApprovalCannotBeChosen();
    void aSpaceThatDoesNotAnswerKeepsNobodyWaiting();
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
    QVERIFY(!badge->isVisible()); // I1: only while something waits
    space.askForApproval();
    QVERIFY(!badge->isVisible());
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
    QVERIFY(!review->findChild<QCheckBox *>()); // Ask for approval is in the settings (E4)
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
    QVERIFY(!badge->isVisible());
    QCOMPARE(list->count(), 0);
    QVERIFY(review->findChild<QLabel *>(u"reviewEmpty"_s)->isVisible()); // S1
    QVERIFY(!space.find<QLabel>(u"spaceSent"_s)->isVisible());
    review->close();
}

// R-LIB-008 C7, SCR-LIB-01 E4: a version that a newer one replaced is kept, and the admin brings it back from the part's details.
void LibrarySpaceTest::anEarlierVersionComesBack() {
    Space space;
    space.askForApproval();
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

// R-LIB-008 TC-4 (C8), DLG-SHELL-03 E8, DLG-LIB-04 I1: the admin switches approval on in the settings; a member who may not write to
// the approved folder sees it as it is set; what the member publishes then waits, with the badge, until the admin approves it.
void LibrarySpaceTest::approvalIsSwitchedInTheSettings() {
    Space space;
    auto *badge = space.find<QAbstractButton>(u"DLG-LIB-04.I1"_s);
    {
        FilesPage page(space);
        QVERIFY(page.ask);
        QCOMPARE(page.ask->text(), u"Ask for approval"_s);
        page.dialog.showSetting(u"askForApproval"_s); // as the command search does
        QTRY_VERIFY(page.ask->isEnabled());
        QCOMPARE(page.dialog.focusWidget(), page.ask);
        QVERIFY(!page.ask->isChecked()); // not at first
        QVERIFY(page.ask->accessibleDescription().contains(u"everyone who uses this space folder"_s));
        page.ask->click();
        QTRY_VERIFY(space.stored().contains("true")); // at once, without a Save button
        QVERIFY(page.ask->isChecked());
        QTRY_VERIFY(space.rail->parts()->space().askForApproval); // and the rail knows
    }
    QVERIFY(!badge->isVisible());

    if (!space.letWrite(false))
        QSKIP("This account writes to folders without write access.");
    space.rail->readLibrary();
    space.waitForRead();
    {
        const FilesPage page(space);
        QTRY_COMPARE(page.ask->toolTip(), NOT_THE_ADMIN);
        QVERIFY(page.ask->isChecked());
        QVERIFY(!page.ask->isEnabled());
    }
    QVERIFY(runCommand(space.project, "create_part", R"({"name":"Bin"})"));
    QVERIFY(runCommand(space.project, "add_extrude", R"({"part":"part-1","width":"40","depth":"40","distance":"20"})"));
    {
        PublishDialog publishing(space.project, *space.rail);
        publishing.show();
        QTRY_VERIFY_WITH_TIMEOUT(!publishing.isBuilding(), 20000);
        auto *publish = publishing.findChild<QPushButton *>(u"DLG-LIB-01.E9"_s);
        QCOMPARE(publish->text(), u"Send for approval"_s);
        QVERIFY(publish->isEnabled());
        publish->click();
        space.waitForRead();
    }
    QCOMPARE(space.rail->parts()->space().requests.size(), 1);
    QVERIFY(!badge->isVisible()); // it is not the member's to approve

    QVERIFY(space.letWrite(true));
    space.rail->readLibrary();
    space.waitForRead();
    QVERIFY(badge->isVisible());
    QCOMPARE(badge->text(), u"1"_s);
    badge->click();
    auto *review = space.rail->review();
    for (auto *button : review->findChildren<QPushButton *>())
        if (button->text() == u"Approve"_s)
            button->click();
    space.waitForRead();
    QVERIFY(!badge->isVisible());
    QCOMPARE(space.origin(u"bin"_s), u"space"_s);
    review->close();
}

// DLG-SHELL-03 I2: a choice counts also when the settings are closed right after it, and the last of two quick ones stays.
void LibrarySpaceTest::aChoiceOutlivesTheDialog() {
    Space space;
    {
        const FilesPage page(space);
        QVERIFY(page.ask);
        QTRY_VERIFY(page.ask->isEnabled());
        page.ask->click();
    }
    QTRY_VERIFY(space.rail->parts()->space().askForApproval);
    {
        const FilesPage page(space);
        QTRY_VERIFY(page.ask->isEnabled());
        QVERIFY(page.ask->isChecked());
        for (int i = 0; i < 3; ++i) // off, on, off
            page.ask->click();
        QVERIFY(!page.ask->isChecked());
    }
    QTRY_VERIFY(space.stored().contains("false"));
    QTRY_VERIFY(!space.rail->parts()->space().askForApproval);
}

// The folder's permissions were changed meanwhile: the box shows again what is stored, and the reason is said.
void LibrarySpaceTest::aRefusedChoiceIsTakenBack() {
    Space space;
    const FilesPage page(space);
    QVERIFY(page.ask);
    QTRY_VERIFY(page.ask->isEnabled());
    const auto *refusal = page.dialog.findChild<QLabel *>(u"approvalRefusal"_s);
    QVERIFY(refusal && !refusal->isVisible());
    if (!space.letWrite(false))
        QSKIP("This account writes to folders without write access.");
    page.ask->click();
    QTRY_VERIFY(refusal->isVisible());
    QVERIFY(refusal->text().contains(u"Only an admin of the space may do this"_s));
    QTRY_VERIFY(!page.ask->isEnabled());
    QVERIFY(!page.ask->isChecked());
    QCOMPARE(page.ask->toolTip(), NOT_THE_ADMIN);
}

// DLG-SHELL-03 E8: without a space folder, or while it cannot be reached, there is nothing to switch; the tip says why. The box
// follows the folder.
void LibrarySpaceTest::withoutASpaceApprovalCannotBeChosen() {
    Space space;
    space.askForApproval();
    const FilesPage page(space);
    QVERIFY(page.ask);
    QTRY_VERIFY(page.ask->isEnabled());
    QVERIFY(page.ask->isChecked());
    space.settings.setSpaceFolder({});
    QVERIFY(!page.ask->isEnabled());
    QVERIFY(!page.ask->isChecked());
    QCOMPARE(page.ask->toolTip(), u"Choose a space folder first"_s);
    space.settings.setSpaceFolder(QDir(space.folder.path()).filePath(u"unplugged drive"_s));
    QVERIFY(!page.ask->isEnabled());
    QTRY_COMPARE(page.ask->toolTip(), u"The space folder can't be reached"_s);
    QVERIFY(!page.ask->isEnabled());
    QCOMPARE(space.find<QAbstractButton>(u"originSpace"_s)->isEnabled(), true);
    space.settings.setSpaceFolder({});
    space.waitForRead();
    QCOMPARE(space.find<QAbstractButton>(u"originSpace"_s)->toolTip(), u"No space folder is chosen: Settings > Files"_s); // SCR-LIB-01 E8
}

// A network drive that is gone may not say so, but let everybody wait: neither the settings nor the end of HackCAD do.
void LibrarySpaceTest::aSpaceThatDoesNotAnswerKeepsNobodyWaiting() {
#ifdef Q_OS_WIN
    QSKIP("A file that never answers is only made on macOS and Linux");
#else
    const QTemporaryDir folder;
    const auto drive = QDir(folder.path()).filePath(u"space"_s), pipe = QDir(drive).filePath(u"library/approval.settings"_s);
    QVERIFY(QDir().mkpath(QDir(drive).filePath(u"library"_s)));
    QCOMPARE(mkfifo(QFile::encodeName(pipe).constData(), 0600), 0); // who opens it waits until somebody writes into it
    QElapsedTimer waited;
    {
        Settings settings(QDir(folder.path()).filePath(u"settings.json"_s));
        settings.setSpaceFolder(drive);
        ProjectTypes types(settings);
        QTRY_VERIFY(!types.isReading());
        waited.start();
        {
            SettingsDialog dialog(settings, types);
            dialog.show();
            const auto *ask = dialog.findChild<QCheckBox *>(u"askForApproval"_s);
            QVERIFY(ask);
            QVERIFY2(waited.elapsed() < 2000, "Opening the settings waits for the folder");
            QVERIFY(!ask->isEnabled());
            QCOMPARE(ask->toolTip(), u"The space folder has not answered yet"_s);
            QTRY_COMPARE_WITH_TIMEOUT(ask->toolTip(), u"The space folder can't be reached"_s, 15000);
            QVERIFY(!ask->isEnabled());
            waited.restart();
        }
        QVERIFY2(waited.elapsed() < 1000, "Closing the settings waits for the folder");
        QTRY_VERIFY(!types.isReading());
        waited.restart();
    }
    QVERIFY2(waited.elapsed() < 1000, "Closing HackCAD waits for the folder");
    for (int i = 0; i < 20; ++i) { // lets each thread that waits for it go on and end
        if (const int end = open(QFile::encodeName(pipe).constData(), O_WRONLY | O_NONBLOCK); end >= 0)
            close(end);
        QTest::qWait(10);
    }
#endif
}

QTEST_MAIN(LibrarySpaceTest)
#include "library_space_test.moc"
