// The simulation of a job in the window: from a finding to its move, the scrubber with the keys, playing, and what a change or a stop does to
// the result (R-CAM-020 TC-9, R-CAM-021 TC-4, SCR-CAM-03).
#include "cam_milling.h"
#include "simulation_bar.h"
#include "simulation_desk.h"
#include "simulation_layer.h"
#include "simulation_panel.h"
#include "theme.h"

#include <QElapsedTimer>
#include <QProgressBar>

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

using namespace Qt::StringLiterals;
using cam_milling::Milling;
using joinery_table::INCH;
using joinery_table::run;

/** A clamp of 1 x 1 in that is higher than the table top, with its corner at a place in inches. */
QJsonObject clampAt(double x, double y) {
    return {{u"x"_s, x * INCH}, {u"y"_s, y * INCH}, {u"width"_s, INCH}, {u"depth"_s, INCH}, {u"height"_s, 1.2 * INCH}};
}

/** The table top with a pocket, both cuts with their bits, and nothing moving by itself. */
struct Simulating : Milling {
    Simulating() {
        [&] {
            view().setWantsNoMotion([] { return true; });
            takeBit(u"pocket"_s);
            takeBit(u"contour"_s);
        }();
    }
    SimulationDesk &desk() const { return mode().simulation(); }
    SimulationPlayer &player() const { return desk().player(); }
    SimulationPanel &found() const { return desk().panel(); }
    SimulationScrubber &scrubber() const { return desk().bar().scrubber(); }
    void hold(const QJsonArray &clamps) const {
        const QJsonObject workholding{{u"kind"_s, u"clamps"_s}, {u"clamps"_s, clamps}};
        QVERIFY2(run(project, u"change_setup"_s, {{u"setup"_s, u"setup-1"_s}, {u"workholding"_s, workholding}}), qPrintable(project.problem()));
        QVERIFY(ready());
    }
    void start() const {
        QTest::mouseClick(&button(u"cam-simulate"_s), Qt::LeftButton);
        QVERIFY(found().isVisible());
    }
    bool finish() const { return QTest::qWaitFor([this] { return !desk().run().isRunning(); }, 120000) && ready(); }
    void simulate() const {
        start();
        QVERIFY(finish());
        QVERIFY2(desk().run().result().isComplete, qPrintable(desk().run().reason()));
    }
    const SimulatedJob &result() const { return desk().run().result(); }
    QString all() const {
        QStringList texts;
        for (const auto &one : result().findings)
            texts << one.kind + u" · "_s + result().placeOf(one) + u" · "_s + one.text;
        return texts.join(u'\n');
    }
    bool moves(int key, double from, double to) const {
        QTest::keyClick(&scrubber(), Qt::Key(key));
        const double now = player().moment().seconds;
        if (std::abs(now - to) < 0.01)
            return true;
        qWarning() << "from" << from << "to" << now << "instead of" << to;
        return false;
    }
};

bool isRed(const QColor &colour) { return colour.red() > 150 && colour.green() < 110 && colour.blue() < 110; }

} // namespace

class ViewportSimulationTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aCleanJobSaysSo();
    void fromAFindingToItsMove();
    void theScrubberWithTheKeys();
    void playingRunsWithTheClock();
    void aChangeMakesItOld();
    void oneThatIsStoppedIsNone();
    void itClosesAndStaysThere();
    void framesOfTheTableTop();
};

VIEWPORT_INIT_TEST_CASE(ViewportSimulationTest)

// trace: SCR-CAM-03.S1, S2, S3, E3, E5
void ViewportSimulationTest::aCleanJobSaysSo() {
    const Simulating shop;
    QVERIFY(shop.layer().blank());
    shop.start();
    QVERIFY(shop.found().findChild<QProgressBar *>()->isVisible());
    QCOMPARE(shop.found().line(), QString());
    QVERIFY(!shop.desk().bar().isVisible());
    QVERIFY(shop.layer().blank()); // the uncut blank
    QVERIFY(shop.finish());
    QVERIFY2(shop.result().findings.isEmpty(), qPrintable(shop.all()));
    QVERIFY2(shop.found().line().contains("0 warnings"_L1), qPrintable(shop.found().line()));
    QVERIFY(shop.desk().bar().isVisible());
    QVERIFY(!shop.layer().blank());
    QVERIFY(!shop.overview().isVisible());
    QVERIFY(shop.found().findChild<QWidget *>(u"SCR-CAM-03.E7"_s)->isVisible());
    QVERIFY(!shop.result().unknown.isEmpty());
    QCOMPARE(shop.result().setups.size(), 1);
    QVERIFY(!shop.result().time.isEmpty());
    QVERIFY(shop.desk().layer().isOn());
    QVERIFY(!shop.desk().layer().scene().bodies().empty());
}

// HackCAD refuses a pocket that is deeper than drawn and an outline on its line, so the gouge of TC-1 is shown with the core. Here one clamp
// is in the way of the pocket and one in the way of the outline.
// trace: R-CAM-020.TC-9
void ViewportSimulationTest::fromAFindingToItsMove() {
    const Simulating shop;
    shop.hold({clampAt(5.5, 5), clampAt(-0.5, 5)});
    shop.simulate();
    const auto &findings = shop.result().findings;
    QVERIFY(!findings.isEmpty());
    QVERIFY(std::ranges::is_sorted(findings, {}, &SimulatedFinding::moment));
    QCOMPARE(shop.found().findings().size(), findings.size());
    QVERIFY(shop.found().line().contains("Posting is blocked"_L1));
    for (const auto &type : {u"contour"_s, u"pocket"_s}) {
        const auto wanted = std::ranges::find_if(findings, [&](const SimulatedFinding &one) { return one.kind == "clamp"_L1 && one.operation == shop.id(type); });
        QVERIFY2(wanted != findings.end(), qPrintable(shop.all()));
        auto *card = shop.found().findings()[wanted - findings.begin()];
        card->click();
        settleLayout();
        QVERIFY(card->isChecked());
        QVERIFY(std::abs(shop.player().moment().seconds - wanted->moment) < 0.01);
        QCOMPARE(shop.player().moment().operation, shop.id(type));
        QCOMPARE(shop.tree().operation(), shop.id(type));
        QCOMPARE(shop.desk().layer().marks().size(), 1);
        const auto at = shop.seen(wanted->at);
        QVERIFY2(QRectF(shop.view().rect()).contains(at), qPrintable(u"%1, %2"_s.arg(at.x()).arg(at.y())));
        // Red is drawn there: the hatching with its outline.
        const auto picture = shop.view().capture();
        const double scale = double(picture.width()) / shop.view().width();
        int red = 0;
        for (int y = 0; y < picture.height(); ++y)
            for (int x = 0; x < picture.width(); ++x)
                if (isRed(picture.pixelColor(x, y)) && QLineF(QPointF(x, y) / scale, at).length() < shop.view().height() / 3.0)
                    ++red;
        QVERIFY2(red > 100, qPrintable(QString::number(red)));
    }
}

// trace: R-CAM-021.TC-4, SCR-CAM-03.A1, SCR-CAM-03.A2
void ViewportSimulationTest::theScrubberWithTheKeys() {
    const Simulating shop;
    shop.simulate();
    auto &player = shop.player();
    const auto &operations = shop.result().setups[0].operations;
    QCOMPARE(operations.size(), 2);
    player.seek(100);
    QVERIFY(shop.moves(Qt::Key_Right, 100, 101));
    QVERIFY(shop.moves(Qt::Key_Left, 101, 100));
    QVERIFY(shop.moves(Qt::Key_PageDown, 100, operations[1].begin));
    QVERIFY2(shop.scrubber().spoken().contains("Outline"_L1), qPrintable(shop.scrubber().spoken()));
    QVERIFY(shop.moves(Qt::Key_PageUp, operations[1].begin, operations[0].begin));
    QVERIFY(shop.moves(Qt::Key_End, 0, shop.result().length));
    QVERIFY(shop.moves(Qt::Key_Home, 0, 0));

    // In steps: the picture changes once in a second and not in between.
    std::vector<double> moments;
    connect(&player, &SimulationPlayer::moved, this, [&] { moments.push_back(player.moment().seconds); });
    auto *play = shop.desk().bar().findChild<QPushButton *>(u"simulationPlay"_s);
    play->click();
    QVERIFY(player.isPlaying());
    QTest::qWait(3500);
    play->click();
    QVERIFY(!player.isPlaying());
    QVERIFY2(moments.size() >= 2 && moments.size() <= 5, qPrintable(QString::number(moments.size())));
    QVERIFY(std::ranges::is_sorted(moments));
    QVERIFY(moments.back() > 9); // 10 times as fast as the machine

    // Step goes to the end of a move.
    const double before = player.moment().seconds;
    shop.desk().bar().findChild<QPushButton *>(u"simulationStep"_s)->click();
    QVERIFY(player.moment().seconds > before);
    QVERIFY(std::abs(player.moment().seconds - player.moment().end) < 0.01);
}

// trace: R-CAM-021.C4, SCR-CAM-03.E1
void ViewportSimulationTest::playingRunsWithTheClock() {
    const Simulating shop;
    shop.view().setWantsNoMotion([] { return false; });
    shop.simulate();
    auto &player = shop.player();
    player.seek(0);
    shop.desk().bar().findChild<QPushButton *>(u"speed50"_s)->click();
    QElapsedTimer clock;
    clock.start();
    shop.view().setFocus();
    QTest::keyClick(&shop.view(), Qt::Key_Space);
    QVERIFY(player.isPlaying());
    QTest::qWait(1000);
    QTest::keyClick(&shop.view(), Qt::Key_Space);
    const double passed = double(clock.elapsed()) / 1000, shown = player.moment().seconds;
    QVERIFY(!player.isPlaying());
    QVERIFY2(shown > 25 && shown <= passed * 50 + 1, qPrintable(u"%1 s in %2 s"_s.arg(shown).arg(passed)));
    // The whole job in half a minute, and it stops at the end.
    shop.desk().bar().findChild<QPushButton *>(u"speedFit"_s)->click();
    player.seek(shop.result().length * 0.98);
    player.play();
    QVERIFY(QTest::qWaitFor([&] { return !player.isPlaying(); }, 5000));
    QVERIFY(std::abs(player.moment().seconds - shop.result().length) < 0.01);
}

// trace: R-CAM-020.C11, SCR-CAM-03.S5
void ViewportSimulationTest::aChangeMakesItOld() {
    const Simulating shop;
    shop.simulate();
    const auto before = shop.result().key;
    QVERIFY(!shop.desk().isOutOfDate());
    shop.hold({clampAt(-0.5, 5)});
    QCOMPARE(shop.found().line(), u"Changed since this simulation"_s);
    QVERIFY(!shop.desk().bar().isEnabled());
    QVERIFY(shop.press(shop.found(), u"simulationRun"_s));
    QVERIFY(shop.finish());
    QVERIFY(shop.result().key != before);
    QVERIFY2(shop.found().line().contains("Posting is blocked"_L1), qPrintable(shop.found().line() + shop.all()));
    // Undone, what was found is not a result any more either.
    shop.project.undo();
    QVERIFY(shop.ready());
    QCOMPARE(shop.found().line(), u"Changed since this simulation"_s);
    // The job says it too once the simulation is closed (SCR-CAM-01.S4).
    QVERIFY(shop.press(shop.found(), u"simulationClose"_s));
    const auto &job = shop.mode().overview();
    QVERIFY(job.findChild<QLabel *>(u"camSimulationOld"_s)->isVisible());
    QVERIFY(shop.press(job, u"camSimulateAgain"_s));
    QVERIFY(shop.finish());
    QVERIFY(shop.press(shop.found(), u"simulationClose"_s));
    QVERIFY(!job.findChild<QLabel *>(u"camSimulationOld"_s)->isVisible());
}

// trace: R-CAM-020.C12, SCR-CAM-03.I3
void ViewportSimulationTest::oneThatIsStoppedIsNone() {
    const Simulating shop;
    shop.start();
    QVERIFY(shop.desk().run().isRunning());
    shop.found().findChild<QPushButton *>(u"simulationCancel"_s)->click();
    QVERIFY(!shop.desk().run().isRunning());
    QCOMPARE(shop.found().line(), u"Not simulated"_s);
    QVERIFY(!shop.desk().bar().isVisible());
    QVERIFY(!shop.result().isComplete);
}

// trace: SCR-CAM-03.I1
void ViewportSimulationTest::itClosesAndStaysThere() {
    const Simulating shop;
    shop.simulate();
    const auto key = shop.result().key;
    shop.player().seek(200);
    QTest::keyClick(&shop.view(), Qt::Key_Escape);
    QVERIFY(shop.ready());
    QVERIFY(!shop.found().isVisible() && !shop.desk().bar().isVisible() && shop.overview().isVisible());
    QVERIFY(shop.layer().blank());
    QVERIFY(!shop.desk().layer().isOn());
    shop.start();
    QVERIFY(!shop.desk().run().isRunning()); // it is still right
    QCOMPARE(shop.result().key, key);
    QCOMPARE(shop.player().moment().seconds, 200.0);
    QVERIFY(shop.desk().layer().isOn());
}

// The whole way to the screen on this computer. The core part is measured in playback_test; the hardware of the requirement was not at hand.
// trace: R-CAM-021.C1
void ViewportSimulationTest::framesOfTheTableTop() {
    const Simulating shop;
    shop.view().setWantsNoMotion([] { return false; });
    shop.simulate();
    shop.player().seek(0);
    std::vector<double> times;
    for (double at = 0; at < shop.result().length && times.size() < 600; at += 50.0 / 60) {
        QElapsedTimer clock;
        clock.start();
        shop.player().seek(at);
        shop.view().repaint();
        times.push_back(double(clock.nsecsElapsed()) / 1e6);
    }
    std::ranges::sort(times);
    qInfo() << "frames" << times.size() << "median" << times[times.size() / 2] << "95 %" << times[times.size() * 95 / 100] << "worst" << times.back() << "ms";
    QVERIFY(times[times.size() * 95 / 100] < 100); // a debug build on a busy computer
}

QTEST_MAIN(ViewportSimulationTest)
#include "viewport_simulation_test.moc"
