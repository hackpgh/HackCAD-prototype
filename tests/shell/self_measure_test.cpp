// The app measuring itself: its start, `HackCAD --measure-startup` (R-APP-911 C2), and an orbit, `HackCAD --measure-orbit`
// (R-APP-912 TC-M1); the numbers of this computer are only printed. Skipped, and not passed, on a computer without
// a graphics device; see tests/shell/graphics.h.
#include "graphics.h"
#include "self_measure.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QtTest>

class SelfMeasureTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void knowsWhenItStarted();
    void measuresItsStart();
    void measuresAnOrbit();

private:
    static QJsonObject run(const QStringList &arguments);
};

void SelfMeasureTest::initTestCase() {
    const auto missing = missingGraphics();
    if (missing.isEmpty())
        return;
    if (graphicsRequired())
        QFAIL(qPrintable(missing));
    QSKIP(qPrintable(missing));
}

void SelfMeasureTest::knowsWhenItStarted() {
    const auto age = self_measure::processAge();
    QVERIFY(age.has_value());
    QVERIFY2(*age > 0 && *age < 3600 * 1000, qPrintable(QString::number(*age))); // this test started a moment ago
}

// The JSON the app prints, empty when it does not quit with 0.
QJsonObject SelfMeasureTest::run(const QStringList &arguments) {
    QProcess app;
    app.start(QStringLiteral(HACKCAD_APP), arguments);
    if (!app.waitForFinished(120000) || app.exitStatus() != QProcess::NormalExit || app.exitCode() != 0) {
        qWarning() << "the app did not quit with 0:" << app.readAllStandardError().constData();
        return {};
    }
    const auto output = app.readAllStandardOutput().trimmed();
    qInfo() << output.constData();
    return QJsonDocument::fromJson(output).object();
}

// R-APP-911 TC-1
void SelfMeasureTest::measuresItsStart() {
    const auto result = run({QString::fromLatin1(self_measure::STARTUP)});
    QVERIFY(!result.isEmpty());
    const double shown = result[QStringLiteral("window_shown")].toDouble(), ready = result[QStringLiteral("core_ready")].toDouble(),
                 frame = result[QStringLiteral("first_frame")].toDouble();
    QVERIFY(result.contains(QStringLiteral("process_start")));
    QVERIFY(shown > 0);
    QVERIFY(ready > 0);
    QVERIFY(frame > 0);
    QVERIFY(frame >= shown);
    QVERIFY(frame >= ready);
}

// What R-APP-912 TC-M1 reads, of a small scene: frames, how many were within the budget, and the full meshes back
void SelfMeasureTest::measuresAnOrbit() {
    const auto result = run({QString::fromLatin1(self_measure::ORBIT), QStringLiteral("10000")});
    QVERIFY(!result.isEmpty());
    QCOMPARE(result[QStringLiteral("triangles")].toDouble(), 10000.0);
    QVERIFY(result[QStringLiteral("frames")].toDouble() > 0);
    QVERIFY(result[QStringLiteral("median_ms")].toDouble() > 0);
    for (const auto *part : {"within_16_7_ms", "on_refresh"}) {
        const auto value = result[QLatin1String(part)].toDouble(-1);
        QVERIFY2(value >= 0 && value <= 1, part);
    }
    QVERIFY(result[QStringLiteral("most_drawn")].toDouble() <= 10000);
    QVERIFY(result[QStringLiteral("full_detail_ms")].toDouble() > 0);
}

QTEST_MAIN(SelfMeasureTest)
#include "self_measure_test.moc"
