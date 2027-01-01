// A case around a board in the window (R-ELEC-026, R-ELEC-027, DLG-ELEC-03).
#include "enclosure_mode.h"
#include "face_menu.h"
#include "module_bench.h"
#include "port_rows.h"
#include "selection.h"
#include "step_edit.h"
#include "wrapped_label.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;
using module_bench::Bench;

QJsonObject port(const QString &name, const QString &edge, double distance, double width, double height) {
    return {{u"name"_s, name}, {u"edge"_s, edge}, {u"distance"_s, distance}, {u"width"_s, width}, {u"height"_s, height}, {u"above"_s, 1}};
}

/** The board of the mill, 100 x 70 mm with four holes, its middle at 0, 0. */
void addMillBoard(const Bench &bench, const QJsonArray &ports = {}, bool hasHoles = true) {
    QJsonObject board{{u"length"_s, 100}, {u"width"_s, 70}, {u"above"_s, 15}, {u"at"_s, module_case::at(0, 0, 0)}, {u"ports"_s, ports}};
    if (hasHoles)
        for (const auto &[key, value] : {std::pair{u"hole"_s, 3.2}, {u"across"_s, 92.0}, {u"along"_s, 62.0}})
            board.insert(key, value);
    bench.run(u"add_reference_board"_s, board);
}

QStringList rowsOf(const QListWidget &list) {
    QStringList all;
    for (int i = 0; i < list.count(); ++i)
        all << (list.item(i)->checkState() == Qt::Checked ? u"[x] "_s : u"[ ] "_s) + list.item(i)->text();
    return all;
}

/** The body that a step is listed under. */
QString bodyOf(const Bench &bench, const QString &step) {
    for (const auto &part : bench.project.parts())
        for (const auto &feature : part.features)
            if (feature.id == step)
                return part.name;
    return {};
}

} // namespace

class ViewportEnclosureTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void caseAroundAPickedBoard();
    void nothingPickedAndTooThin();
    void portsHaveRowsForTheKeyboard();
    void opensAgainFromBaseAndLid();
    void startsFromTheMenuOfABoard();
};

VIEWPORT_INIT_TEST_CASE(ViewportEnclosureTest)

// R-ELEC-026 TC-4
void ViewportEnclosureTest::caseAroundAPickedBoard() {
    Bench bench;
    addMillBoard(bench);
    bench.insert(u"esp32-c3-supermini"_s, 0, 60);
    bench.view().zoomToFit();
    settleLayout();
    auto &panel = bench.mode<EnclosureMode>().panel();
    bench.start<EnclosureMode>(u"enclosure"_s);
    QCOMPARE(panel.chosenBoard(), QString()); // two boards, none picked
    QTest::mouseClick(&bench.view(), Qt::LeftButton, {}, bench.view().rect().center());
    QTRY_COMPARE(panel.chosenBoard(), u"reference_board-1"_s);
    bench.type(panel.sizes().field(u"wall"_s), u"2 mm"_s);
    panel.fan().setCurrentIndex(panel.fan().findData(40));
    panel.lid().setCurrentIndex(panel.lid().findData(u"snap"_s));
    QVERIFY(bench.answered<EnclosureMode>());
    const auto size = bench.find<QLabel>(u"caseSize"_s)->text();
    QVERIFY2(size.startsWith(u"Outside 106"_s), qPrintable(size));
    QTRY_VERIFY(bench.find<QPushButton>(u"enclosureOk"_s)->isEnabled());
    bench.find<QPushButton>(u"enclosureOk"_s)->click();
    QVERIFY(bench.ended());

    for (const auto &id : {u"board_enclosure-1"_s, u"board_enclosure_lid-1"_s}) {
        QTRY_VERIFY(bench.row(id));
        QTRY_VERIFY2(bench.chip(id) == u"print"_s, qPrintable(bench.chip(id)));
    }
    QCOMPARE(bodyOf(bench, u"board_enclosure-1"_s), u"Enclosure base"_s);
    QCOMPARE(bodyOf(bench, u"board_enclosure_lid-1"_s), u"Enclosure lid"_s);
    QCOMPARE(bench.row(u"board_enclosure-1"_s)->text(0), u"Enclosure 1"_s); // the step
    const auto before = bench.project.parts().size();
    bench.project.undo();
    QVERIFY(bench.project.waitForRebuild(120000)); // one step adds both
    QCOMPARE(bench.project.parts().size(), before - 2);
}

// DLG-ELEC-03.S1, S2 and S3
void ViewportEnclosureTest::nothingPickedAndTooThin() {
    Bench bench;
    addMillBoard(bench, {}, false);
    bench.insert(u"esp32-c3-supermini"_s, 0, 60);
    auto &panel = bench.mode<EnclosureMode>().panel();
    bench.start<EnclosureMode>(u"enclosure"_s);
    const auto *accept = bench.find<QPushButton>(u"enclosureOk"_s);
    QVERIFY(!accept->isEnabled());
    QCOMPARE(bench.mode<EnclosureMode>().hint().value_or(QString()), u"Click a board or a mounting plate."_s);
    panel.setBoard(u"reference_board-1"_s);
    QVERIFY(bench.answered<EnclosureMode>());
    QTRY_VERIFY(bench.find<QLabel>(u"caseRests"_s)->text().startsWith(u"This board has no mounting holes. It will rest on corner supports."_s));
    bench.type(panel.sizes().field(u"wall"_s), u"0.5 mm"_s);
    QVERIFY(bench.answered<EnclosureMode>());
    QTRY_COMPARE(bench.find<QLabel>(u"enclosureProblem"_s)->text(), u"Your printer needs at least 0.8 mm."_s);
    QVERIFY(!accept->isEnabled());
    bench.type(panel.sizes().field(u"wall"_s), u"2 mm"_s);
    QTRY_VERIFY(accept->isEnabled());
    bench.tools().endActive();
}

// R-ELEC-027.C3, C4 and C6, DLG-ELEC-03.E7, E8, S4 and A1
void ViewportEnclosureTest::portsHaveRowsForTheKeyboard() {
    Bench bench;
    addMillBoard(bench, {port(u"USB-C"_s, u"left"_s, 35, 9, 3.2), port(u"microSD"_s, u"front"_s, 50, 12, 1.8)});
    auto &panel = bench.mode<EnclosureMode>().panel();
    bench.start<EnclosureMode>(u"enclosure"_s);
    QCOMPARE(panel.chosenBoard(), u"reference_board-1"_s); // the only board
    auto &list = panel.ports().list();
    QTRY_COMPARE(rowsOf(list), QStringList({u"[x] USB-C · 11 mm × 5.2 mm"_s, u"[x] microSD · 14 mm × 3.8 mm"_s, u"[ ] Finger notch \u00b7 microSD"_s}));
    list.setFocus();
    list.setCurrentRow(0);
    QCOMPARE(panel.ports().pointed(), u"reference_board-1/USB-C"_s);
    QTest::keyClick(&list, Qt::Key_Space);
    QCOMPARE(panel.ports().off(), QStringList{u"reference_board-1/USB-C"_s});
    list.setCurrentRow(2);
    QTest::keyClick(&list, Qt::Key_Space);
    QCOMPARE(panel.ports().notches(), QStringList{u"reference_board-1/microSD"_s});
    QVERIFY(bench.answered<EnclosureMode>());
    QTRY_COMPARE(rowsOf(list), QStringList({u"[ ] USB-C · 11 mm × 5.2 mm"_s, u"[x] microSD · 14 mm × 3.8 mm"_s, u"[x] Finger notch \u00b7 microSD"_s}));
    bench.type(panel.sizes().field(u"clearance"_s), u"6 mm"_s);
    QVERIFY(bench.answered<EnclosureMode>());
    QTRY_COMPARE(rowsOf(list), QStringList({u"[ ] USB-C is 6 mm from the wall"_s, u"[ ] microSD is 6 mm from the wall"_s}));
    QVERIFY(!(list.item(0)->flags() & Qt::ItemIsUserCheckable));
    QVERIFY(bench.find<QLabel>(u"caseChecked"_s)->text().contains(u"measure before you print"_s));
    bench.tools().endActive();
}

// R-HIST-013: the lid has no settings of its own.
void ViewportEnclosureTest::opensAgainFromBaseAndLid() {
    Bench bench;
    addMillBoard(bench);
    bench.run(u"add_board_enclosure"_s, {{u"board"_s, u"reference_board-1"_s}, {u"wall"_s, 2.5}, {u"fan"_s, 30}, {u"vents"_s, false}});
    auto &panel = bench.mode<EnclosureMode>().panel();
    for (const auto &id : {u"board_enclosure-1"_s, u"board_enclosure_lid-1"_s}) {
        bench.mode<StepEdit>().edit(id);
        QTRY_COMPARE(bench.tools().active(), u"enclosure"_s);
        QVERIFY(bench.answered<EnclosureMode>());
        QCOMPARE(panel.sizes().field(u"wall"_s)->line()->text(), u"2.5"_s);
        QCOMPARE(panel.fan().currentData().toInt(), 30);
        QVERIFY(!panel.vents().isChecked());
        QTRY_VERIFY(bench.find<QPushButton>(u"enclosureOk"_s)->isEnabled());
        bench.find<QPushButton>(u"enclosureOk"_s)->click();
        QVERIFY(bench.ended());
    }
    QCOMPARE(std::ranges::count_if(bench.project.parts(), [](const auto &part) { return part.name.startsWith(u"Enclosure"_s); }), 2);
}

// DLG-ELEC-03.I1
void ViewportEnclosureTest::startsFromTheMenuOfABoard() {
    Bench bench;
    addMillBoard(bench);
    bench.insert(u"esp32-c3-supermini"_s, 0, 60);
    auto &tree = *bench.window.findChild<ModelTree *>();
    QTRY_VERIFY(bench.row(u"library_part-1"_s));
    const std::unique_ptr<QMenu> menu(tree.rowMenu(u"library_part-1"_s));
    auto *entry = menu->findChild<QAction *>(u"enclosureFromBoard"_s);
    QVERIFY(entry);
    QCOMPARE(entry->text(), u"Enclosure from board"_s);
    entry->trigger();
    QTRY_COMPARE(bench.tools().active(), u"enclosure"_s);
    QCOMPARE(bench.mode<EnclosureMode>().panel().chosenBoard(), u"library_part-1"_s);
    bench.tools().endActive();
}

QTEST_MAIN(ViewportEnclosureTest)
#include "viewport_enclosure_test.moc"
