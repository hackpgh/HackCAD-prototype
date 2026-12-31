// The Print tab's tools (SCR-PRINT-01 E4, E5, S1, S3, S4; SCR-PRINT-02): when the tab is there (R-TYPE-010 TC-1, TC-2), Orient
// (R-PRT-006 TC-4), Supports (R-PRT-007 TC-3), the plates (R-PRT-008 TC-4), the tab as a whole (R-PRT-009 TC-1, TC-2) and Export
// 3MF (R-XCH-005 C1).
#include "viewport_fixture.h"

#include "dialogs.h"
#include "export_dialog.h"
#include "model_tree.h"
#include "orient_panel.h"
#include "plate_strip.h"
#include "print_prep.h"
#include "print_scenes.h"
#include "printer_profiles.h"
#include "sketch_command.h"
#include "theme.h"
#include "workspace_tabs.h"

#include <QAbstractButton>
#include <QAction>
#include <QFrame>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QTabBar>
#include <QTemporaryDir>
#include <QToolButton>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>

using namespace Qt::StringLiterals;

class PrintPrepTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theTabComesWithAPrintedBody();
    void thePlatesWaitWhileTheTabIsAway();
    void aPickedFaceStaysDownWhenTheBodyGrows();
    void supportsAreMarkedAndTreesSuggested();
    void changedPlatesAreDimmedUntilUndone();
    void theToolsSayWhyTheyWait();
    void copiesArePackedAndKept();
    void theQuantityFollowsTheAssembly();
};

VIEWPORT_INIT_TEST_CASE(PrintPrepTest)

namespace {

// A project, with or without a printer of HackCAD, in a window wide enough to show the side panels.
struct Prep : Opened {
    explicit Prep(const QString &printer = {}) : Opened("", {1600, 1000}) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        if (!printer.isEmpty())
            choose(printer);
    }
    void choose(const QString &printer) {
        const PrinterProfiles profiles(settings);
        const auto *found = profiles.find(printer);
        QVERIFY(found);
        QVERIFY(project.execute(commandText(u"set_printer"_s, {{u"printer"_s, found->source}}, {})));
    }
    PrintPrep &mode() const { return *window.findChild<PrintPrep *>(); }
    WorkspaceSwitch &workspaces() const { return *window.findChild<WorkspaceSwitch *>(); }
    QJsonObject coreView(const QString &name) const { return QJsonDocument::fromJson(project.query(name).value_or(QByteArray())).object(); }
    void settle() {
        QVERIFY(QTest::qWaitFor([this] { return !project.rebuild().isRunning && !mode().isPacking(); }, 15000));
        for (int i = 0; i < 5; ++i)
            QTest::qWait(20);
    }
    void select(const char *body) { window.selection().set({Item{.body = body, .kind = Kind::body, .number = 0}}); }
    void pack() {
        auto *autoPack = mode().packButton().menu()->findChild<QAction *>(u"packAuto"_s);
        QVERIFY(autoPack && autoPack->isEnabled());
        autoPack->trigger();
        settle();
    }
    // The copies on the plates, as the core keeps them.
    QJsonArray placed() const {
        QJsonArray all;
        for (const auto &plate : coreView(u"print_plates"_s)[u"plates"].toArray())
            for (const auto &body : plate[u"bodies"].toArray())
                all.append(body);
        return all;
    }
    // Sets a body's process through its menu in the model tree.
    void setProcess(const QString &body, const QString &process) {
        const std::unique_ptr<QMenu> menu(window.findChild<ModelTree *>()->rowMenu(body));
        auto *action = menu->findChild<QAction *>(u"process-"_s + process);
        QVERIFY2(action, qPrintable(u"no process menu for "_s + body));
        action->trigger();
        settle();
    }
    QLabel &label(const QString &name) const { return *window.findChild<QLabel *>(name); }
};

// How many pixels of a picture are about the red of failed things, as the overhangs are drawn.
int redPixels(const QImage &picture) {
    const auto red = viewColours(QApplication::palette()).ghostFailed;
    int count = 0;
    for (int y = 0; y < picture.height(); ++y)
        for (int x = 0; x < picture.width(); ++x)
            if (const QColor pixel(picture.pixel(x, y));
                pixel.red() > pixel.green() + 60 && pixel.red() > pixel.blue() + 60 && std::abs(pixel.red() - red.red()) < 80)
                ++count;
    return count;
}

} // namespace

// R-TYPE-010 TC-1: in a woodworking project with the 3D print tool set the Print tab comes when a body is set to print, as the
// fifth tab, without leaving Model; it goes when the body is cut again, and Model opens.
void PrintPrepTest::theTabComesWithAPrintedBody() {
    Prep at;
    QVERIFY(at.project.create(Project::Start{u"woodworking"_s, u"shelf"_s, u"mm"_s, {u"print3d"_s}}));
    print_scenes::Blocks blocks(at.project);
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Shelf"})"));
    QVERIFY(blocks.add(0, 0, 40, 20, 10) && blocks.add(60, 0, 40, 20, 10));
    at.settle();
    const auto *tabs = at.workspaces().tabs();
    QCOMPARE(at.coreView(u"print_processes"_s)[u"bodies"][0][u"process"].toString(), u"cut"_s);
    QVERIFY(!tabs->isTabVisible(WorkspaceSwitch::Print));

    at.setProcess(u"extrude-1"_s, u"print"_s);
    QVERIFY(tabs->isTabVisible(WorkspaceSwitch::Print));
    QCOMPARE(int(WorkspaceSwitch::Print), 4);
    QCOMPARE(at.workspaces().workspace(), WorkspaceSwitch::Model); // C4
    at.workspaces().go(WorkspaceSwitch::Print);
    at.settle();
    QVERIFY(at.mode().isOpen());
    QVERIFY(!at.mode().emptyState().isVisible());

    at.setProcess(u"extrude-1"_s, u"cut"_s);
    QVERIFY(!tabs->isTabVisible(WorkspaceSwitch::Print));
    QCOMPARE(at.workspaces().workspace(), WorkspaceSwitch::Model);
    QVERIFY(!at.mode().isOpen());
}

// R-TYPE-010 TC-2: a body moved on plate 1 is there again after its process was cut and print once more (C3).
void PrintPrepTest::thePlatesWaitWhileTheTabIsAway() {
    Prep at;
    QVERIFY(at.project.create(Project::Start{u"woodworking"_s, u"shelf"_s, u"mm"_s, {u"print3d"_s}}));
    at.choose(u"prusa-mk4"_s);
    print_scenes::Blocks blocks(at.project);
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Shelf"})"));
    QVERIFY(blocks.add(0, 0, 40, 20, 10) && blocks.add(60, 0, 40, 20, 10));
    at.settle();
    at.setProcess(u"extrude-1"_s, u"print"_s);
    at.workspaces().go(WorkspaceSwitch::Print);
    at.settle();
    at.pack();
    QCOMPARE(at.placed().size(), 1);
    QVERIFY(at.project.execute(commandText(u"move_on_plate"_s, {{u"body"_s, u"extrude-1"_s}, {u"copy"_s, 1}, {u"x"_s, 50}, {u"y"_s, 60}}, {})));

    at.setProcess(u"extrude-1"_s, u"cut"_s);
    QCOMPARE(at.workspaces().workspace(), WorkspaceSwitch::Model);
    at.setProcess(u"extrude-1"_s, u"print"_s);
    at.workspaces().go(WorkspaceSwitch::Print);
    at.settle();
    const auto plates = at.coreView(u"print_plates"_s);
    QVERIFY(plates[u"packed"].toBool());
    const auto body = plates[u"plates"][0][u"bodies"][0].toObject();
    QCOMPARE(body[u"body"].toString(), u"extrude-1"_s);
    QCOMPARE(body[u"x"].toDouble(), 50.0);
    QCOMPARE(body[u"y"].toDouble(), 60.0);
    QVERIFY(at.mode().plates().isVisible());
}

// R-PRT-006 TC-4: Orient shows its cards side by side; the face clicked in the view comes as a card of its own, and once used the
// body stands on it, also after it was made longer and packed.
void PrintPrepTest::aPickedFaceStaysDownWhenTheBodyGrows() {
    Prep at(u"prusa-mk4"_s);
    print_scenes::Blocks blocks(at.project);
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Box"})"));
    QVERIFY(blocks.add(0, 0, 40, 20, 60)); // its 40 × 20 face is on top
    at.settle();
    at.workspaces().go(WorkspaceSwitch::Print);
    at.settle();
    at.select("extrude-1");
    QVERIFY(at.mode().orientButton().isEnabled());
    at.mode().orientButton().click();
    auto &panel = at.mode().orientPanel();
    QVERIFY(panel.isOpen());
    QVERIFY(QTest::qWaitFor([&] { return !panel.isComparing(); }, 10000));
    QVERIFY(panel.cards().size() >= 2);
    QVERIFY(panel.isVisible());
    QVERIFY(QTest::qWaitFor([&] { return panel.cards()[1]->geometry().left() > 0; }, 5000));
    const auto first = panel.cards()[0]->geometry(), second = panel.cards()[1]->geometry();
    QCOMPARE(first.top(), second.top()); // side by side
    QVERIFY2(second.left() > first.right(), qPrintable(u"%1,%2 %3x%4 then %5,%6"_s.arg(first.x()).arg(first.y()).arg(first.width()).arg(first.height()).arg(second.x()).arg(second.y())));
    QVERIFY(panel.cards()[0]->accessibleDescription().startsWith(u"Lies "_s)); // SCR-PRINT-02 A1

    const auto cards = panel.cards().size();
    // The view shows the body as the marked card lays it: mark the way it stands now, so that its top is where the click goes.
    for (auto *card : panel.cards())
        if (card->accessibleDescription().contains(u"60 mm high"_s))
            QTest::mouseClick(card, Qt::LeftButton);
    auto *pick = panel.findChild<QPushButton *>(u"SCR-PRINT-02.E5"_s);
    QVERIFY(pick);
    pick->click();
    at.look(StandardView::top, {20, 10, 60}, 120, false);
    QApplication::processEvents();
    at.click(at.seen({20, 10, 60}));
    QVERIFY(QTest::qWaitFor([&] { return panel.cards().size() == cards + 1; }, 10000));
    QCOMPARE(panel.marked(), 0); // the picked face, marked
    QTest::mouseClick(panel.cards()[1], Qt::LeftButton);
    QCOMPARE(panel.marked(), 1);
    QTest::mouseClick(panel.cards()[0], Qt::LeftButton);
    panel.useButton().click();
    at.settle();
    QVERIFY(!panel.isOpen());

    QVERIFY(runCommand(at.project, "edit_extrude", R"({"feature":"extrude-1","distance":70})"));
    at.settle();
    at.pack();
    const auto placed = at.placed();
    QCOMPARE(placed.size(), 1);
    const auto body = placed[0].toObject();
    QCOMPARE(std::min(body[u"width"].toDouble(), body[u"depth"].toDouble()), 20.0);
    QCOMPARE(std::max(body[u"width"].toDouble(), body[u"depth"].toDouble()), 40.0);
    const auto turn = body[u"at"].toArray();
    const double high = std::abs(turn[6].toDouble()) * 40 + std::abs(turn[7].toDouble()) * 20 + std::abs(turn[8].toDouble()) * 70;
    QCOMPARE(std::round(high), 70.0);
}

// R-PRT-007 TC-3: a table on its legs and a C whose upper arm hangs over its lower arm each need supports in one area; only the C
// gets the suggestion of tree supports; the overhangs are red in the view; the table on its top needs none.
void PrintPrepTest::supportsAreMarkedAndTreesSuggested() {
    Prep at(u"prusa-mk4"_s);
    print_scenes::Blocks blocks(at.project);
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Furniture"})"));
    QVERIFY(blocks.add(0, 0, 60, 60, 5, 20)); // the top, then the legs
    for (const auto &[x, y] : {std::pair{0.0, 0.0}, {50.0, 0.0}, {0.0, 50.0}, {50.0, 50.0}})
        QVERIFY(blocks.add(x, y, 10, 10, 20, 0, "extrude-1"));
    QVERIFY(blocks.add(100, 0, 40, 20, 10)); // the C: its lower arm, its back and its upper arm
    QVERIFY(blocks.add(100, 0, 10, 20, 20, 10, "extrude-6"));
    QVERIFY(blocks.add(100, 0, 40, 20, 10, 30, "extrude-6"));
    for (const char *body : {"extrude-1", "extrude-6"}) // the table on its legs, the C as drawn
        QVERIFY(at.project.execute(commandText(u"set_orientation"_s, {{u"body"_s, QString::fromLatin1(body)}, {u"down"_s, QJsonArray{0, 0, -1}}}, {})));
    at.settle();
    at.workspaces().go(WorkspaceSwitch::Print);
    at.settle();
    auto &tree = at.label(u"treeLine"_s);

    at.look(StandardView::bottom, {30, 30, 0}, 120, false);
    QApplication::processEvents();
    const int before = redPixels(at.view.capture());
    at.select("extrude-1");
    at.mode().supportsButton().click();
    QVERIFY(at.mode().supportsButton().isChecked());
    QVERIFY(QTest::qWaitFor([&] { return at.mode().supportsText() == u"Supports needed: 1 area"_s; }, 10000));
    QVERIFY(tree.isHidden());
    QApplication::processEvents();
    const int marked = redPixels(at.view.capture()); // the hatching lines
    QVERIFY2(marked > before + 1000, qPrintable(u"%1 red pixels, %2 before"_s.arg(marked).arg(before)));

    at.select("extrude-6");
    QVERIFY(QTest::qWaitFor([&] { return !tree.isHidden(); }, 10000));
    QCOMPARE(at.mode().supportsText(), u"Supports needed: 1 area"_s);
    QVERIFY(tree.text().startsWith(u"Tree supports suit"_s));

    QVERIFY(at.project.execute(commandText(u"set_orientation"_s, {{u"body"_s, u"extrude-1"_s}, {u"down"_s, QJsonArray{0, 0, 1}}}, {})));
    at.select("extrude-1");
    QVERIFY(QTest::qWaitFor([&] { return at.mode().supportsText() == u"Supports: none needed"_s; }, 10000));
    QVERIFY(at.mode().wantsEscape());
    at.mode().escape(); // Esc turns the marks off
    QVERIFY(!at.mode().supportsButton().isChecked());
}

// R-PRT-008 TC-4: packed plates are dimmed with "The model changed · Pack again" once a body grows; one undo makes them right
// again, a second takes them away.
void PrintPrepTest::changedPlatesAreDimmedUntilUndone() {
    Prep at(u"prusa-mk4"_s);
    print_scenes::Blocks blocks(at.project);
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Parts"})"));
    QVERIFY(blocks.add(0, 0, 30, 20, 10) && blocks.add(50, 0, 30, 20, 10));
    at.settle();
    at.workspaces().go(WorkspaceSwitch::Print);
    at.settle();
    auto &plates = at.mode().plates();
    QVERIFY(!plates.isVisible());
    at.pack();
    QVERIFY(plates.isVisible());
    QCOMPARE(plates.state(), u"1 plate · drag a body to move it"_s);
    QCOMPARE(plates.thumbnails().size(), 1);
    QVERIFY(plates.thumbnails()[0]->text().startsWith(u"Plate 1 · "_s));
    QVERIFY(!plates.canvas().isDimmed());

    QVERIFY(runCommand(at.project, "edit_extrude", R"({"feature":"extrude-2","distance":25})"));
    at.settle();
    QCOMPARE(plates.state(), u"The model changed · Pack again"_s);
    QVERIFY(plates.canvas().isDimmed());
    QVERIFY(plates.findChild<QPushButton *>(u"packAgain"_s)->isVisible());

    at.project.undo();
    at.settle();
    QCOMPARE(plates.state(), u"1 plate · drag a body to move it"_s);
    QVERIFY(!plates.canvas().isDimmed());
    at.project.undo();
    at.settle();
    QVERIFY(!plates.isVisible());
    QVERIFY(!at.coreView(u"print_plates"_s)[u"packed"].toBool());
}

// R-PRT-009 TC-1: with no bodies the tab says so and offers Model; with a body and no printer the tools that need one are grey and
// say why; with the MK4 they work, and Orient once a body is selected.
void PrintPrepTest::theToolsSayWhyTheyWait() {
    Prep at;
    at.workspaces().go(WorkspaceSwitch::Print);
    at.settle();
    auto &mode = at.mode();
    QVERIFY(mode.isOpen());
    QVERIFY(mode.emptyState().isVisible());
    QVERIFY(at.label(u"printEmptyText"_s).text().startsWith(u"Nothing to print yet"_s));
    at.window.findChild<QPushButton *>(u"printToModel"_s)->click();
    QCOMPARE(at.workspaces().workspace(), WorkspaceSwitch::Model);

    print_scenes::Blocks blocks(at.project);
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Part"})"));
    QVERIFY(blocks.add(0, 0, 20, 20, 20));
    at.workspaces().go(WorkspaceSwitch::Print);
    at.settle();
    QVERIFY(!mode.emptyState().isVisible());
    for (const auto *button : {&mode.supportsButton(), &mode.packButton()}) {
        QVERIFY2(!button->isEnabled(), qPrintable(button->objectName()));
        QVERIFY2(!button->toolTip().isEmpty(), qPrintable(button->objectName()));
    }
    QVERIFY(mode.packButton().toolTip().startsWith(u"Pick a printer first"_s));
    QVERIFY(mode.exportButton().isEnabled()); // without a printer it is written for Bambu Studio
    QVERIFY(!mode.orientButton().isEnabled());
    QCOMPARE(mode.orientButton().toolTip(), u"Select a body to print first"_s);

    at.choose(u"prusa-mk4"_s);
    at.settle();
    QVERIFY(mode.supportsButton().isEnabled());
    QVERIFY(mode.packButton().isEnabled());
    QVERIFY(mode.exportButton().isEnabled()); // R-XCH-005 C1: Export 3MF opens the export dialog with 3MF and the printed bodies
    QVERIFY(dialogCame<ExportDialog>([&] { mode.exportButton().click(); },
                                     [](ExportDialog &dialog) {
                                         const auto *three = dialog.findChild<QAbstractButton *>(u"format-3mf"_s);
                                         QVERIFY(three && three->isChecked());
                                     }));
    QVERIFY(!mode.orientButton().isEnabled());
    at.select("extrude-1");
    QVERIFY(mode.orientButton().isEnabled());

    QVERIFY(blocks.add(40, 0, 300, 20, 20)); // SCR-PRINT-01 E3: each row says whether its body fits the bed
    at.settle();
    auto *rows = at.window.findChild<QListWidget *>(u"SCR-PRINT-01.E3"_s);
    QVERIFY(rows);
    QVERIFY(QTest::qWaitFor([&] { return rows->count() == 2 && rows->item(1)->text().endsWith(u" · too big"_s); }, 10000));
    QVERIFY(rows->item(0)->text().endsWith(u" · fits"_s));
}

// R-PRT-009 TC-2: a cube selected in Model is still selected on the Print tab; 4 copies are packed onto the plate, 0 is refused, and
// the 4 are still there after saving and opening again.
void PrintPrepTest::copiesArePackedAndKept() {
    Prep at(u"prusa-mk4"_s);
    print_scenes::Blocks blocks(at.project);
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Cube"})"));
    QVERIFY(blocks.add(0, 0, 30, 30, 30));
    at.settle();
    at.select("extrude-1");
    at.workspaces().go(WorkspaceSwitch::Print);
    at.settle();
    QCOMPARE(at.selected().size(), std::size_t(1));
    QCOMPARE(at.selected().front().body, std::string("extrude-1"));

    auto &quantity = at.mode().quantity();
    QVERIFY(quantity.isEnabled());
    QCOMPARE(quantity.value(), 1);
    quantity.setValue(4);
    at.settle();
    quantity.setValue(0);
    at.settle();
    QCOMPARE(quantity.value(), 4);
    QVERIFY(at.label(u"printSaid"_s).text().startsWith(u"A body is printed at least once"_s));

    at.pack();
    const auto plates = at.coreView(u"print_plates"_s)[u"plates"].toArray();
    QCOMPARE(plates.size(), 1);
    QCOMPARE(plates[0][u"bodies"].toArray().size(), 4);

    const QTemporaryDir folder;
    const auto file = folder.filePath(u"cubes.hackcad"_s);
    QVERIFY(at.project.save(file));
    QVERIFY(at.project.open(file));
    at.settle();
    at.workspaces().go(WorkspaceSwitch::Print);
    at.select("extrude-1");
    at.settle();
    QCOMPARE(at.mode().quantity().value(), 4);
    QCOMPARE(at.placed().size(), 4);
}

// SCR-PRINT-01 E4: a body is printed as often as it is placed, the panel says so, and a chosen number stays.
// trace: R-PRT-005.TC-4, R-PRT-008.C10
void PrintPrepTest::theQuantityFollowsTheAssembly() {
    Prep at(u"prusa-mk4"_s);
    print_scenes::Blocks blocks(at.project);
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Foot"})") && runCommand(at.project, "create_part", R"({"name":"Knob"})"));
    QVERIFY(blocks.add(0, 0, 20, 20, 20) && blocks.add(40, 0, 10, 10, 10, 0, {}, "join", "part-2"));
    at.settle();
    at.select("extrude-1");
    at.workspaces().go(WorkspaceSwitch::Print);
    at.settle();
    QVERIFY(!at.label(u"printPlaced"_s).isVisible()); // nothing is placed
    at.pack();
    QCOMPARE(at.placed().size(), 2);

    for (int i = 0; i < 4; ++i)
        QVERIFY(runCommand(at.project, "insert_instance", R"({"part":"part-1"})"));
    at.settle();
    auto &quantity = at.mode().quantity();
    QCOMPARE(quantity.value(), 4);
    QCOMPARE(at.label(u"printPlaced"_s).text(), u"As placed in Assembly: 4"_s);
    QVERIFY(at.label(u"printPlaced"_s).isVisible());
    QCOMPARE(quantity.accessibleDescription(), u"As placed in Assembly: 4"_s);
    QVERIFY(at.coreView(u"print_plates"_s)[u"outOfDate"].toBool());
    at.pack();
    QCOMPARE(at.placed().size(), 5);

    quantity.setValue(1);
    at.settle();
    QCOMPARE(at.label(u"printPlaced"_s).text(), u"Assembly needs 4"_s);
    at.select("extrude-2");
    at.settle();
    QCOMPARE(quantity.value(), 1);
    QCOMPARE(at.label(u"printPlaced"_s).text(), u"Not counted in Assembly"_s);
}

QTEST_MAIN(PrintPrepTest)
#include "print_prep_test.moc"
