// How long the view takes to show another moment of a motion study (R-MOT-008 C3). It measures time, so that it runs alone.
#include "assembly_fixture.h"
#include "driven_parts.h"
#include "lamp_parts.h"
#include "motion_mode.h"
#include "motion_player.h"
#include "motion_studies.h"

#include <QElapsedTimer>
#include <QPushButton>

#include <algorithm>

class MotionScrubbingTest : public QObject {
    Q_OBJECT
private slots:
    void showsAMomentInTime_data() {
        QTest::addColumn<bool>("isBelt");
        QTest::newRow("the linkage of the lamp") << false;
        QTest::newRow("a carriage on a belt with parts of the library") << true;
    }

    void showsAMomentInTime() { // R-MOT-008 C3: at most 33 ms, in both directions
        if (const auto why = missingGraphics(); !why.isEmpty() && !graphicsRequired())
            QSKIP(qPrintable(why));
        QFETCH(bool, isBelt);
        Opened app("", {1700, 1000});
        auto &frame = *app.window.findChild<WorkspaceFrame *>();
        QVERIFY(isBelt ? driven_parts::driven(app.project, 665) && driven_parts::belt(app.project) : lamp_parts::linkage(app.project));
        if (isBelt && !QJsonDocument::fromJson(*app.project.query(u"studies"_s)).object()["motors"_L1].toArray().size())
            QVERIFY(runCommand(app.project, "add_drive", R"({"mate":"mate-1"})"));
        if (isBelt)
            QVERIFY(runCommand(app.project, "edit_mate", R"({"mate":"mate-1","limits":{"travel":{"lowest":-60,"highest":60}}})"));
        app.view.setWantsNoMotion([] { return true; });
        frame.setWorkspace(WorkspaceFrame::Assembly);
        QVERIFY(rebuilt(app.project));
        auto &motion = frame.modes().find<AssemblyMode>()->motion();
        motion.open();
        auto &studies = motion.studies();
        QVERIFY2(studies.take({{u"kind"_s, u"turn"_s}}), qPrintable(studies.problem()));
        QVERIFY(studies.edit({{u"collisions"_s, false}}));
        studies.run(false);
        QVERIFY(QTest::qWaitFor([&] { return !studies.isRunning(); }, 30000));
        QVERIFY2(motion.player().length() > 0, qPrintable(studies.problem() + (studies.result() && studies.result()->run ? studies.result()->run->problem : QString())));
        QVERIFY(drawnAnew(app.view));
        QList<double> taken;
        constexpr int TIMES = 60;
        for (int i = 1; i <= 2 * TIMES; ++i) { // forth and back
            QSignalSpy drawn(&app.view, &Viewport::drawn);
            QElapsedTimer since;
            since.start();
            motion.player().seek(motion.player().length() * (i <= TIMES ? i : 2 * TIMES - i) / TIMES);
            app.window.findChild<QWidget *>(u"SCR-MOTION-01.E3"_s)->repaint();
            while (drawn.isEmpty() && since.elapsed() < 2000)
                QApplication::processEvents();
            QVERIFY(!drawn.isEmpty());
            taken << double(since.nsecsElapsed()) * 1e-6;
        }
        std::ranges::sort(taken);
        const double usual = taken[taken.size() / 2], most = taken[taken.size() * 95 / 100];
        qInfo("usually %.1f ms, 95 of 100 within %.1f ms, at most %.1f ms", usual, most, taken.last());
        QVERIFY2(most <= 33, qPrintable(u"95 of 100 moments within %1 ms"_s.arg(most)));
    }
};

QTEST_MAIN(MotionScrubbingTest)
#include "motion_scrubbing_test.moc"
