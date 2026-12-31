// The safety checks in the window: the emergency stop of the mill (R-ELEC-035 TC-3), what a member confirms of a battery
// (R-ELEC-036 TC-2), and a cable that goes into a chain (R-ELEC-037 TC-3).
#include "battery_points.h"
#include "cable_panel.h"
#include "circuit_bench.h"
#include "length_field.h"
#include "model_tree.h"
#include "module_check_mode.h"
#include "safety_bench.h"
#include "selection.h"
#include "wrapped_label.h"

#include <QCheckBox>
#include <QListWidget>
#include <QPushButton>
#include <QTreeWidget>

namespace {

using namespace Qt::StringLiterals;

struct SafetyBench : circuit_bench::CircuitBench {
    ModuleCheckMode &check() const { return *window.findChild<ModuleCheckMode *>(); }
    QListWidget &rows() const { return check().panel().rows(); }
    QString result() const { return check().panel().result().text(); }
    CablePanel &cable() const { return *window.findChild<CablePanel *>(); }

    bool checked() const {
        const bool isDone = QTest::qWaitFor([this] { return !check().isChecking(); }, 60000);
        settleLayout();
        return isDone;
    }
    bool startCheck() const {
        window.tools().start(u"design_check"_s);
        return checked();
    }
    bool runAgain() const {
        if (!QTest::qWaitFor([this] { return check().panel().runAgain().isVisible(); }, 20000) || !result().startsWith(u"Out of date"_s))
            return false;
        check().panel().runAgain().click();
        return checked();
    }
    QListWidgetItem *row(const QString &start) const {
        for (int i = 0; i < rows().count(); ++i)
            if (rows().item(i)->text().startsWith(start))
                return rows().item(i);
        return nullptr;
    }
    QByteArray told() const {
        QStringList all{result()};
        for (int i = 0; i < rows().count(); ++i)
            all << rows().item(i)->text();
        return all.join(u" | "_s).toUtf8();
    }
    void tick(const QString &point) const {
        auto *box = check().panel().findChild<BatteryPoints *>()->findChild<QCheckBox *>(u"battery_"_s + point);
        QVERIFY2(box && box->isVisible(), qPrintable(point));
        box->click();
        QVERIFY(project.waitForRebuild(120000));
        settleLayout();
    }
    void type(const QString &field, const QString &text) const {
        auto *length = cable().findChild<LengthField *>(field);
        QVERIFY2(length && length->isVisible(), qPrintable(field));
        length->setFocus();
        length->selectAll();
        QTest::keyClicks(length, text);
        QTest::keyClick(length, Qt::Key_Return);
        settleLayout();
    }
    QTreeWidgetItem *inTree(const QString &text) const {
        const auto found = window.findChild<QTreeWidget *>(u"parts"_s)->findItems(text, Qt::MatchExactly | Qt::MatchRecursive);
        return found.isEmpty() ? nullptr : found.first();
    }
};

} // namespace

class ViewportSafetyTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theStopOfTheMill();
    void aStopThatIsNotConnected();
    void aMachineWithoutAStop();
    void theChecklistOfABattery();
    void aCableGoesIntoAChain();
    void aCableFollowsPoints();
};

VIEWPORT_INIT_TEST_CASE(ViewportSafetyTest)

// R-ELEC-035 TC-3, SCR-ELEC-09.E2, E7, S2, S4 and I2.
void ViewportSafetyTest::theStopOfTheMill() {
    SafetyBench bench;
    QVERIFY(safety_bench::mill(bench.project) && safety_bench::stopBreaks(bench.project) && bench.circuitReady());
    QVERIFY(bench.startCheck());
    QVERIFY2(bench.row(u"OK: The E-stop breaks the mill's power through the relay."_s), bench.told());
    QVERIFY2(bench.result().startsWith(u"No problems found."_s), bench.told());
    QCOMPARE(bench.words(bench.check().panel(), u"modulePromise"_s), u"This check helps you to find mistakes. It does not certify a machine."_s);
    const auto limits = bench.words(bench.check().panel(), u"moduleLimits"_s);
    QVERIFY2(limits.contains(u"whether the E-stop stays pressed in"_s), qPrintable(limits));
    QVERIFY2(limits.contains(u"Not checked: a short circuit"_s), qPrintable(limits));

    for (const auto &[from, to] : {std::pair{u"U1.5V"_s, u"S1.1"_s}, std::pair{u"S1.2"_s, u"K1.VDD"_s}, std::pair{u"K1.GND"_s, u"U1.GND2"_s}})
        QVERIFY(bench.make(u"delete_loose_wire"_s, {{u"from"_s, from}, {u"to"_s, to}}));
    QVERIFY(safety_bench::stopOnlyTells(bench.project));
    QVERIFY(bench.runAgain());
    QCOMPARE(bench.rows().item(0)->text(), u"Error: The E-stop only tells the ESP32 DevKitC V4. It must cut motor power itself, or through a relay."_s);
    QVERIFY2(bench.result().startsWith(u"1 problem(s) found."_s), bench.told());
    emit bench.rows().itemClicked(bench.rows().item(0));
    QCOMPARE(bench.window.selection().items().size(), 1u);
    QCOMPARE(bench.window.selection().items().front().body, "library_part-2");
}

// SCR-ELEC-09.S5: a stop that is not connected, and a machine without one.
void ViewportSafetyTest::aStopThatIsNotConnected() {
    SafetyBench bench;
    QVERIFY(safety_bench::mill(bench.project) && bench.circuitReady() && bench.startCheck());
    QVERIFY2(bench.row(u"Warning: The E-stop has a contact that is connected to nothing"_s), bench.told());
}

void ViewportSafetyTest::aMachineWithoutAStop() {
    SafetyBench bench;
    QVERIFY(circuit_parts::insert(bench.project, u"motor-supply-dc"_s) && circuit_parts::insert(bench.project, u"mill-motor"_s, 200));
    QVERIFY(safety_bench::wire(bench.project, {{u"PS1.+"_s, u"M1.1"_s}, {u"M1.2"_s, u"PS1.-"_s}}) && bench.circuitReady() && bench.startCheck());
    QVERIFY2(bench.row(u"Not checked: There is no E-stop in the circuit"_s), bench.told());
    QVERIFY2(bench.result().contains(u"1 thing(s) could not be checked."_s), bench.told());
}

// R-ELEC-036 TC-2, SCR-ELEC-09.E3, S3 and I3.
void ViewportSafetyTest::theChecklistOfABattery() {
    SafetyBench bench;
    QVERIFY(module_case::insert(bench.project, u"lipo-battery"_s, 0, 0) && bench.circuitReady() && bench.startCheck());
    QVERIFY2(bench.row(u"Warning: Battery: 0 of 3 points confirmed"_s), bench.told());
    for (const auto &point : {u"protected"_s, u"fuse"_s, u"edges"_s})
        bench.tick(point);
    QVERIFY(bench.runAgain());
    QVERIFY2(bench.row(u"OK: Battery: 3 of 3 points confirmed"_s), bench.told());

    QVERIFY(bench.make(u"edit_part"_s, {{u"feature"_s, u"library_part-1"_s}, {u"size"_s, u"Pimoroni 500 mAh"_s}}) && bench.runAgain());
    QVERIFY2(bench.row(u"Warning: Battery: 0 of 3 points confirmed"_s), bench.told()); // another battery
    bench.project.undo();
    QVERIFY(bench.circuitReady() && bench.runAgain());

    const auto path = QDir(bench.folder.path()).filePath(u"battery.hackcad"_s);
    QVERIFY(bench.project.save(path) && bench.project.open(path) && bench.circuitReady() && bench.startCheck());
    QVERIFY2(bench.row(u"OK: Battery: 3 of 3 points confirmed"_s), bench.told());
}

// R-ELEC-037 TC-3, SCR-ELEC-06.E6 and S4, SCR-ELEC-09.E6.
void ViewportSafetyTest::aCableGoesIntoAChain() {
    SafetyBench bench;
    QVERIFY(safety_bench::slide(bench.project) && bench.circuitReady() && bench.startCheck());
    QVERIFY2(bench.row(u"Warning: The "_s), bench.told());
    QVERIFY(bench.start(u"wiring"_s));
    const auto question = bench.words(bench.cable(), u"cableWords"_s);
    QVERIFY2(question.endsWith(u" moves. How does its cable travel?"_s), qPrintable(question));
    QVERIFY(bench.press(bench.cable(), u"cableChain"_s)); // no thickness is known yet
    settleLayout();
    QVERIFY(!bench.inTree(u"Cable chain"_s));
    bench.type(u"cableThickness"_s, u"6 mm"_s);
    bench.type(u"cableBend"_s, u"25 mm"_s);
    QVERIFY(bench.press(bench.cable(), u"cableChain"_s) && bench.circuitReady());
    QTRY_VERIFY(bench.inTree(u"Cable chain"_s));
    QTRY_VERIFY(bench.words(bench.cable(), u"cableFacts"_s).startsWith(u"Cable chain: 360 mm long, 36 links, bent to 28 mm, for 500 mm of travel."_s));
    QVERIFY(bench.startCheck());
    QVERIFY2(bench.row(u"OK: "_s) && bench.told().contains("is in a cable chain: 360 mm long"), bench.told());
}

// R-ELEC-037.C2: a point is added, moved by its numbers and taken away.
void ViewportSafetyTest::aCableFollowsPoints() {
    SafetyBench bench;
    QVERIFY(circuit_parts::insert(bench.project, u"led-red"_s) && circuit_parts::insert(bench.project, u"led-red"_s, 60));
    QVERIFY(safety_bench::wire(bench.project, {{u"D1.1"_s, u"D2.1"_s}}) && bench.circuitReady() && bench.start(u"wiring"_s));
    bench.wiring().table().selectRow(0);
    settleLayout();
    bench.type(u"cableThickness"_s, u"3 mm"_s);
    QVERIFY(bench.press(bench.cable(), u"cableMake"_s) && bench.circuitReady());
    QVERIFY(bench.press(bench.cable(), u"cableAddPoint"_s) && bench.circuitReady());
    QTRY_VERIFY(bench.cable().findChild<LengthField *>(u"cablePoint_0_2"_s));
    bench.type(u"cablePoint_0_2"_s, u"40 mm"_s);
    QVERIFY(bench.circuitReady());
    const auto cables = QJsonDocument::fromJson(bench.project.query(u"wiring_list"_s, "{}").value_or(QByteArray()))["cables"_L1].toArray();
    QCOMPARE(cables.size(), 1);
    QCOMPARE(cables[0]["points"_L1][0][2].toDouble(), 40.0);
    QVERIFY(bench.press(bench.cable(), u"cablePointDelete_0"_s) && bench.circuitReady());
    QVERIFY(bench.press(bench.cable(), u"cableDelete"_s) && bench.circuitReady());
    QVERIFY(!bench.inTree(u"Cable chain"_s));
}

QTEST_MAIN(ViewportSafetyTest)
#include "viewport_safety_test.moc"
