// The tool Pin map in the window: the emulator's controls with an ADC (R-ELEC-032 TC-3), a pin that is refused, names in code and the
// Arduino header; SCR-ELEC-07.
#include "circuit_bench.h"

#include <QRegularExpression>

#include <map>

namespace {

using namespace Qt::StringLiterals;
using circuit_bench::CircuitBench;

struct MapBench : CircuitBench {
    QTableWidget &table() const { return pinMap().table(); }
    PinMapPanel &panel() const { return pinMap().panel(); }
    QComboBox &list(const QString &name) const { return *panel().findChild<QComboBox *>(name); }
    int row(const QString &pin) const { return rowOf(table(), pin); }
    QString wiredTo(const QString &pin) const { return cell(table(), row(pin), 2); }
    bool choosePin(const QString &pin) const {
        table().selectRow(row(pin));
        settleLayout();
        return row(pin) >= 0;
    }
    QString problem() const { return words(panel(), u"pinProblem"_s); }
    void rename(const QString &name) const {
        auto *field = panel().findChild<QWidget *>(u"SCR-ELEC-07.E6"_s)->findChild<QLineEdit *>(u"pinName"_s);
        if (!field)
            field = panel().findChild<QLineEdit *>();
        QVERIFY(field && field->isVisible());
        field->setFocus();
        field->selectAll();
        QTest::keyClicks(field, name);
        QTest::keyClick(field, Qt::Key_Return);
        QVERIFY(circuitReady());
    }
};

} // namespace

class ViewportPinMapTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theEmulatorControls();
    void aPinThatDoesNotFit();
    void namesAndTheHeader();
    void withoutAController();
};

VIEWPORT_INIT_TEST_CASE(ViewportPinMapTest)

// R-ELEC-032 TC-3
void ViewportPinMapTest::theEmulatorControls() {
    const MapBench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 200}, {u"height"_s, 120}, {u"corner"_s, 3}}));
    QVERIFY(bench.placeNew(u"raspberry-pi-zero-2-w"_s, 0, 0));
    for (int i = 0; i < 10; ++i)
        QVERIFY(bench.placeNew(u"tactile-button"_s, -80 + 16 * i, 45));
    QVERIFY(bench.placeNew(u"analog-stick"_s, 70, -30));
    QVERIFY(bench.open());
    QVERIFY(bench.start(u"pin_map"_s));
    QVERIFY(bench.pinMap().isShown());
    QVERIFY(bench.mode().isShown());
    auto &presets = bench.pinMap().presets();
    QVERIFY(QTest::qWaitFor([&] { return !presets.isReading(); }, 20000));
    QVERIFY(bench.chooseText(bench.list(u"SCR-ELEC-07.E2"_s), u"Emulator controls"_s));
    QVERIFY(bench.circuitReady());

    int buttons = 0;
    for (int row = 0; row < bench.table().rowCount(); ++row)
        buttons += bench.cell(bench.table(), row, 0).startsWith(u"GPIO"_s) && bench.cell(bench.table(), row, 2).contains(QRegularExpression(u"\\bS[0-9]+"_s)) ? 1 : 0;
    QCOMPARE(buttons, 10);
    const auto text = QJsonDocument::fromJson(bench.project.query(u"netlist"_s, "{}").value_or("{}")).object();
    std::map<QString, QString> netOf;
    const auto nets = text[u"nets"].toArray();
    for (const auto &net : nets) {
        const auto pins = net[u"pins"].toArray();
        for (const auto &pin : pins)
            netOf[pin.toString()] = net[u"id"].toString();
    }
    QString adc, stick;
    const auto parts = text[u"parts"].toArray();
    for (const auto &part : parts) {
        if (part[u"library"].toString() == u"ads1115-adc"_s)
            adc = part[u"designator"].toString();
        if (part[u"library"].toString() == u"analog-stick"_s)
            stick = part[u"designator"].toString();
    }
    QVERIFY(!adc.isEmpty());
    QVERIFY(!netOf[adc + u".SDA"_s].isEmpty());
    QCOMPARE(netOf[adc + u".SDA"_s], netOf[u"U1.3"_s]);
    QCOMPARE(netOf[adc + u".SCL"_s], netOf[u"U1.5"_s]);
    int axes = 0;
    for (const auto *input : {".AIN0", ".AIN1", ".AIN2", ".AIN3"})
        for (const auto *axis : {".VR1-2", ".VR2-2"}) {
            const auto there = netOf[adc + QString::fromLatin1(input)];
            axes += !there.isEmpty() && there == netOf[stick + QString::fromLatin1(axis)] ? 1 : 0;
        }
    QCOMPARE(axes, 2);
    const auto note = bench.words(presets, u"presetNote"_s);
    QVERIFY2(note.contains(u"ADC was added"_s), qPrintable(note));

    const auto count = bench.words(bench.panel(), u"SCR-ELEC-07.E4"_s);
    QVERIFY2(QRegularExpression(u"^[1-9][0-9]* to route$"_s).match(count).hasMatch(), qPrintable(count));
    QVERIFY2(bench.status().contains(count), qPrintable(bench.status()));

    // Another pin for one button.
    int from = -1;
    for (int row = 0; row < bench.table().rowCount() && from < 0; ++row)
        if (bench.cell(bench.table(), row, 2).contains(QRegularExpression(u"\\bS[0-9]+"_s)) && bench.cell(bench.table(), row, 0).startsWith(u"GPIO"_s))
            from = row;
    const auto button = bench.cell(bench.table(), from, 2);
    int free = -1;
    for (int row = 0; row < bench.table().rowCount() && free < 0; ++row)
        if (bench.cell(bench.table(), row, 0).startsWith(u"GPIO"_s) && bench.cell(bench.table(), row, 2).isEmpty())
            free = row;
    QVERIFY(free >= 0);
    const auto freePin = bench.cell(bench.table(), free, 0), usedPin = bench.cell(bench.table(), from, 0);
    QVERIFY(bench.choosePin(freePin));
    auto &wired = bench.list(u"pinWired"_s);
    int choice = -1;
    for (int i = 0; i < wired.count(); ++i)
        if (wired.itemText(i).startsWith(button.section(u',', 0, 0)))
            choice = i;
    QVERIFY2(choice > 0, qPrintable(button));
    QVERIFY(bench.choose(wired, choice));
    QVERIFY(bench.circuitReady());
    QCOMPARE(bench.problem(), QString());
    QCOMPARE(bench.wiredTo(freePin), button);
    QCOMPARE(bench.wiredTo(usedPin), QString());
    QCOMPARE(bench.words(bench.panel(), u"SCR-ELEC-07.E4"_s), count);
}

// SCR-ELEC-07.S3, S4, A1
void ViewportPinMapTest::aPinThatDoesNotFit() {
    const MapBench bench;
    QVERIFY(bench.insert(u"esp32-devkitc-v4"_s) && bench.insert(u"led-red"_s, 60));
    QVERIFY(bench.start(u"pin_map"_s));
    auto &wired = bench.list(u"pinWired"_s);
    QVERIFY(bench.choosePin(u"GPIO 34"_s));
    QCOMPARE(wired.findData(u"D1.1"_s), -1); // it is input only
    QVERIFY(bench.choosePin(u"GPIO 18"_s));
    QVERIFY(wired.findData(u"D1.1"_s) > 0);
    bench.table().setFocus();
    QTest::keyClick(&bench.table(), Qt::Key_Return);
    QTRY_VERIFY(wired.hasFocus());

    // The list of the pins that fit has none that cannot drive a light.
    QVERIFY(bench.chooseData(bench.list(u"pinPart"_s), u"D1.1"_s));
    QVERIFY(bench.circuitReady());
    auto &target = bench.list(u"pinTarget"_s);
    QVERIFY(target.count() > 5);
    for (int i = 0; i < target.count(); ++i)
        QVERIFY2(!target.itemText(i).contains(u"34"_s), qPrintable(target.itemText(i)));
    QVERIFY(bench.press(bench.panel(), u"pinConnect"_s));
    QVERIFY(bench.circuitReady());
    QCOMPARE(bench.problem(), QString());
    int taken = 0;
    for (int row = 0; row < bench.table().rowCount(); ++row)
        taken += bench.cell(bench.table(), row, 2).isEmpty() ? 0 : 1;
    QCOMPARE(taken, 1);
}

// R-ELEC-033 C5 to C7; SCR-ELEC-07.E5, E6, S5
void ViewportPinMapTest::namesAndTheHeader() {
    const MapBench bench;
    QVERIFY(bench.insert(u"arduino-nano"_s) && bench.insert(u"led-red"_s, 60) && bench.insert(u"tactile-button"_s, 90));
    QVERIFY(bench.make(u"assign_pin"_s, {{u"pin"_s, u"D1.1"_s}, {u"to"_s, u"U1.D9"_s}}));
    QVERIFY(bench.make(u"assign_pin"_s, {{u"pin"_s, u"S1.1"_s}, {u"to"_s, u"U1.D2"_s}}));
    QVERIFY(bench.start(u"pin_map"_s));
    QVERIFY(bench.choosePin(u"D9"_s));
    bench.rename(u"night light"_s);
    QCOMPARE(bench.cell(bench.table(), bench.row(u"D9"_s), 3), u"NIGHT_LIGHT"_s); // as a program can take it
    bench.rename(u"LIGHT"_s);
    QCOMPARE(bench.problem(), QString());
    QCOMPARE(bench.cell(bench.table(), bench.row(u"D9"_s), 3), u"LIGHT"_s);
    QVERIFY(bench.choosePin(u"D2"_s));
    bench.rename(u"LIGHT"_s);
    auto *save = bench.panel().findChild<QAbstractButton *>(u"pinExport"_s);
    QVERIFY(!save->isEnabled());
    const auto red = bench.table().item(bench.row(u"D9"_s), 3)->foreground();
    QCOMPARE(bench.table().item(bench.row(u"D2"_s), 3)->foreground(), red);
    QVERIFY(bench.table().item(bench.row(u"D3"_s), 0)->foreground() != red);
    bench.rename(u"BELL"_s);
    QVERIFY(save->isEnabled());

    QString offered;
    const auto path = bench.folder.filePath(u"pins.h"_s);
    bench.pinMap().setAsk([&](const QString &file) {
        offered = file;
        return path;
    });
    save->click();
    QVERIFY2(offered.endsWith(u"pins.h"_s), qPrintable(offered));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto text = QString::fromUtf8(file.readAll());
    QVERIFY2(text.contains(u"#define BELL 2"_s) && text.contains(u"#define LIGHT 9"_s), qPrintable(text));
    bench.pinMap().setAsk([](const QString &) { return u"/nowhere/at/all/pins.h"_s; });
    bool isTold = false;
    save->click();
    settleLayout();
    const auto boxes = bench.window.findChildren<QDialog *>();
    for (auto *box : boxes)
        if (box->isVisible() && box->inherits("QMessageBox")) {
            isTold = true;
            box->close();
        }
    QVERIFY(isTold);
}

// SCR-ELEC-07.S1
void ViewportPinMapTest::withoutAController() {
    const MapBench bench;
    QVERIFY(bench.insert(u"led-red"_s));
    QVERIFY(bench.start(u"pin_map"_s));
    QCOMPARE(bench.words(bench.panel(), u"pinNone"_s), u"Place a controller first, for example an ESP32 DevKit."_s);
    QCOMPARE(bench.table().rowCount(), 0);
}

QTEST_MAIN(ViewportPinMapTest)
#include "viewport_pin_map_test.moc"
