// The tool Wiring in the window: pins are clicked in the view (R-ELEC-031 TC-3), a length is typed and a wire deleted, and a pin list
// is pasted (R-ELEC-033 TC-3); SCR-ELEC-06.
#include "circuit_bench.h"
#include "exported.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QSignalSpy>

#include <algorithm>
#include <utility>
#include <vector>

namespace {

using namespace Qt::StringLiterals;
using circuit_bench::CircuitBench;

struct WiringBench : CircuitBench {
    LooseWires &wires() const { return wiring().wires(); }
    QTableWidget &table() const { return wiring().table(); }

    /** The two sides of the housing, which are printed, and what is bought for it. */
    bool toaster() const {
        return joinery_table::board(project, 1, u"Front"_s, {-1.5, -1.5, 0}, {8, 0.1, 2}) && joinery_table::board(project, 2, u"Back"_s, {-1.5, 4, 0}, {8, 0.1, 2}) &&
               insert(u"esp32-c3-devkitm-1"_s) && insert(u"ws2812b-strip"_s, 0, 70) && insert(u"drv8833-driver"_s, 60) && insert(u"gear-motor-n20"_s, 110) &&
               circuitReady();
    }
    void lookDown() const {
        const auto down = render::direction(StandardView::top);
        window.viewport().setCamera({{55, 20, 0}, down.azimuth, down.elevation, 220, false});
        settleLayout();
    }
    /** Where the view shows a pin. */
    QPointF seen(const QString &pin) const {
        const auto pins = wires().list()[u"pins"].toArray();
        for (const auto &one : pins)
            if (one[u"pin"].toString() == pin) {
                const auto at = one[u"model_at"].toArray();
                const auto &view = window.viewport();
                const auto spot = view.camera().project({at[0].toDouble(), at[1].toDouble(), at[2].toDouble()}, {double(view.width()), double(view.height())}).at;
                return {spot.x, spot.y};
            }
        return {-1, -1};
    }
    /** Clicks a pin in the view, and takes it from the list when several are close together. */
    void clickPin(const QString &pin) const {
        const auto at = seen(pin);
        auto &view = window.viewport();
        QVERIFY2(view.rect().contains(at.toPoint()), qPrintable(pin));
        wires().setChoose([pin](const QList<LooseWires::Pin> &pins, const QPoint &, const std::function<void(const QString &)> &picked) {
            QVERIFY2(std::ranges::any_of(pins, [&](const auto &one) { return one.id == pin; }), qPrintable(pin));
            picked(pin);
        });
        const auto send = [&](QEvent::Type type, Qt::MouseButton button, Qt::MouseButtons buttons) {
            QMouseEvent event(type, at, view.mapToGlobal(at), button, buttons, {});
            QApplication::sendEvent(&view, &event);
        };
        send(QEvent::MouseMove, Qt::NoButton, Qt::NoButton);
        send(QEvent::MouseButtonPress, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, Qt::LeftButton, Qt::NoButton);
    }
    int netPins() const {
        const auto text = project.query(u"netlist"_s, "{}");
        int count = 0;
        const auto nets = QJsonDocument::fromJson(text.value_or("{}")).object()[u"nets"].toArray();
        for (const auto &net : nets)
            count += int(net[u"pins"].toArray().size());
        return count;
    }
};

const std::vector<std::pair<QString, QString>> SEVEN{{u"LS1.DIN"_s, u"U1.GPIO8"_s}, {u"LS1.5V"_s, u"U1.5V_1"_s},  {u"LS1.GND"_s, u"U1.GND1"_s}, {u"U2.AIN1"_s, u"U1.GPIO4"_s},
                                                     {u"U2.AIN2"_s, u"U1.GPIO5"_s}, {u"U2.AOUT1"_s, u"M1.1"_s}, {u"U2.AOUT2"_s, u"M1.2"_s}};

} // namespace

class ViewportWiringTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theToaster();
    void lengthsAndDeleting();
    void theFirstPin();
    void aPinList();
    void aPresetWithoutItsParts();
};

VIEWPORT_INIT_TEST_CASE(ViewportWiringTest)

// R-ELEC-031 TC-3
void ViewportWiringTest::theToaster() {
    const WiringBench bench;
    QVERIFY(bench.toaster());
    const auto before = exportedStl(bench.project);
    QVERIFY(before.size() > 84);
    QVERIFY(bench.start(u"wiring"_s));
    bench.lookDown();
    QVERIFY(bench.wiring().isShown());
    for (const auto &[from, to] : SEVEN) {
        bench.clickPin(from);
        bench.clickPin(to);
        QVERIFY(bench.circuitReady());
        QCOMPARE(bench.words(bench.wiring().panel(), u"wiringProblem"_s), QString());
    }
    QCOMPARE(bench.table().rowCount(), 7);
    for (int row = 0; row < 7; ++row)
        QVERIFY2(bench.cell(bench.table(), row, 3).contains(QRegularExpression(u"[0-9]"_s)), qPrintable(bench.cell(bench.table(), row, 3)));
    QVERIFY2(bench.wiring().below().total().text().startsWith(u"7 connections"_s), qPrintable(bench.wiring().below().total().text()));
    QCOMPARE(bench.wires().drawnWires(), 7);

    auto *shows = bench.window.findChild<QAbstractButton *>(u"wiringShow"_s);
    QVERIFY(shows && shows->isChecked());
    auto &view = bench.window.viewport();
    const auto with = view.grab().toImage();
    shows->click();
    QCOMPARE(bench.wires().drawnWires(), 0);
    settleLayout();
    QVERIFY(with != view.grab().toImage());
    shows->click();
    QCOMPARE(bench.wires().drawnWires(), 7);
    QCOMPARE(exportedStl(bench.project), before);
}

// SCR-ELEC-06.E7, I3; R-ELEC-031 C2, C5
void ViewportWiringTest::lengthsAndDeleting() {
    const WiringBench bench;
    QVERIFY(bench.toaster());
    QVERIFY(bench.make(u"connect_wire"_s, {{u"from"_s, u"LS1.DIN"_s}, {u"to"_s, u"U1.GPIO8"_s}}));
    QVERIFY(bench.make(u"connect_wire"_s, {{u"from"_s, u"U2.AIN1"_s}, {u"to"_s, u"U1.GPIO4"_s}}));
    QVERIFY(bench.start(u"wiring"_s));
    QCOMPARE(bench.table().rowCount(), 2);
    bench.table().selectRow(0);
    const auto worked = bench.cell(bench.table(), 0, 3);
    auto &panel = bench.wiring().panel();
    auto *length = panel.findChild<QLineEdit *>(u"wiringLength"_s);
    QVERIFY(length && length->isVisible());
    length->setFocus();
    length->selectAll();
    QTest::keyClicks(length, u"250"_s);
    QTest::keyClick(length, Qt::Key_Return);
    QVERIFY(bench.circuitReady());
    QVERIFY2(bench.cell(bench.table(), 0, 3).contains(u"typed"_s), qPrintable(bench.cell(bench.table(), 0, 3)));
    QVERIFY(bench.press(panel, u"wiringClear"_s));
    QVERIFY(bench.circuitReady());
    QCOMPARE(bench.cell(bench.table(), 0, 3), worked);

    const int pins = bench.netPins();
    bench.table().setFocus();
    QTest::keyClick(&bench.table(), Qt::Key_Delete);
    QVERIFY(bench.circuitReady());
    QCOMPARE(bench.table().rowCount(), 1);
    QVERIFY(bench.netPins() < pins);
    bench.project.undo();
    QVERIFY(bench.circuitReady());
    QCOMPARE(bench.table().rowCount(), 2);
    QCOMPARE(bench.netPins(), pins);
}

// A refusal says why and keeps the first pin; Esc drops the pin, then ends the tool.
void ViewportWiringTest::theFirstPin() {
    const WiringBench bench;
    QVERIFY(bench.insert(u"esp32-devkitc-v4"_s) && bench.insert(u"led-red"_s, 60) && bench.circuitReady());
    QVERIFY(bench.start(u"wiring"_s));
    bench.lookDown();
    const auto &panel = bench.wiring().panel();
    bench.clickPin(u"D1.1"_s);
    QVERIFY(bench.wiring().hint().value_or(QString()).startsWith(u"Click where"_s));
    bench.clickPin(u"U1.GPIO34"_s);
    QVERIFY(bench.circuitReady());
    QCOMPARE(bench.table().rowCount(), 0);
    QVERIFY2(bench.words(panel, u"wiringProblem"_s).contains(u"input only"_s), qPrintable(bench.words(panel, u"wiringProblem"_s)));
    QVERIFY(bench.wiring().hint().value_or(QString()).startsWith(u"Click where"_s));
    QTest::keyClick(&bench.window.viewport(), Qt::Key_Escape);
    QVERIFY(bench.wiring().isShown());
    QVERIFY(bench.wiring().hint().value_or(QString()).startsWith(u"Click a pin"_s));
    QTest::keyClick(&bench.window.viewport(), Qt::Key_Escape);
    QVERIFY(!bench.wiring().isShown());
}

// R-ELEC-033 TC-3
void ViewportWiringTest::aPinList() {
    const WiringBench bench;
    int along = 0;
    for (const auto *part : {"arduino-nano", "resistor", "resistor", "led-red", "tactile-button", "photoresistor"})
        QVERIFY(bench.insert(QString::fromLatin1(part), 40.0 * along++));
    QVERIFY(bench.start(u"wiring"_s));
    QGuiApplication::clipboard()->setText(u"U1 5V -> LDR1 1 : 5V\nU1 D2 -> S1 1\nU1 D9 -> R1 1\nR1 2 -> D1 1\nU1 A0 -> LDR1 2\nLDR1 2 -> R2 1\n"
                                          "U1 GND1 -> U1 GND2 : GND\nU1 GND1 -> D1 2\nU1 GND1 -> S1 2\nU1 GND1 -> R2 2\nU1 D99 -> R1 1\n"_s);
    QVERIFY(bench.press(bench.wiring().panel(), u"SCR-ELEC-06.E3"_s));
    auto *dialog = bench.wiring().dialog();
    QVERIFY(dialog);
    QVERIFY(QTest::qWaitFor([&] { return !dialog->isReading(); }, 20000));
    const auto &lines = *dialog->findChild<QTableWidget *>(u"pasteLines"_s);
    QCOMPARE(lines.rowCount(), 11);
    int ticked = 0, wrong = 0;
    for (int row = 0; row < lines.rowCount(); ++row) {
        ticked += lines.item(row, 0)->checkState() == Qt::Checked ? 1 : 0;
        wrong += bench.cell(lines, row, lines.columnCount() - 1) == u"Good"_s ? 0 : 1;
    }
    QCOMPARE(ticked, 10);
    QCOMPARE(wrong, 1);
    QCOMPARE(bench.netPins(), 0);
    QVERIFY(bench.press(*dialog, u"pasteAdd"_s));
    QVERIFY(bench.circuitReady());
    QCOMPARE(bench.netPins(), 16);
    bench.project.undo();
    QVERIFY(bench.circuitReady());
    QCOMPARE(bench.netPins(), 0);
    QCOMPARE(bench.table().rowCount(), 0);
}

// SCR-ELEC-06.S2
void ViewportWiringTest::aPresetWithoutItsParts() {
    const WiringBench bench;
    QVERIFY(bench.insert(u"esp32-devkitc-v4"_s) && bench.insert(u"tmc2209-driver"_s, 60));
    for (const double x : {120., 180.})
        QVERIFY(bench.insert(u"stepper-motor-nema-17"_s, x));
    QVERIFY(bench.start(u"wiring"_s));
    const auto &presets = bench.wiring().presets();
    QVERIFY(QTest::qWaitFor([&] { return !presets.isReading(); }, 20000));
    QVERIFY(bench.chooseText(*presets.findChild<QComboBox *>(u"SCR-ELEC-06.E2"_s), u"2-axis stepper controller"_s));
    settleLayout();
    QCOMPARE(bench.words(presets, u"presetWords"_s), u"This preset needs 2 stepper drivers. The project has 1."_s);
    const QSignalSpy wanted(&presets, &PresetRow::libraryWanted);
    QVERIFY(bench.press(presets, u"presetAct"_s));
    QCOMPARE(wanted.size(), 1);
    QCOMPARE(bench.table().rowCount(), 0);
}

QTEST_MAIN(ViewportWiringTest)
#include "viewport_wiring_test.moc"
