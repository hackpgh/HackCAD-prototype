// Modules in the window (R-ELEC-023 to R-ELEC-025, R-LIB-017): the plate under several of them, a board that is typed from its
// measurements, the check of the room and the holes in a case, and what the library says of a module.
#include "add_board_dialog.h"
#include "app_window.h"
#include "cards.h"
#include "graphics.h"
#include "library_details.h"
#include "library_parts.h"
#include "library_rail.h"
#include "measure_table.h"
#include "model_tree.h"
#include "module_case.h"
#include "module_check_mode.h"
#include "mounting_plate_mode.h"
#include "process_chips.h"
#include "reference_board_mode.h"
#include "selection.h"
#include "start_screen.h"
#include "step_edit.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QTableWidget>
#include <QTreeWidget>
#include <QtTest>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;

struct Bench {
    AppWindow app{{}, u"electronics"_s};
    Project &project = app.project;
    StartWindow &window = app.window;

    template <typename Mode> Mode &mode() const { return *window.findChild<Mode *>(); }
    Viewport &view() const { return *window.findChild<Viewport *>(); }
    ToolRegister &tools() const { return window.tools(); }

    void run(const QString &type, const QJsonObject &args) const { QVERIFY2(module_case::run(project, type, args), qPrintable(type)); }
    void insert(const QString &part, double x, double y) const { QVERIFY2(module_case::insert(project, part, x, y), qPrintable(part)); }
    template <typename Mode> bool answered() const {
        return QTest::qWaitFor([this] { return mode<Mode>().isCurrent(); }, 20000);
    }
    template <typename Mode> void start(const QString &tool) const {
        tools().start(tool);
        settleLayout();
        QVERIFY(answered<Mode>());
    }
    void type(ValueField *field, const QString &text) const {
        QVERIFY(field);
        field->line()->setFocus();
        field->line()->selectAll();
        QTest::keyClicks(field->line(), text);
        QTest::keyClick(field->line(), Qt::Key_Tab);
    }
    bool ended() const { return QTest::qWaitFor([this] { return tools().active().isEmpty(); }, 20000) && project.waitForRebuild(120000); }
    QJsonObject read(const QString &name, const QJsonObject &args = {}) const {
        return QJsonDocument::fromJson(project.query(name, QJsonDocument(args).toJson()).value_or(QByteArray())).object();
    }
    QTreeWidgetItem *row(const QString &id) const {
        for (auto *item : window.findChild<QTreeWidget *>(u"parts"_s)->findItems(u"*"_s, Qt::MatchWildcard | Qt::MatchRecursive))
            if (item->data(0, Qt::UserRole).toString() == id)
                return item;
        return nullptr;
    }
    QString chip(const QString &id) const {
        auto *item = row(id);
        const auto *made = item ? qobject_cast<ProcessChip *>(item->treeWidget()->itemWidget(item, 2)) : nullptr;
        return made ? made->process() : QString();
    }
    template <typename Widget> Widget *find(const QString &name) const { return window.findChild<Widget *>(name); }
};

} // namespace

class ViewportModulesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void plateCarriesFourModules();
    void plateIsRefusedAndMovedByKeys();
    void inchProjectTakesABoardInMillimetres();
    void portsAndHolesOfAMeasuredBoard();
    void addBoardLeadsToTheMeasuredBoard();
    void checkFindsTheRoomAndTheHole();
    void detailsSayWhatWasMeasured();
};

VIEWPORT_INIT_TEST_CASE(ViewportModulesTest)

// R-ELEC-024 TC-3, DLG-ELEC-06.S1 and I2.
void ViewportModulesTest::plateCarriesFourModules() {
    Bench bench;
    auto &panel = bench.mode<MountingPlateMode>().panel();
    bench.tools().start(u"mounting_plate"_s);
    settleLayout();
    QVERIFY(bench.find<QLabel>(u"plateNone"_s)->isVisible());
    QCOMPARE(bench.find<QLabel>(u"plateNone"_s)->text(), u"Drag modules from the Electronics shelf first."_s);
    QVERIFY(!bench.find<QPushButton>(u"plateOk"_s)->isEnabled());
    bench.tools().endActive();

    bench.insert(u"esp32-devkitc-v4"_s, 0, 0);
    bench.insert(u"tmc2209-driver"_s, 30, 0);
    bench.insert(u"tmc2209-driver"_s, 40, 0); // reaches into the one beside it
    bench.insert(u"buck-converter-5v"_s, 70, 0);
    bench.start<MountingPlateMode>(u"mounting_plate"_s);
    QCOMPARE(panel.modules().count(), 4);
    QCOMPARE(panel.chosen().size(), 4);
    const auto stands = bench.find<QLabel>(u"plateStands"_s)->text();
    QVERIFY2(stands.startsWith(u"14 "_s), qPrintable(stands)); // 4 corners under each board without holes, and the 2 holes of the converter
    QTRY_VERIFY(bench.find<QPushButton>(u"plateOk"_s)->isEnabled());
    bench.find<QPushButton>(u"plateOk"_s)->click();
    QVERIFY(bench.ended());
    const auto boards = bench.read(u"modules"_s)["boards"_L1].toArray();
    const auto plate = std::ranges::find_if(boards, [](const auto &one) { return one["kind"_L1] == "plate"_L1; });
    QVERIFY(plate != boards.end());
    const auto id = (*plate)["feature"_L1].toString();
    QTRY_VERIFY(bench.row(id));
    QVERIFY2(bench.row(id)->text(0).startsWith(u"Mounting plate"_s), qPrintable(bench.row(id)->text(0)));
    QTRY_VERIFY2(bench.chip(id) == u"print"_s, qPrintable(bench.chip(id)));
}

// DLG-ELEC-06.S3 and A1; and the plate opens again with what it was given.
void ViewportModulesTest::plateIsRefusedAndMovedByKeys() {
    Bench bench;
    bench.insert(u"relay-module"_s, 0, 0);
    bench.insert(u"buck-converter-5v"_s, 40, 0);
    auto &panel = bench.mode<MountingPlateMode>().panel();
    bench.start<MountingPlateMode>(u"mounting_plate"_s);
    panel.fit().setCurrentIndex(1);
    bench.type(panel.sizes().field(u"length"_s), u"20 mm"_s);
    bench.type(panel.sizes().field(u"width"_s), u"20 mm"_s);
    QVERIFY(bench.answered<MountingPlateMode>());
    const auto *problem = bench.find<QLabel>(u"plateProblem"_s);
    QTRY_VERIFY2(problem->text().startsWith(u"The modules need at least "_s), qPrintable(problem->text()));
    QVERIFY(!bench.find<QPushButton>(u"plateOk"_s)->isEnabled());
    panel.fit().setCurrentIndex(0);
    QVERIFY(bench.answered<MountingPlateMode>());

    panel.setCurrent(u"library_part-2"_s);
    QCOMPARE(panel.current(), u"library_part-2"_s);
    const auto place = [&] { return bench.mode<MountingPlateMode>().answer()["modules"_L1][1]["to"_L1][0][0].toDouble(); };
    const double before = place();
    QTest::keyClick(&bench.view(), Qt::Key_Right);
    QTRY_VERIFY(bench.mode<MountingPlateMode>().isCurrent() && std::abs(place() - before - 1) < 1e-6);
    bench.type(panel.sizes().field(u"standoff"_s), u"8 mm"_s);
    QVERIFY(bench.answered<MountingPlateMode>());
    QTRY_VERIFY(bench.find<QPushButton>(u"plateOk"_s)->isEnabled());
    bench.find<QPushButton>(u"plateOk"_s)->click();
    QVERIFY(bench.ended());

    bench.mode<StepEdit>().edit(u"mounting_plate-1"_s);
    QVERIFY(bench.answered<MountingPlateMode>());
    QCOMPARE(panel.sizes().field(u"standoff"_s)->line()->text(), u"8 mm"_s);
    QVERIFY(std::abs(place() - before - 1) < 1e-6);
    QTRY_VERIFY(bench.find<QPushButton>(u"plateOk"_s)->isEnabled());
    bench.find<QPushButton>(u"plateOk"_s)->click();
    QVERIFY(bench.ended());
    const auto corner = bench.read(u"modules"_s)["boards"_L1].toArray();
    QCOMPARE(corner.size(), 3);
}

// R-ELEC-025 TC-2.
void ViewportModulesTest::inchProjectTakesABoardInMillimetres() {
    Bench bench;
    bench.run(u"set_units"_s, {{u"units"_s, u"in_decimals"_s}});
    auto &panel = bench.mode<ReferenceBoardMode>().panel();
    QVERIFY(bench.find<QMenu>(u"insertMenu"_s)->actions().contains(bench.tools().action(u"reference_board"_s)));
    bench.start<ReferenceBoardMode>(u"reference_board"_s);
    bench.type(panel.sizes().field(u"length"_s), u"100 mm"_s);
    bench.type(panel.sizes().field(u"width"_s), u"70 mm"_s);
    QVERIFY(bench.answered<ReferenceBoardMode>());
    QTRY_VERIFY(bench.find<QPushButton>(u"referenceOk"_s)->isEnabled());
    bench.find<QPushButton>(u"referenceOk"_s)->click();
    QVERIFY(bench.ended());

    const auto board = bench.read(u"modules"_s)["boards"_L1][0].toObject();
    const auto id = board["feature"_L1].toString();
    QCOMPARE(board["kind"_L1].toString(), u"reference"_s);
    QVERIFY(std::abs(board["length"_L1].toDouble() - 100) < 0.005 && std::abs(board["width"_L1].toDouble() - 70) < 0.005);
    QTRY_VERIFY2(bench.chip(id) == u"ref"_s, qPrintable(bench.chip(id)));
    QVERIFY(!bench.project.query(u"parts_list"_s).value_or(QByteArray()).contains("eference board"));

    bench.mode<StepEdit>().edit(id);
    QVERIFY(bench.answered<ReferenceBoardMode>());
    QCOMPARE(panel.sizes().field(u"length"_s)->line()->text(), u"100 mm"_s);
    QCOMPARE(panel.sizes().field(u"width"_s)->line()->text(), u"70 mm"_s);
}

// DLG-ELEC-07 E2, E3, S1 and A1.
void ViewportModulesTest::portsAndHolesOfAMeasuredBoard() {
    Bench bench;
    auto &mode = bench.mode<ReferenceBoardMode>();
    auto &panel = mode.panel();
    bench.start<ReferenceBoardMode>(u"reference_board"_s);
    bench.view().zoomToFit();
    panel.pattern().setCurrentIndex(2);
    QVERIFY(panel.holes().isVisible());
    panel.holes().add({{u"x"_s, 60}, {u"y"_s, 5}}); // the board is 50 long
    QVERIFY(bench.answered<ReferenceBoardMode>());
    const auto *problem = bench.find<QLabel>(u"referenceProblem"_s);
    QTRY_VERIFY2(problem->text().startsWith(u"Hole 1 is outside the board"_s), qPrintable(problem->text()));
    QVERIFY(!bench.find<QPushButton>(u"referenceOk"_s)->isEnabled());
    panel.holes().load({QJsonObject{{u"x"_s, 5}, {u"y"_s, 5}}});
    panel.pattern().setCurrentIndex(1);
    QVERIFY(!panel.holes().isVisible());
    QVERIFY(bench.answered<ReferenceBoardMode>());
    QTRY_COMPARE(mode.answer()["holes"_L1].toArray().size(), 4);

    // A click near the front edge adds a port there, at half its length.
    const auto corners = mode.answer()["corners"_L1].toArray();
    const auto middle = [&](int from, int to) {
        const render::Size size{double(bench.view().width()), double(bench.view().height())};
        const auto a = corners[from].toArray(), b = corners[to].toArray();
        const auto at = bench.view().camera().project({(a[0].toDouble() + b[0].toDouble()) / 2, (a[1].toDouble() + b[1].toDouble()) / 2, a[2].toDouble()}, size);
        return QPointF(at.at.x, at.at.y);
    };
    QTest::mouseClick(&bench.view(), Qt::LeftButton, {}, middle(0, 1).toPoint());
    QTRY_COMPARE(panel.ports().rows().value_or(QJsonArray()).size(), 1);
    const auto port = panel.ports().rows()->first().toObject();
    QCOMPARE(port["edge"_L1].toString(), u"front"_s);
    QVERIFY2(std::abs(port["distance"_L1].toDouble() - 25) <= 1, qPrintable(QString::number(port["distance"_L1].toDouble())));
    QVERIFY(bench.answered<ReferenceBoardMode>());
    bench.type(panel.sizes().field(u"below"_s), u"0 mm"_s); // nothing sticks out below
    QVERIFY(bench.answered<ReferenceBoardMode>());
    QTRY_VERIFY2(bench.find<QPushButton>(u"referenceOk"_s)->isEnabled(), qPrintable(problem->text()));
    bench.find<QPushButton>(u"referenceOk"_s)->click();
    QVERIFY(bench.ended());
    const auto board = bench.read(u"modules"_s)["boards"_L1][0];
    QCOMPARE(board["holes"_L1].toInt(), 4);
    QCOMPARE(board["ports"_L1].toArray().size(), 1);
}

// DLG-ELEC-01.I4: the card of the measured board leads to the tool.
void ViewportModulesTest::addBoardLeadsToTheMeasuredBoard() {
    Bench bench;
    bench.tools().start(u"board"_s);
    QTRY_VERIFY(bench.window.findChild<AddBoardDialog *>());
    auto *dialog = bench.window.findChild<AddBoardDialog *>();
    auto *card = dialog->findChild<TypeCard *>(u"boardReference"_s);
    QVERIFY(card->isEnabled());
    QVERIFY(!dialog->findChild<TypeCard *>(u"boardKicad"_s)->isEnabled());
    card->click();
    dialog->accept();
    QTRY_COMPARE(bench.tools().active(), u"reference_board"_s);
    QVERIFY(bench.mode<ReferenceBoardMode>().panel().isVisible());
}

// R-ELEC-023 TC-3, SCR-ELEC-09.E5, S2, S4 and I2.
void ViewportModulesTest::checkFindsTheRoomAndTheHole() {
    Bench bench;
    QVERIFY(module_case::superMiniInCase(bench.project));
    auto &mode = bench.mode<ModuleCheckMode>();
    auto &rows = mode.panel().rows();
    const auto texts = [&] {
        QStringList all;
        for (int i = 0; i < rows.count(); ++i)
            all << rows.item(i)->text();
        return all;
    };
    bench.tools().start(u"design_check"_s);
    QVERIFY(QTest::qWaitFor([&] { return !mode.isChecking(); }, 60000));
    QVERIFY(mode.panel().isVisible());
    QVERIFY2(texts().filter(u"OK: 3 mm clear around every part"_s).size() == 1, qPrintable(texts().join(u" | "_s)));
    QVERIFY2(texts().filter(u"OK: USB port lines up with the side hole"_s).size() == 1, qPrintable(texts().join(u" | "_s)));
    QCOMPARE(mode.panel().result().text(), u"No problems found."_s);
    emit rows.itemClicked(rows.item(0));
    QCOMPARE(bench.window.selection().items().front().body, "library_part-1");

    bench.run(u"edit_part"_s, {{u"feature"_s, u"library_part-1"_s}, {u"at"_s, module_case::at(22, 20, 8)}});
    QTRY_VERIFY(mode.panel().runAgain().isVisible());
    QVERIFY(mode.panel().result().text().startsWith(u"Out of date"_s));
    mode.panel().runAgain().click();
    QVERIFY(QTest::qWaitFor([&] { return !mode.isChecking(); }, 60000));
    QVERIFY2(texts().filter(u"Warning: USB port is 2 mm off the middle of the side hole"_s).size() == 1, qPrintable(texts().join(u" | "_s)));
    QTest::keyClick(&bench.view(), Qt::Key_Escape);
    QTRY_VERIFY(!mode.panel().isVisible());
    QVERIFY(bench.tools().active().isEmpty());
}

// R-LIB-017 TC-2.
void ViewportModulesTest::detailsSayWhatWasMeasured() {
    Bench bench;
    auto &rail = *bench.window.findChild<LibraryRail *>();
    QVERIFY(QTest::qWaitFor([&] { return !rail.isReading() && rail.parts() && rail.parts()->part(u"relay-module"_s); }, 20000));
    auto *search = rail.findChild<QLineEdit *>();
    search->setText(u"relay module"_s);
    QTest::keyClick(search, Qt::Key_Return); // opens the first
    auto *details = bench.find<LibraryDetails>(u"SCR-LIB-01.E4"_s);
    QTRY_COMPARE(details->part(), u"relay-module"_s);
    QStringList texts;
    for (const auto *label : details->findChildren<QLabel *>())
        if (label->isVisibleTo(details))
            texts << label->text();
    const auto all = texts.join(u" | "_s);
    QVERIFY2(all.contains(u"Board version: "_s) && all.contains(u"Pololu"_s), qPrintable(all));
    QVERIFY2(all.contains(u"Boards with this name differ between makers. Measure yours."_s), qPrintable(all));
}

QTEST_MAIN(ViewportModulesTest)
#include "viewport_modules_test.moc"
