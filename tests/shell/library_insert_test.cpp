// Inserting a library part from the rail (SCR-LIB-02 E1 to E3, E8, S4, S5; R-LIB-004 C1, C3 to C6; UXR-LIB-002).
#include "library_details.h"
#include "library_rail.h"
#include "model_tree.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QAction>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

#include <memory>

using namespace Qt::StringLiterals;

namespace {

// A project for printing with a block, and the window's library read.
struct Inserting : Opened {
    Inserting() : Opened({}, {1500, 900}) {
        runCommand(project, "create_part", R"({"name":"Base"})");
        runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})");
        [&] {
            QVERIFY(rebuilt(project));
            QVERIFY(QTest::qWaitFor([this] { return !rail().isReading(); }, 20000));
            QVERIFY(rail().parts());
        }();
    }
    LibraryRail &rail() { return *window.findChild<LibraryRail *>(); }
    LibraryDetails &details() { return *window.findChild<LibraryDetails *>(u"SCR-LIB-01.E4"_s); }
    QComboBox &mode() { return *details().findChild<QComboBox *>(u"libraryMode"_s); }
    QString line() { return details().findChild<QLabel *>(u"libraryModeLine"_s)->text(); }
    QTreeWidget &parts() { return *window.findChild<QTreeWidget *>(u"parts"_s); }
    QTreeWidgetItem *row(const QString &id) {
        for (auto *item : parts().findItems(u"*"_s, Qt::MatchWildcard | Qt::MatchRecursive))
            if (item->data(0, Qt::UserRole).toString() == id)
                return item;
        return nullptr;
    }
    QJsonObject inserted(int i) {
        const auto view = project.query(u"inserted_parts"_s);
        return view ? QJsonDocument::fromJson(*view).object()[u"parts"_s].toArray().at(i).toObject() : QJsonObject();
    }
    void open(const QString &part) { details().showPart(rail().parts(), part); }
};

} // namespace

class LibraryInsertTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void theModeIsPresetAndExplained();
    void lockedSettingsAreShownWithALock();
    void insertIsOneStepWithTheChosenSettings();
    void theTreeShowsAndChangesTheMode();
    void aNewerVersionIsOfferedNotTaken();
};

// R-LIB-004 C4, C6, UXR-LIB-002 C3: the part's own mode is chosen; one line says what each mode does and where the part goes.
void LibraryInsertTest::theModeIsPresetAndExplained() {
    Inserting window;
    window.open(u"t-track"_s);
    QCOMPARE(window.mode().currentData().toString(), u"footprint"_s);
    QCOMPARE(window.line(), u"Footprint: cuts its holes into the part it sits on · in the parts list, not exported"_s);
    window.mode().setCurrentIndex(window.mode().findData(u"part"_s)); // a bought rail is not printed
    QCOMPARE(window.line(), u"Part: a body of its own, bought · in the parts list, not exported"_s);
    window.mode().setCurrentIndex(window.mode().findData(u"reference"_s));
    QCOMPARE(window.line(), u"Reference: shows the part to model around it · not in the parts list, not exported"_s);
    window.open(u"ball-bearing-608"_s); // with a footprint
    QCOMPARE(window.mode().currentData().toString(), u"footprint"_s);
    QCOMPARE(LibraryDetails::explanation(u"part"_s, false), u"Part: a body of its own · in the parts list and exported"_s);
    window.open(u"v-slot-2040"_s); // cut to length (R-LIB-014 C4)
    QCOMPARE(window.line(), u"Part: a body of its own, cut to length · in the parts list and exported"_s);
}

// SCR-LIB-02 E2: the open settings can be typed; the others are shown with a lock.
void LibraryInsertTest::lockedSettingsAreShownWithALock() {
    Inserting window;
    window.open(u"t-track"_s);
    QApplication::processEvents();
    QStringList open, locked;
    for (const auto *field : window.details().findChildren<QLineEdit *>())
        open << field->accessibleName();
    for (const auto *label : window.details().findChildren<QLabel *>())
        if (label->toolTip() == u"Locked: the part keeps this setting as it is"_s)
            locked << label->toolTip();
    QCOMPARE(open, QStringList{u"L"_s});
    QVERIFY(locked.size() >= 3); // w, d and the pilot holes
}

// R-LIB-004 C1, C5: Insert adds the part in its size, mode and changed settings, as one step of undo.
void LibraryInsertTest::insertIsOneStepWithTheChosenSettings() {
    Inserting window;
    window.open(u"t-track"_s);
    window.mode().setCurrentIndex(window.mode().findData(u"part"_s));
    window.details().findChild<QLineEdit *>()->setText(u"12 in"_s);
    auto *insert = window.details().findChild<QPushButton *>(u"libraryInsert"_s);
    QVERIFY(insert->isEnabled());
    insert->click();
    QVERIFY(rebuilt(window.project));
    const auto part = window.inserted(0);
    QCOMPARE(part[u"feature"_s].toString(), u"library_part-1"_s);
    QCOMPARE(part[u"as"_s].toString(), u"part"_s);
    QCOMPARE(part[u"settings"_s].toObject()[u"L"_s].toString(), u"12 in"_s);
    window.project.undo();
    QVERIFY(rebuilt(window.project));
    QVERIFY(window.inserted(0).isEmpty());
}

// SCR-LIB-02 E8, S4, S5, R-LIB-004 C3: the tree says the mode and "free"; Insert as in the row's menu changes it; a reference has a lock.
void LibraryInsertTest::theTreeShowsAndChangesTheMode() {
    Inserting window;
    window.open(u"disc-magnet"_s);
    window.mode().setCurrentIndex(window.mode().findData(u"part"_s));
    window.details().findChild<QPushButton *>(u"libraryInsert"_s)->click();
    QVERIFY(rebuilt(window.project));
    auto *row = window.row(u"library_part-1"_s);
    QVERIFY(row);
    QCOMPARE(row->text(0), u"Disc magnet · free"_s); // the mode is in its chip (library_placing_test)
    {
        const std::unique_ptr<QMenu> menu(window.window.findChild<ModelTree *>()->rowMenu(u"library_part-1"_s));
        auto *reference = menu->findChild<QAction *>(u"insertAs-reference"_s);
        QVERIFY(reference);
        QVERIFY(menu->findChild<QAction *>(u"insertAs-part"_s)->isChecked());
        reference->trigger();
    }
    QVERIFY(rebuilt(window.project));
    QCOMPARE(window.inserted(0)[u"as"_s].toString(), u"reference"_s);
    row = window.row(u"library_part-1"_s);
    QCOMPARE(row->text(0), u"Disc magnet · free"_s);
    QVERIFY(!row->icon(0).isNull()); // the padlock of a reference
    QVERIFY(row->toolTip(0).startsWith(u"Reference from Disc magnet"_s));
}

// R-LIB-007 C6, TC-3 (window): a newer version in the library leaves the project as it is and is offered in the row's menu; taking
// it is one step of undo.
void LibraryInsertTest::aNewerVersionIsOfferedNotTaken() {
    Inserting window;
    QTemporaryDir profile;
    QVERIFY(QDir(profile.path()).mkpath(u"library"_s));
    const auto write = [&profile](const QString &version) {
        QFile built(u"" HACKCAD_DATA "/library/disc-magnet.json"_s);
        QVERIFY(built.open(QIODevice::ReadOnly));
        auto part = QJsonDocument::fromJson(built.readAll()).object();
        part[u"id"_s] = u"my-magnet"_s;
        part[u"name"_s] = u"My magnet"_s;
        part[u"version"_s] = version;
        QFile file(QDir(profile.path()).filePath(u"library/my-magnet.json"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QJsonDocument(part).toJson());
    };
    const auto read = [&window] {
        window.rail().readLibrary();
        QVERIFY(QTest::qWaitFor([&window] { return !window.rail().isReading(); }, 20000));
    };
    write(u"1.0.0"_s);
    window.settings.setProfileFolder(profile.path());
    read();
    window.open(u"my-magnet"_s);
    window.details().findChild<QPushButton *>(u"libraryInsert"_s)->click();
    QVERIFY(rebuilt(window.project));
    QCOMPARE(window.inserted(0)[u"version"_s].toString(), u"1.0.0"_s);
    auto *tree = window.window.findChild<ModelTree *>();
    QVERIFY(!std::unique_ptr<QMenu>(tree->rowMenu(u"library_part-1"_s))->findChild<QAction *>(u"updatePart"_s));

    write(u"2.0.0"_s);
    read();
    QCOMPARE(window.inserted(0)[u"version"_s].toString(), u"1.0.0"_s); // not changed on its own
    {
        const std::unique_ptr<QMenu> menu(tree->rowMenu(u"library_part-1"_s));
        auto *update = menu->findChild<QAction *>(u"updatePart"_s);
        QVERIFY(update);
        QCOMPARE(update->text(), u"Update to version 2.0.0"_s);
        update->trigger();
    }
    QVERIFY(rebuilt(window.project));
    QCOMPARE(window.inserted(0)[u"version"_s].toString(), u"2.0.0"_s);
    QVERIFY(!std::unique_ptr<QMenu>(tree->rowMenu(u"library_part-1"_s))->findChild<QAction *>(u"updatePart"_s));
    window.project.undo();
    QVERIFY(rebuilt(window.project));
    QCOMPARE(window.inserted(0)[u"version"_s].toString(), u"1.0.0"_s);
}

QTEST_MAIN(LibraryInsertTest)
#include "library_insert_test.moc"
