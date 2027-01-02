// Openings in a shell for the controls and the ports of a board in the window (R-ELEC-027, R-ELEC-028, DLG-ELEC-04).
#include "cap_section.h"
#include "control_case.h"
#include "cutout_mode.h"
#include "length_field.h"
#include "library_rail.h"
#include "measure_display_dialog.h"
#include "module_bench.h"
#include "port_rows.h"
#include "selection.h"
#include "settings.h"
#include "step_edit.h"
#include "wrapped_label.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>

namespace {

using namespace Qt::StringLiterals;
using module_bench::Bench;

QStringList rowsOf(const QListWidget &list) {
    QStringList all;
    for (int i = 0; i < list.count(); ++i)
        all << (list.item(i)->checkState() == Qt::Checked ? u"[x] "_s : u"[ ] "_s) + list.item(i)->text();
    return all;
}

/** The row of a control whose text begins so; -1 for none. */
int rowOf(const QListWidget &list, const QString &begin) {
    for (int i = 0; i < list.count(); ++i)
        if (list.item(i)->text().startsWith(begin))
            return i;
    return -1;
}

void typeCap(const Bench &bench, const QString &key, const QString &text) {
    auto *line = bench.mode<CutoutMode>().panel().capField(key);
    QVERIFY(line);
    line->setFocus();
    line->selectAll();
    QTest::keyClicks(line, text);
    QTest::keyClick(line, Qt::Key_Tab);
    QVERIFY(bench.answered<CutoutMode>());
}

void choose(const Bench &bench, const QString &begin) {
    auto &list = bench.mode<CutoutMode>().panel().controls();
    const int row = rowOf(list, begin);
    QVERIFY2(row >= 0, qPrintable(rowsOf(list).join(u'\n')));
    list.setCurrentRow(row);
}

/** The tool on the controller with the shell picked. */
void startOnController(const Bench &bench) {
    QVERIFY(control_case::controller(bench.project));
    bench.window.selection().set({render::Item{.body = control_case::SHELL.toStdString(), .kind = render::Kind::body, .number = 0}});
    bench.start<CutoutMode>(u"cutout"_s);
    QTRY_COMPARE(bench.mode<CutoutMode>().panel().controls().count(), 8);
}

QString textOf(const Bench &bench, const QString &name) { return bench.find<QLabel>(name)->text(); }

} // namespace

class ViewportCutoutTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void openingsForEveryControl();
    void sectionFollowsTheFields();
    void capsBelowTheCaseAndThinWalls();
    void stickIsChecked();
    void openingsForPorts();
    void windowsForDisplays();
    void measuresADisplay();
    void nothingPicked();
};

VIEWPORT_INIT_TEST_CASE(ViewportCutoutTest)

// R-ELEC-028 TC-3: eleven controls, of which the four of the D-pad share one cap.
void ViewportCutoutTest::openingsForEveryControl() {
    Bench bench;
    startOnController(bench);
    auto &panel = bench.mode<CutoutMode>().panel();
    QVERIFY(panel.cross().isChecked());
    QCOMPARE(bench.read(u"board_cutouts_preview"_s, {{u"args"_s, QJsonObject()}})["boards"_L1][0]["controls"_L1].toInt(), 11);
    QCOMPARE(std::ranges::count_if(rowsOf(panel.controls()), [](const auto &row) { return row.endsWith(u"Type the cap size."_s); }), 8);
    choose(bench, u"D-pad"_s);
    typeCap(bench, u"size"_s, u"26 mm"_s);
    typeCap(bench, u"arm"_s, u"9 mm"_s);
    choose(bench, u"A "_s);
    typeCap(bench, u"size"_s, u"8 mm"_s);
    typeCap(bench, u"height"_s, u"5 mm"_s);
    auto *all = bench.find<QPushButton>(u"capForAll"_s);
    QVERIFY(!all->isHidden());
    all->click();
    QVERIFY(bench.answered<CutoutMode>());
    choose(bench, u"Analog stick"_s);
    typeCap(bench, u"size"_s, u"20 mm"_s);
    QVERIFY(bench.answered<CutoutMode>());
    QVERIFY2(std::ranges::none_of(rowsOf(panel.controls()), [](const auto &row) { return row.contains(u"Type the cap size."_s); }), qPrintable(rowsOf(panel.controls()).join(u'\n')));
    QCOMPARE(bench.mode<CutoutMode>().answer()["count"_L1].toInt(), 8);
    auto *accept = bench.find<QPushButton>(u"cutoutOk"_s);
    QTRY_VERIFY(accept->isEnabled());
    accept->click();
    QVERIFY(bench.ended());
    QTRY_VERIFY(bench.row(u"board_cutouts-1"_s));
    QCOMPARE(bench.row(u"board_cutouts-1"_s)->text(0), u"Cutout 1"_s); // one step

    bench.mode<StepEdit>().edit(u"board_cutouts-1"_s); // R-HIST-013
    QTRY_COMPARE(bench.tools().active(), u"cutout"_s);
    QVERIFY(bench.answered<CutoutMode>());
    QTRY_COMPARE(panel.controls().count(), 8);
    QVERIFY(panel.cross().isChecked());
    choose(bench, u"D-pad"_s);
    QCOMPARE(panel.capField(u"size"_s)->length(), 26.0);
    panel.cross().click();
    QVERIFY(bench.answered<CutoutMode>());
    QTRY_COMPARE(panel.controls().count(), 11);
    bench.tools().endActive();
}

// R-ELEC-028 TC-3 and C4: the section shows a clearance as it is typed, before the core answers.
void ViewportCutoutTest::sectionFollowsTheFields() {
    Bench bench;
    startOnController(bench);
    auto &panel = bench.mode<CutoutMode>().panel();
    choose(bench, u"A "_s);
    typeCap(bench, u"size"_s, u"8 mm"_s);
    typeCap(bench, u"height"_s, u"5 mm"_s);
    QTRY_COMPARE(textOf(bench, u"cutoutSizes"_s), u"Switch 5.75 mm · cap 8 mm · opening 8.4 mm"_s);
    QCOMPARE(textOf(bench, u"cutoutAbove"_s), u"Cap stands 0.75 mm above the case"_s);
    auto *line = panel.sizes().field(u"clearance"_s)->line();
    line->setFocus();
    line->selectAll();
    QTest::keyClicks(line, u"0."_s);
    QElapsedTimer clock;
    clock.start();
    QTest::keyClicks(line, u"6"_s);
    const auto took = clock.elapsed();
    QCOMPARE(panel.section().stack().opening, 8.6);
    QVERIFY2(took < 100, qPrintable(QString::number(took)));
    QCOMPARE(textOf(bench, u"cutoutSizes"_s), u"Switch 5.75 mm · cap 8 mm · opening 8.6 mm"_s);
    QVERIFY(panel.section().accessibleName().contains(u"opening 8.6 mm"_s) || panel.section().accessibleDescription().contains(u"opening 8.6 mm"_s)); // A1
    bench.tools().endActive();
}

// R-ELEC-028.C3 and C5, DLG-ELEC-04.S2 and S3
void ViewportCutoutTest::capsBelowTheCaseAndThinWalls() {
    Bench bench;
    startOnController(bench);
    auto &panel = bench.mode<CutoutMode>().panel();
    choose(bench, u"A "_s);
    typeCap(bench, u"size"_s, u"8 mm"_s);
    typeCap(bench, u"height"_s, u"4 mm"_s);
    QTRY_COMPARE(textOf(bench, u"cutoutAbove"_s), u"The cap is 0.25 mm below the case. Use a taller cap or a thinner shell."_s);
    QVERIFY(rowOf(panel.controls(), u"A · 0.25 mm below the case"_s) >= 0);
    typeCap(bench, u"size"_s, u"15 mm"_s); // B is 15.56 mm away
    bench.find<QPushButton>(u"capForAll"_s)->click();
    QVERIFY(bench.answered<CutoutMode>());
    const auto rows = rowsOf(panel.controls());
    QVERIFY2(rowOf(panel.controls(), u"A · only 0.16 mm to "_s) >= 0, qPrintable(rows.join(u'\n')));
    QVERIFY(rowOf(panel.controls(), u"B · only 0.16 mm to "_s) >= 0);
    bench.tools().endActive();
}

// R-ELEC-028.C6, DLG-ELEC-04.E5
void ViewportCutoutTest::stickIsChecked() {
    Bench bench;
    startOnController(bench);
    auto &panel = bench.mode<CutoutMode>().panel();
    choose(bench, u"Analog stick"_s);
    typeCap(bench, u"size"_s, u"20 mm"_s);
    QVERIFY2(textOf(bench, u"cutoutTravel"_s).startsWith(u"Type the height, neck"_s), qPrintable(textOf(bench, u"cutoutTravel"_s)));
    for (const auto &[key, text] : {std::pair{u"height"_s, u"2 mm"_s}, {u"neck"_s, u"4 mm"_s}, {u"thick"_s, u"3 mm"_s}, {u"pivot"_s, u"4 mm"_s}})
        typeCap(bench, key, text);
    panel.tilt().setValue(20);
    QVERIFY(bench.answered<CutoutMode>());
    QTRY_COMPARE(textOf(bench, u"cutoutTravel"_s), u"✓ Full travel"_s);
    panel.tilt().setValue(80);
    QVERIFY(bench.answered<CutoutMode>());
    QTRY_VERIFY2(textOf(bench, u"cutoutTravel"_s).startsWith(u"The stick touches the case at "_s), qPrintable(textOf(bench, u"cutoutTravel"_s)));
    bench.tools().endActive();
}

// R-ELEC-027 TC-3
void ViewportCutoutTest::openingsForPorts() {
    Bench bench;
    const auto port = [](const QString &name, double distance, double width, double height) {
        return QJsonObject{{u"name"_s, name}, {u"edge"_s, u"back"_s}, {u"distance"_s, distance}, {u"width"_s, width}, {u"height"_s, height}, {u"above"_s, 1}};
    };
    QVERIFY(control_case::plate(bench.project, {-60, 36}, {60, 38}, -5, 25)); // the wall of a back shell, 1 mm behind the board
    bench.run(u"add_reference_board"_s, {{u"length"_s, 100}, {u"width"_s, 70}, {u"above"_s, 15}, {u"at"_s, module_case::at(0, 0, 0)},
                                         {u"ports"_s, QJsonArray{port(u"USB-C"_s, 20, 9, 3.2), port(u"microSD"_s, 50, 12, 1.8), port(u"Power switch"_s, 80, 8, 3)}}});
    bench.start<CutoutMode>(u"cutout"_s);
    auto &panel = bench.mode<CutoutMode>().panel();
    bench.view().zoomToFit();
    panel.from().setCurrentIndex(1);
    QCOMPARE(panel.chosenBoard(), u"reference_board-1"_s);
    panel.setShell(control_case::SHELL);
    emit panel.edited();
    QVERIFY(bench.answered<CutoutMode>());
    auto &list = panel.ports().list();
    QTRY_COMPARE(rowsOf(list), QStringList({u"[x] USB-C · 11 mm × 5.2 mm"_s, u"[x] microSD · 14 mm × 3.8 mm"_s, u"[ ] Finger notch \u00b7 microSD"_s, u"[x] Power switch · 10 mm × 5 mm"_s}));
    QVERIFY(panel.controls().isHidden() || !panel.controls().isVisible());
    list.setFocus();
    list.setCurrentRow(2);
    QTest::keyClick(&list, Qt::Key_Space);
    QVERIFY(bench.answered<CutoutMode>());
    QVERIFY(textOf(bench, u"cutoutChecked"_s).contains(u"measure it before you print"_s));
    auto *accept = bench.find<QPushButton>(u"cutoutOk"_s);
    QTRY_VERIFY(accept->isEnabled());
    accept->click();
    QVERIFY(bench.ended());
    const auto made = bench.read(u"board_cutouts_preview"_s, {{u"args"_s, QJsonObject{{u"feature"_s, u"board_cutouts-1"_s}}}});
    const auto ports = made["ports"_L1].toArray();
    QCOMPARE(ports.size(), 3);
    for (const auto &one : ports)
        QVERIFY(one["on"_L1].toBool());
    QVERIFY(ports[1]["notch"_L1].toBool());
    QVERIFY(!ports[0]["notch"_L1].toBool());
}

// DLG-ELEC-04 E7, R-ELEC-038 C2: the 5 inch panel has its picture 2.14 mm above its middle, and the window is there.
void ViewportCutoutTest::windowsForDisplays() {
    Bench bench;
    QVERIFY(control_case::plate(bench.project, {-80, -60}, {80, 60}, 5, 2));
    bench.insert(u"display-panel-5-inch-800x480"_s, 0, 0);
    bench.window.selection().set({render::Item{.body = control_case::SHELL.toStdString(), .kind = render::Kind::body, .number = 0}});
    bench.start<CutoutMode>(u"cutout"_s);
    auto &panel = bench.mode<CutoutMode>().panel();
    QCOMPARE(panel.boards().count(), 1);
    panel.boards().setCurrentIndex(0);
    panel.from().setCurrentIndex(2);
    QVERIFY(bench.answered<CutoutMode>());
    QTRY_COMPARE(panel.controls().count(), 1);
    QVERIFY2(rowsOf(panel.controls()).first().endsWith(u"window 108 mm × 64.8 mm"_s), qPrintable(rowsOf(panel.controls()).first()));
    QVERIFY(textOf(bench, u"cutoutChecked"_s).contains(u"as large as the picture"_s));
    const auto labels = panel.findChildren<QLabel *>();
    QVERIFY(std::ranges::any_of(labels, [](const QLabel *label) { return label->text() == u"Clearance: picture +"_s; }));
    auto *accept = bench.find<QPushButton>(u"cutoutOk"_s);
    QTRY_VERIFY(accept->isEnabled());
    accept->click();
    QVERIFY(bench.ended());
    const auto made = bench.read(u"board_cutouts_preview"_s, {{u"args"_s, QJsonObject{{u"feature"_s, u"board_cutouts-1"_s}}}})["controls"_L1][0];
    QCOMPARE(made["shape"_L1].toString(), u"window"_s);
    const auto at = made["at"_L1].toArray();
    QVERIFY2(std::abs(at[0].toDouble()) < 1e-6 && std::abs(at[1].toDouble() - 2.14) < 1e-6, qPrintable(QString::number(at[1].toDouble())));
}

// DLG-ELEC-04 E7 and DLG-ELEC-08 I1, I3: a display that the library does not know is measured from here, goes to the Boards shelf of the
// member and into the project.
void ViewportCutoutTest::measuresADisplay() {
    Bench bench;
    const QTemporaryDir profile;
    bench.app.settings.setProfileFolder(profile.path());
    startOnController(bench);
    auto &panel = bench.mode<CutoutMode>().panel();
    auto *measure = bench.find<QPushButton>(u"DLG-ELEC-04.E11"_s);
    QVERIFY(!measure->isVisible());
    panel.from().setCurrentIndex(2);
    QVERIFY(bench.answered<CutoutMode>());
    QTRY_VERIFY2(textOf(bench, u"cutoutNone"_s).startsWith(u"The library knows no display here."_s), qPrintable(textOf(bench, u"cutoutNone"_s)));
    QVERIFY(QTest::qWaitFor([&] { return !bench.find<LibraryRail>({})->isReading(); }, 20000));
    measure->click();
    auto *dialog = bench.find<MeasureDisplayDialog>({});
    QVERIFY(dialog);
    for (const auto &text : {u"121"_s, u"76"_s, u"8"_s, u"108"_s, u"65"_s, u"8.6"_s, u"4.1"_s}) {
        QTest::keyClicks(dialog->focusWidget(), text);
        QTest::keyClick(dialog->focusWidget(), Qt::Key_Return);
    }
    dialog->findChild<QPushButton *>(u"saveDisplay"_s)->click();
    QTRY_COMPARE_WITH_TIMEOUT(bench.read(u"inserted_parts"_s)["parts"_L1].toArray().size(), 1, 30000);
    QVERIFY(bench.project.waitForRebuild(120000) && bench.answered<CutoutMode>());
    QTRY_COMPARE(panel.boards().count(), 2);
    panel.boards().setCurrentIndex(1);
    QVERIFY(bench.answered<CutoutMode>());
    QTRY_COMPARE(panel.controls().count(), 1);
    QVERIFY2(rowsOf(panel.controls()).first().contains(u"My display"_s), qPrintable(rowsOf(panel.controls()).first()));
    bench.tools().endActive();
}

void ViewportCutoutTest::nothingPicked() {
    Bench bench;
    bench.start<CutoutMode>(u"cutout"_s);
    auto &mode = bench.mode<CutoutMode>();
    QCOMPARE(mode.hint().value_or(QString()), u"Draw a board or place a module first, no board has buttons, ports or a display yet"_s);
    QVERIFY(!bench.find<QPushButton>(u"cutoutOk"_s)->isEnabled());
    bench.tools().endActive();
    QVERIFY(control_case::controller(bench.project));
    bench.start<CutoutMode>(u"cutout"_s);
    QCOMPARE(mode.panel().chosenBoard(), u"board-1"_s); // the only one
    QCOMPARE(mode.hint().value_or(QString()), u"Click the shell that the openings go into."_s);
    bench.view().zoomToFit();
    settleLayout();
    QTest::mouseClick(&bench.view(), Qt::LeftButton, {}, bench.view().rect().center());
    QTRY_COMPARE(mode.panel().shell(), control_case::SHELL);
    QTRY_COMPARE(bench.find<QLabel>(u"cutoutShell"_s)->text(), u"Front shell"_s);
    bench.tools().endActive();
}

QTEST_MAIN(ViewportCutoutTest)
#include "viewport_cutout_test.moc"
