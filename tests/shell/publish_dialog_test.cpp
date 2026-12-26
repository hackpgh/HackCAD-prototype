// Publish as template (DLG-LIB-01, R-LIB-009 TC-3): a size that does not build, a name another member has, a space library that
// cannot be written; and the project stays as it is. Then a suggestion to a shared part, from the member to its owner (R-LIB-010,
// SCR-LIB-01.E6, DLG-LIB-04.E5).
#include "library_review.h"
#include "left_behind.h"
#include "library_rail.h"
#include "project.h"
#include "project_types.h"
#include "publish_dialog.h"
#include "settings.h"

#include <QAbstractButton>
#include <QComboBox>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// A rail of a space folder of the test that asks for approval, and a project with a bin: units_x cells wide and units_h units of unit_h high.
struct Bin {
    QTemporaryDir folder;
    QString space = QDir(folder.path()).filePath(u"space"_s);
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    ProjectTypes types{settings};
    Project project;
    std::unique_ptr<LibraryRail> rail;

    explicit Bin(bool readOnly = false) {
        const QDir profile(QDir(folder.path()).filePath(u"profile"_s));
        QDir().mkpath(profile.filePath(u"library"_s));
        QDir().mkpath(QDir(space).filePath(u"library"_s));
        write(QDir(space).filePath(u"library/other-bin.json"_s), sharedPart(u"other-bin"_s, u"Other bin"_s, u"Ana"_s));
        write(QDir(space).filePath(u"library/approval.settings"_s), R"({"askForApproval": true})");
        if (readOnly) {
            QFile::setPermissions(QDir(space).filePath(u"library"_s), QFile::ReadOwner | QFile::ExeOwner);
            QFile::setPermissions(space, QFile::ReadOwner | QFile::ExeOwner);
        }
        settings.setProfileFolder(profile.path());
        settings.setSpaceFolder(space);
        project.create(Project::Start{u"print3d"_s, u"box"_s, {}, {}});
        QVERIFY(runCommand(project, "add_parameter", R"({"name":"units_x","formula":"2","kind":"number"})"));
        QVERIFY(runCommand(project, "add_parameter", R"({"name":"units_h","formula":"3","kind":"number"})"));
        QVERIFY(runCommand(project, "add_parameter", R"({"name":"unit_h","formula":"7 mm","kind":"length"})"));
        QVERIFY(runCommand(project, "create_part", R"({"name":"Bin"})"));
        QVERIFY(runCommand(project, "add_extrude",
                           R"({"part":"part-1","width":"units_x * 42 - 0.5","depth":"41.5","distance":"units_h * unit_h"})"));
        rail = std::make_unique<LibraryRail>(project, types, settings);
        rail->showShelves({});
        QVERIFY(QTest::qWaitFor([this] { return !rail->isReading() && rail->parts(); }, 20000));
    }
    ~Bin() {
        QFile::setPermissions(space, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QFile::setPermissions(QDir(space).filePath(u"library"_s), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }
    static void write(const QString &path, const QByteArray &text) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    }
    // The built-in disc magnet under another ID and name, published by someone.
    static QByteArray sharedPart(const QString &id, const QString &name, const QString &owner) {
        QFile file(u"" HACKCAD_DATA "/library/disc-magnet.json"_s);
        if (!file.open(QIODevice::ReadOnly))
            return {};
        auto part = QJsonDocument::fromJson(file.readAll()).object();
        part[u"id"_s] = id;
        part[u"name"_s] = name;
        part[u"version"_s] = u"1"_s;
        auto metadata = part[u"metadata"_s].toObject();
        metadata[u"owner"_s] = owner;
        part[u"metadata"_s] = metadata;
        return QJsonDocument(part).toJson();
    }
};

// The dialog, once it has built what it shows.
struct Dialog {
    PublishDialog dialog;
    explicit Dialog(Bin &bin) : dialog(bin.project, *bin.rail) {
        dialog.show();
        built();
    }
    void built() { QVERIFY(QTest::qWaitFor([this] { return !dialog.isBuilding(); }, 20000)); }
    template <typename T = QWidget> T *find(const QString &name) const {
        auto *found = dialog.findChild<T *>(name);
        if (!found)
            qWarning() << "no" << name;
        return found;
    }
    QPushButton *publish() const { return find<QPushButton>(u"DLG-LIB-01.E9"_s); }
    // Ticks a parameter as a setting others may change (E3).
    void open(const QString &name) {
        auto *table = find<QTableWidget>(u"DLG-LIB-01.E3"_s);
        for (int row = 0; row < table->rowCount(); ++row)
            if (table->item(row, 0)->text() == name)
                table->item(row, 0)->setCheckState(Qt::Checked);
        built();
    }
    // The column of a heading in the sizes (E4).
    int column(const QString &heading) const {
        auto *table = find<QTableWidget>(u"DLG-LIB-01.E4"_s);
        for (int i = 0; i < table->columnCount(); ++i)
            if (table->horizontalHeaderItem(i)->text() == heading)
                return i;
        return -1;
    }
};

} // namespace

class PublishDialogTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QStandardPaths::setTestModeEnabled(true);
        qputenv("USER", "Ben");
        qputenv("USERNAME", "Ben");
    }

    void aSizeThatFailsKeepsPublishOff();
    void aNameOfAnotherOwnerIsRefused();
    void aSpaceThatCannotBeWrittenOffersMyLibrary();
    void aSuggestionReachesTheOwner();
    void myOwnPartTakesNoSuggestion();
};

// R-LIB-009 TC-3, C4, DLG-LIB-01 S2: a size with units_h = 0 does not build; its row is red and Publish is off until it builds.
void PublishDialogTest::aSizeThatFailsKeepsPublishOff() {
    Bin bin;
    QSignalSpy changed(&bin.project, &Project::changed);
    Dialog dialog(bin);
    QVERIFY(dialog.publish()->isEnabled()); // the part as it is, everything locked, builds (S1)
    QVERIFY(dialog.find(u"noParameters"_s)->isHidden());
    dialog.open(u"units_h"_s);
    auto *sizes = dialog.find<QTableWidget>(u"DLG-LIB-01.E4"_s);
    dialog.find<QPushButton>(u"addSize"_s)->click();
    dialog.find<QPushButton>(u"addSize"_s)->click();
    dialog.built();
    QCOMPARE(sizes->rowCount(), 2);
    const int units = dialog.column(u"units_h"_s), status = sizes->columnCount() - 1;
    QVERIFY(units > 0);
    sizes->item(1, units)->setText(u"0"_s);
    dialog.built();
    QVERIFY(!sizes->item(1, status)->data(Qt::UserRole).toString().isEmpty()); // the failing step
    QCOMPARE(sizes->item(1, status)->text(), u"Does not build"_s); // E4
    QVERIFY(sizes->item(0, status)->data(Qt::UserRole).toString().isEmpty());
    QCOMPARE(sizes->item(1, status)->background().color().red() > sizes->item(1, status)->background().color().green(), true);
    QVERIFY(!dialog.publish()->isEnabled());

    sizes->item(1, units)->setText(u"4"_s);
    dialog.built();
    QVERIFY(sizes->item(1, status)->data(Qt::UserRole).toString().isEmpty());
    QVERIFY(dialog.publish()->isEnabled());
    QCOMPARE(dialog.publish()->text(), u"Send for approval"_s); // E9: the space asks for approval
    QCOMPARE(changed.count(), 0);
}

// R-LIB-009 TC-3, C6, DLG-LIB-01 S3: Ana has a part of that name in the space library; Ben may not publish one so named.
void PublishDialogTest::aNameOfAnotherOwnerIsRefused() {
    Bin bin;
    QSignalSpy changed(&bin.project, &Project::changed);
    Dialog dialog(bin);
    dialog.find<QLineEdit>(u"templateName"_s)->setText(u"Other bin"_s);
    dialog.built();
    QVERIFY(dialog.find(u"templateTaken"_s)->isVisible());
    QVERIFY(dialog.find<QLabel>(u"templateTaken"_s)->text().contains(u"Ana"_s));
    QVERIFY(!dialog.publish()->isEnabled());

    dialog.find<QLineEdit>(u"templateName"_s)->setText(u"Ben's bin"_s);
    dialog.built();
    QVERIFY(dialog.find(u"templateTaken"_s)->isHidden());
    QVERIFY(dialog.publish()->isEnabled());
    dialog.publish()->click();
    QVERIFY(QTest::qWaitFor([&bin] { return !bin.rail->isReading(); }, 20000));
    QVERIFY(dialog.find<QLabel>(u"publishResult"_s)->text().contains(u"approval"_s));
    QCOMPARE(changed.count(), 0); // C7
}

// R-LIB-009 TC-3, C7, DLG-LIB-01 S4: the space folder cannot be written; My library is offered, and the part goes there.
void PublishDialogTest::aSpaceThatCannotBeWrittenOffersMyLibrary() {
    Bin bin(true);
    if (QFile file(QDir(bin.space).filePath(u"probe"_s)); file.open(QIODevice::WriteOnly))
        QSKIP("This account writes to folders without write access.");
    QVERIFY(!bin.rail->parts()->space().mayPublish);
    QSignalSpy changed(&bin.project, &Project::changed);
    const auto undo = bin.project.undoStep();
    Dialog dialog(bin);
    QVERIFY(!dialog.find(u"librarySpace"_s)->isEnabled());
    QVERIFY(dialog.find<QRadioButton>(u"libraryMine"_s)->isChecked());
    QVERIFY(dialog.find(u"spaceReadOnly"_s)->isVisible());
    QCOMPARE(dialog.publish()->text(), u"Publish"_s);
    dialog.publish()->click();
    QVERIFY(QTest::qWaitFor([&bin] { return !bin.rail->isReading(); }, 20000));
    QVERIFY(bin.rail->parts()->part(u"bin"_s));
    QCOMPARE(bin.rail->parts()->part(u"bin"_s)->origin, u"member"_s);
    QCOMPARE(changed.count(), 0);
    QCOMPARE(bin.project.undoStep().has_value(), undo.has_value());
}

namespace {

// Opens the details of a part through the rail's search, as a click on its card does.
void openDetails(LibraryRail &rail, const QString &name) {
    rail.findChild<QLineEdit *>(u"SCR-LIB-01.E1"_s)->setText(name);
    auto *cards = rail.findChild<QListWidget *>(u"SCR-LIB-01.E3"_s);
    QVERIFY(cards->count() > 0);
    emit cards->itemActivated(cards->item(0));
}

// Runs as another member until it ends.
struct Member {
    explicit Member(const char *name) { qputenv("USER", name); }
    ~Member() { qputenv("USER", "Ben"); }
};

} // namespace

// R-LIB-010 C1, C2, C3, SCR-LIB-01.E6, DLG-LIB-04.E5: Ben sees who shares Ana's bin and sends her a suggestion with his bin as the
// changed copy; Ana sees it counted on the badge, takes the copy over as a project of her own, and closes it with a reply.
void PublishDialogTest::aSuggestionReachesTheOwner() {
    Bin bin;
    QSignalSpy changed(&bin.project, &Project::changed);
    openDetails(*bin.rail, u"Other bin"_s);
    QCOMPARE(bin.rail->findChild<QLabel *>(u"libraryOwner"_s)->text(), u"Shared by Ana"_s); // C1
    auto *suggest = bin.rail->findChild<QPushButton *>(u"librarySuggest"_s);
    QVERIFY(suggest->isEnabled());
    suggest->click();
    auto *send = bin.rail->findChild<QPushButton *>(u"suggestSend"_s);
    QVERIFY(!send->isEnabled()); // not without a text
    bin.rail->findChild<QPlainTextEdit *>(u"suggestText"_s)->setPlainText(u"Make it a cell deeper"_s);
    auto *copy = bin.rail->findChild<QComboBox *>(u"suggestCopy"_s);
    QCOMPARE(copy->itemText(0), u"None"_s);
    QVERIFY(copy->findText(u"Bin"_s) > 0);
    copy->setCurrentIndex(copy->findText(u"Bin"_s));
    send->click();
    QVERIFY(QTest::qWaitFor([&bin] { return !bin.rail->isReading(); }, 20000));
    QVERIFY(bin.rail->findChild<QLabel *>(u"spaceRefusal"_s)->isHidden());
    const QDir stored(QDir(bin.space).filePath(u"library-suggestions/other-bin"_s)); // C2
    QVERIFY(stored.exists(u"1.suggestion.json"_s));
    QVERIFY(stored.exists(u"1.part.json"_s));
    suggest->click(); // and one with no copy
    bin.rail->findChild<QPlainTextEdit *>(u"suggestText"_s)->setPlainText(u"A label slot would help"_s);
    copy->setCurrentIndex(0);
    send->click();
    QVERIFY(QTest::qWaitFor([&bin] { return !bin.rail->isReading(); }, 20000));
    QVERIFY(stored.exists(u"2.suggestion.json"_s));
    QVERIFY(!stored.exists(u"2.part.json"_s));
    QCOMPARE(changed.count(), 0);

    Member ana("Ana");
    bin.rail->readLibrary();
    QVERIFY(QTest::qWaitFor([&bin] { return !bin.rail->isReading(); }, 20000));
    auto *badge = bin.rail->findChild<QAbstractButton *>(u"DLG-LIB-04.I1"_s);
    QVERIFY(!badge->isHidden()); // C3: the open suggestions, counted
    QVERIFY(badge->toolTip().contains(u"2 suggestions to your parts"_s));
    badge->click();
    auto *review = bin.rail->review();
    QVERIFY(review);
    auto *list = review->findChild<QListWidget *>(u"suggestionList"_s);
    QCOMPARE(list->count(), 2);
    QVERIFY(list->item(0)->text().startsWith(u"Other bin · Ben"_s));
    list->setCurrentRow(0);
    QCOMPARE(review->findChild<QPlainTextEdit *>(u"suggestionText"_s)->toPlainText(), u"Make it a cell deeper"_s);
    QSignalSpy wanted(bin.rail.get(), &LibraryRail::projectWanted);
    auto *takeOver = review->findChild<QPushButton *>(u"suggestionTakeOver"_s);
    QVERIFY(takeOver->isEnabled());
    takeOver->click();
    QVERIFY(QTest::qWaitFor([&bin] { return !bin.rail->isReading(); }, 20000));
    QCOMPARE(wanted.count(), 1);
    QVERIFY(QFile::exists(wanted.at(0).at(0).toString())); // the copy, as a project to open
    QCOMPARE(list->count(), 1); // taken over, so no longer open
    QCOMPARE(review->findChild<QPlainTextEdit *>(u"suggestionText"_s)->toPlainText(), u"A label slot would help"_s);
    QVERIFY(!takeOver->isEnabled()); // no copy came with it

    auto *close = review->findChild<QPushButton *>(u"suggestionClose"_s);
    QVERIFY(!close->isEnabled()); // not without a reply
    review->findChild<QLineEdit *>(u"suggestionReply"_s)->setText(u"Done in version 2, thanks"_s);
    QVERIFY(close->isEnabled());
    close->click();
    QVERIFY(QTest::qWaitFor([&bin] { return !bin.rail->isReading(); }, 20000));
    QCOMPARE(list->count(), 0);
    QVERIFY(badge->isHidden()); // I1: nothing waits any more
    review->close();
    QCOMPARE(changed.count(), 0);
}

// SCR-LIB-01.E6: a member does not suggest a change to a part of their own.
void PublishDialogTest::myOwnPartTakesNoSuggestion() {
    Bin bin;
    Member ana("Ana");
    bin.rail->readLibrary();
    QVERIFY(QTest::qWaitFor([&bin] { return !bin.rail->isReading(); }, 20000));
    openDetails(*bin.rail, u"Other bin"_s);
    QCOMPARE(bin.rail->findChild<QLabel *>(u"libraryOwner"_s)->text(), u"Shared by Ana"_s);
    auto *suggest = bin.rail->findChild<QPushButton *>(u"librarySuggest"_s);
    QVERIFY(!suggest->isEnabled());
    QVERIFY(!suggest->toolTip().isEmpty()); // says why
}

QTEST_MAIN(PublishDialogTest)
#include "publish_dialog_test.moc"
