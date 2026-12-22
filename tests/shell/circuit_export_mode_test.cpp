// Export circuit in the window (SCR-ELEC-01 E15, R-ELEC-002): only in an electronics project, grey with its reason while the circuit
// has no parts, and a file for HackBench where the member chose.
#include "app_window.h"
#include "left_behind.h"

#include "circuit_export_mode.h"
#include "workspace_frame.h"

#include <QAction>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class CircuitExportModeTest : public QObject {
    Q_OBJECT
private slots:
    void onlyInAnElectronicsProject();
    void greyUntilThereAreParts();
};

namespace {

CircuitExportMode &modeOf(AppWindow &app) { return *app.window.frame().modes().find<CircuitExportMode>(); }

const SearchEntry *entryOf(AppWindow &app) {
    static QList<SearchEntry> entries;
    entries = modeOf(app).searchEntries();
    return entries.isEmpty() ? nullptr : &entries.front();
}

} // namespace

void CircuitExportModeTest::onlyInAnElectronicsProject() {
    AppWindow app;
    auto *action = app.find<QAction>(u"fileExportCircuit"_s);
    QVERIFY(action);
    QVERIFY(!action->isVisible());
    QVERIFY(!entryOf(app));
}

void CircuitExportModeTest::greyUntilThereAreParts() {
    AppWindow app({}, u"electronics"_s);
    auto *action = app.find<QAction>(u"fileExportCircuit"_s);
    QVERIFY(action);
    QVERIFY(action->isVisible());
    QVERIFY(!action->isEnabled());
    QVERIFY(entryOf(app));
    QCOMPARE(entryOf(app)->reason, u"The circuit has no parts yet."_s);
    QCOMPARE(action->toolTip(), entryOf(app)->reason);

    const QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const auto path = folder.filePath(u"night light.json"_s);
    bool asked = false;
    modeOf(app).setAsk([&] {
        asked = true;
        return path;
    });
    QVERIFY(!modeOf(app).exportNow());
    QVERIFY(!asked);

    QVERIFY(runCommand(app.project, "add_electronic_part",
                       R"({"library":"resistor","prefix":"R","value":"220 ohm","pins":[{"number":"1"},{"number":"2"}]})"));
    QVERIFY(action->isEnabled());
    QVERIFY(entryOf(app)->reason.isEmpty());
    QVERIFY2(modeOf(app).useEntry(u"export-circuit"_s), "the entry is the mode's");
    QVERIFY(asked);
    QVERIFY2(modeOf(app).problem().isEmpty(), qPrintable(modeOf(app).problem()));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QVERIFY(file.readAll().startsWith("{\n  \"format\": \"hackcad-circuit\""));

    modeOf(app).setAsk([] { return QString(); }); // Cancel
    QVERIFY(!modeOf(app).exportNow());
    QVERIFY(modeOf(app).problem().isEmpty());
}

QTEST_MAIN(CircuitExportModeTest)
#include "circuit_export_mode_test.moc"
