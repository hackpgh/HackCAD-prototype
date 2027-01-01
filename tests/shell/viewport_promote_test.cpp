// Promote in the window: from the night light on a breadboard to a milled board and to a perfboard (R-ELEC-017 TC-4, step 7 of the
// tutorial), the names of the rails, a blank that is too small, the machine and its bits, and a dialog that is given up; DLG-ELEC-02.
#include "board_mill.h"
#include "bit_library.h"
#include "cam_mode.h"
#include "machine_library.h"
#include "process_chips.h"
#include "promote_dialog.h"
#include "proto_bench.h"
#include "stock_library.h"

#include <QComboBox>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QToolButton>

namespace {

using namespace Qt::StringLiterals;

struct PromoteBench : proto_bench::ProtoBench {
    QPointer<PromoteDialog> dialog;

    bool ask(const QString &words) {
        const auto *menu = window.findChild<QMenu *>(u"promoteMenu"_s);
        for (auto *action : menu->actions())
            if (action->text() == words)
                action->trigger();
        dialog = window.findChild<PromoteDialog *>();
        return dialog && settled();
    }
    bool settled() const {
        return QTest::qWaitFor([this] { return !dialog || (!dialog->isReading() && !window.findChild<CamMode *>()->machines().isReading() && !window.findChild<CamMode *>()->bits().isReading()); }, 30000) && ready();
    }
    template <typename Widget> Widget *in(const QString &name) const { return dialog->findChild<Widget *>(name); }
    QString words(const QString &name) const {
        const auto *label = in<QLabel>(name);
        return label->isHidden() ? QString() : label->text();
    }
    bool isOn(const QString &name) const { return in<QRadioButton>(name)->isChecked(); }
    bool choose(const QString &name, const QString &words) const {
        auto *list = in<QComboBox>(name);
        const int index = list->findText(words);
        if (index < 0)
            return false;
        list->setCurrentIndex(index);
        emit list->activated(index);
        return settled();
    }
    QPushButton *promote() const { return dialog->findChild<QPushButton *>(u"DLG-ELEC-02.E7"_s); }
    bool press() const {
        promote()->click();
        return QTest::qWaitFor([this] { return !dialog; }, 10000) && ready();
    }
    /** The board that was made last. */
    QJsonObject board() const {
        const auto last = layouts().last().toObject();
        const auto view = last[u"type"] == "milled"_L1 ? u"board"_s : u"proto_board"_s;
        auto read = QJsonDocument::fromJson(project.query(view, QJsonDocument(QJsonObject{{u"layout"_s, last[u"id"]}}).toJson()).value_or("{}")).object();
        read[u"type"_s] = last[u"type"];
        return read;
    }
    QJsonArray layouts() const { return QJsonDocument::fromJson(project.query(u"netlist"_s, "{}").value_or("{}")).object()[u"layouts"].toArray(); }
};

class TestPromote : public QObject {
    Q_OBJECT
private slots:
    void theNightLightBecomesAMilledBoard();
    void theNightLightBecomesAPerfboard();
    void aRailWithoutANameIsAskedFor();
    void aBlankThatIsTooSmallIsRefused();
    void theMachineAndTheBitsOfTheSpaceAreOffered();
    void theSideOfTheParts();
    void escapeChangesNothing();
    void onlyABoardWithHolesIsPromoted();
};

// trace: TC R-ELEC-017.TC-4, R-ELEC-017.C1, C4, C5, DLG-ELEC-02.E1, E2, E3, E4, E5, E7, S3, I1, I2, A1, SCR-ELEC-01.E10
void TestPromote::theNightLightBecomesAMilledBoard() {
    PromoteBench bench;
    QVERIFY2(bench.nightLight(), qPrintable(bench.project.problem()));
    QVERIFY(bench.ask(u"Milled board"_s));
    const auto *size = bench.in<QComboBox>(u"promoteSize"_s);
    QCOMPARE(size->currentText(), u"Fit to parts"_s);
    QCOMPARE(bench.dialog->focusWidget(), static_cast<const QWidget *>(size));
    QVERIFY(size->findText(u"70 × 50 mm"_s) > 0 && size->findText(u"100 × 70 mm"_s) > 0);
    QVERIFY(bench.isOn(u"promoteSingle"_s) && bench.isOn(u"promoteBare"_s) && bench.isOn(u"promoteJumpers"_s));
    QCOMPARE(bench.in<QComboBox>(u"promoteMachine"_s)->currentText(), u"Shapeoko 3 XL"_s);
    QCOMPARE(bench.in<QComboBox>(u"promoteBit"_s)->currentText(), u"30° V-bit, 0.1 mm tip"_s);
    QCOMPARE(bench.words(u"promoteRules"_s), u"Traces 0.6 mm, gaps 0.4 mm"_s);
    QCOMPARE(bench.words(u"promoteUnwired"_s), u"9 connections are not wired yet. The board will include them."_s);
    QCOMPARE(bench.words(u"promoteProblem"_s), QString());
    QVERIFY(bench.choose(u"promoteSize"_s, u"70 × 50 mm"_s));
    QVERIFY(bench.promote()->isEnabled() && bench.promote()->isDefault());
    QVERIFY(bench.press());

    QCOMPARE(bench.board()[u"type"].toString(), u"milled"_s);
    QCOMPARE(bench.board()[u"parts"].toArray().size(), 6);
    QCOMPARE(bench.board()[u"width"].toDouble(), 70.0);
    QCOMPARE(bench.board()[u"airwires"].toArray().size(), 10);
    QCOMPARE(bench.layouts().size(), 2);
    QVERIFY(bench.mode().isShown() && bench.mode().page().paper().part(u"U1"_s).size() > 0); // the new board is open
    const auto chips = bench.window.findChild<ModelTree *>()->findChildren<ProcessChip *>();
    QVERIFY(std::ranges::any_of(chips, [](const auto *chip) { return chip->process() == "cnc"_L1; }));
    bench.project.undo(); // one step
    QCOMPARE(bench.layouts().size(), 1);
}

// trace: R-ELEC-017.C10, DLG-ELEC-02.E8
void TestPromote::theNightLightBecomesAPerfboard() {
    PromoteBench bench;
    QVERIFY(bench.nightLight());
    QVERIFY(bench.ask(u"Perfboard"_s));
    QVERIFY(!bench.in<QComboBox>(u"promoteBit"_s) && !bench.in<QRadioButton>(u"promoteSingle"_s));
    auto *columns = bench.in<QSpinBox>(u"promoteColumns"_s);
    QCOMPARE(columns->value(), 24);
    QVERIFY(!columns->isEnabled());
    QVERIFY(bench.promote()->isEnabled());
    QVERIFY(bench.choose(u"promoteHoles"_s, u"Columns × rows"_s));
    QVERIFY(columns->isEnabled());
    columns->setValue(5);
    QVERIFY(bench.settled());
    QVERIFY2(bench.words(u"promoteTooSmall"_s).startsWith("These parts need at least "_L1), qPrintable(bench.words(u"promoteTooSmall"_s)));
    QVERIFY(!bench.promote()->isEnabled());
    columns->setValue(40);
    bench.in<QSpinBox>(u"promoteRows"_s)->setValue(30);
    QVERIFY(bench.settled());
    QVERIFY(bench.press());
    QCOMPARE(bench.board()[u"type"].toString(), u"perfboard"_s);
    QCOMPARE(bench.board()[u"parts"].toArray().size(), 6);
}

// trace: R-ELEC-017.C3, C7, DLG-ELEC-02.E6, S2
void TestPromote::aRailWithoutANameIsAskedFor() {
    PromoteBench bench;
    QVERIFY(bench.half() && bench.change(u"place_in_holes"_s, {{u"library"_s, u"resistor"_s}, {u"hole"_s, u"i5"_s}, {u"to_hole"_s, u"+5"_s}}) &&
            bench.change(u"place_in_holes"_s, {{u"library"_s, u"resistor"_s}, {u"hole"_s, u"i9"_s}, {u"to_hole"_s, u"+9"_s}}) && bench.add(u"led-red"_s, u"D"_s));
    QVERIFY(bench.ask(u"Milled board"_s));
    QCOMPARE(bench.words(u"promoteBeside"_s), u"1 part is not on the breadboard: D1. It will be added beside the others."_s);
    QVERIFY(!bench.promote()->isEnabled());
    auto *name = bench.in<QComboBox>(u"promoteRail+"_s);
    QVERIFY(name && name->isVisible());
    QVERIFY(name->findText(u"3V3"_s) >= 0);
    name->setEditText(u"VBAT"_s);
    QVERIFY(bench.settled());
    QCOMPARE(bench.words(u"promoteProblem"_s), QString());
    QVERIFY(name->isVisible());
    QVERIFY(bench.press());
    const auto nets = QJsonDocument::fromJson(bench.project.query(u"netlist"_s, "{}").value_or("{}")).object()[u"nets"].toArray();
    QVERIFY(std::ranges::any_of(nets, [](const auto &net) { return net[u"name"].toString() == "VBAT"_L1; }));
}

// trace: R-ELEC-017.C8, DLG-ELEC-02.S1
void TestPromote::aBlankThatIsTooSmallIsRefused() {
    PromoteBench bench;
    QVERIFY(bench.nightLight());
    QVERIFY(bench.ask(u"Milled board"_s));
    LibraryStock blank;
    blank.material = u"Circuit board"_s;
    blank.actual = {.thickness = 1.6, .width = 30, .length = 20};
    bench.dialog->showBlanks({blank}); // a blank of the space
    QVERIFY(bench.choose(u"promoteSize"_s, u"30 × 20 mm"_s));
    const auto words = bench.words(u"promoteTooSmall"_s);
    QVERIFY2(words.startsWith("These parts need at least "_L1) && words.endsWith(" mm. Pick a larger blank."_L1), qPrintable(words));
    QVERIFY(!bench.promote()->isEnabled());
    QVERIFY(bench.choose(u"promoteSize"_s, u"Fit to parts"_s));
    QVERIFY(bench.promote()->isEnabled());
}

// trace: R-ELEC-017.C4, R-ELEC-018.C1, DLG-ELEC-02.E3
void TestPromote::theMachineAndTheBitsOfTheSpaceAreOffered() {
    PromoteBench bench;
    const QTemporaryDir space;
    QVERIFY(board_mill::addMachine(bench.folder.path(), true) && cam_board::fill(space.path()));
    bench.app.settings.setSpaceFolder(space.path());
    QVERIFY(bench.nightLight());
    QVERIFY(bench.ask(u"Milled board"_s));
    QCOMPARE(bench.in<QComboBox>(u"promoteMachine"_s)->currentText(), u"Board mill"_s);
    const auto *bits = bench.in<QComboBox>(u"promoteBit"_s);
    QCOMPARE(bits->currentText(), u"30° V-bit, fine tip"_s);
    QCOMPARE(bits->count(), 3); // no drill, no mill, and the usual one
    QVERIFY(bench.choose(u"promoteBit"_s, u"60° V-bit"_s));
    const auto rules = bench.words(u"promoteRules"_s);
    QVERIFY2(rules != "Traces 0.6 mm, gaps 0.4 mm"_L1, qPrintable(rules));
    QVERIFY(bench.press());
    QCOMPARE(bench.board()[u"rules"][u"bit"][u"angle"].toDouble(), 60.0);
}

// trace: DLG-ELEC-02.E2, E4, E5
void TestPromote::theSideOfTheParts() {
    PromoteBench bench;
    QVERIFY(bench.nightLight());
    QVERIFY(bench.ask(u"Milled board"_s));
    bench.in<QRadioButton>(u"promoteOnCopper"_s)->click();
    bench.in<QRadioButton>(u"promoteSmallest"_s)->click();
    QCOMPARE(bench.dialog->wanted()[u"side"].toString(), u"bottom"_s);
    QCOMPARE(bench.dialog->wanted()[u"priority"].toString(), u"size"_s);
    bench.in<QRadioButton>(u"promoteDouble"_s)->click();
    QCOMPARE(bench.dialog->wanted()[u"side"].toString(), u"top"_s);
    QVERIFY(!bench.in<QRadioButton>(u"promoteBare"_s)->isVisible()); // with copper on both there is no bare side
    bench.in<QRadioButton>(u"promoteSingle"_s)->click();
    QVERIFY(bench.settled());
    QVERIFY(bench.press());
    const auto parts = bench.board()[u"parts"].toArray();
    QVERIFY(std::ranges::all_of(parts, [](const auto &part) { return part[u"side"].toString() == "bottom"_L1; }));
}

// trace: DLG-ELEC-02.I3
void TestPromote::escapeChangesNothing() {
    PromoteBench bench;
    QVERIFY(bench.nightLight());
    QVERIFY(bench.ask(u"Milled board"_s));
    QTest::keyClick(bench.dialog, Qt::Key_Escape);
    QVERIFY(QTest::qWaitFor([&bench] { return !bench.dialog; }, 10000));
    QCOMPARE(bench.layouts().size(), 1);
    QVERIFY(bench.board()[u"type"].toString().startsWith("breadboard"_L1));
}

// trace: SCR-ELEC-01.E10
void TestPromote::onlyABoardWithHolesIsPromoted() {
    PromoteBench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 40}, {u"height"_s, 30}, {u"copper"_s, 1}}) && bench.open());
    QVERIFY(!bench.window.findChild<QToolButton *>(u"SCR-ELEC-01.E10"_s)->isVisible());
    QVERIFY(bench.half());
}

} // namespace

QTEST_MAIN(TestPromote)
#include "viewport_promote_test.moc"
