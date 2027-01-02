// Motion studies in the Assembly workspace: quick tests, playing, the plot with its scrubber, and what the collision check says
// (SCR-MOTION-01, R-MOT-008, R-MOT-009, R-MOT-010, UXR-MOTION-002).
#include "assembly_fixture.h"
#include "lamp_parts.h"
#include "mate_mode.h"
#include "mate_panel.h"
#include "motion_card.h"
#include "motion_graph.h"
#include "motion_mode.h"
#include "motion_panel.h"
#include "motion_player.h"
#include "motion_studies.h"

#include <QAccessible>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QMenu>
#include <QPen>
#include <QPointer>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolButton>

namespace {

QStringList heard; ///< What a screen reader would say.

void hear(QAccessibleEvent *event) {
    if (event->type() == QAccessible::Announcement)
        heard << static_cast<QAccessibleAnnouncementEvent *>(event)->message();
}

struct Moving : Opened {
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    AssemblyMode &mode = *frame.modes().find<AssemblyMode>();
    AssemblyWork &work = mode.work();
    MotionMode &motion = mode.motion();
    MotionStudies &studies = motion.studies();
    MotionPlayer &player = motion.player();
    bool isStill = false;

    Moving() : Opened("", {1700, 1000}) {
        view.setWantsNoMotion([this] { return isStill; });
        frame.setWorkspace(WorkspaceFrame::Assembly);
    }
    template <typename Widget> Widget &field(const char *name) { return *window.findChild<Widget *>(QLatin1StringView(name)); }
    void click(const char *name) { field<QPushButton>(name).click(); }
    [[nodiscard]] bool open() {
        if (!rebuilt(project))
            return false;
        settleLayout();
        window.findChild<QAction *>(u"assembly-motion"_s)->trigger();
        return motion.isInUse();
    }
    [[nodiscard]] bool ran() {
        return QTest::qWaitFor([this] { return !studies.isRunning(); }, 30000) && studies.result();
    }
    [[nodiscard]] bool checked() {
        return ran() && QTest::qWaitFor([this] { return !studies.isChecking(); }, 60000);
    }
    /** Runs the turn of the motor without playing it. */
    [[nodiscard]] bool turned() {
        isStill = true;
        click("motionTurn");
        return ran();
    }
    void key(int key) {
        QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
        QApplication::sendEvent(&view, &event);
    }
    /** How far a placed part is drawn from where it stands, by its turn. */
    double turnDrawn(const QString &path) {
        for (const auto &[id, body] : work.scene().bodies())
            if (QString::fromStdString(id).startsWith(path + u':')) {
                return degrees(work.list().placementOf(path).turned({1, 0, 0}), body.at.turned({1, 0, 0}));
            }
        return -1;
    }
    QStringList rows() {
        const auto results = found();
        QStringList words;
        for (const auto *one : window.findChildren<QLabel *>())
            if (one->isVisibleTo(&window) && motion.panel().isAncestorOf(one))
                words << one->text();
        for (const auto *one : results)
            words << one->text();
        return words;
    }
    QList<QPushButton *> found() {
        settleLayout(); // new rows are shown with the next events
        auto all = motion.panel().findChildren<QPushButton *>();
        all.removeIf([](const auto *one) { return !one->property("motionRow").toBool() || one->isHidden(); });
        return all;
    }
    QString headline() { return field<QLabel>("motionHeadline").text(); }
    QString ranges() { return field<QLabel>("motionRanges").text(); }
};

/** Wheels at the corners of a frame, and a carriage that goes from 60 mm along its edge to the second wheel, and into it. */
struct Carriage : Moving {
    Carriage() {
        linked_parts::joined(project);
        runCommand(project, "edit_mate", R"({"mate":"mate-3","limits":{"travel":{"lowest":0,"highest":260}}})");
    }
};

} // namespace

class AssemblyMotionTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QAccessible::setActive(true);
        QAccessible::installUpdateHandler(hear);
    }
    void init() { heard.clear(); }

    void showsNothingToMove() { // SCR-MOTION-01 S1
        Moving app;
        QVERIFY(!app.window.findChild<QAction *>(u"assembly-motion"_s)->isEnabled());
        linked_parts::parts(app.project);
        linked_parts::put(app.project, 1, 0, 0, 0);
        linked_parts::put(app.project, 2, 0, 0, 20);
        QVERIFY(app.open());
        QCOMPARE(app.field<QLabel>("motionEmpty").text(), u"Nothing can move yet. Add a joint."_s);
        QVERIFY(!app.field<QPushButton>("motionTravel").isVisible());
        QVERIFY(!app.motion.card().isVisible());
        app.click("motionJoint");
        QVERIFY(!app.motion.isInUse());
        QVERIFY(app.mode.mates().panel().isVisible());
    }

    void turnsTheMotorAndScrubs() { // R-MOT-008 TC-1, TC-3; C1, C2, C3, C11, C12; SCR-MOTION-01 E1 to E4, A1, A2
        Moving app;
        QVERIFY(lamp_parts::linkage(app.project));
        QVERIFY(app.open());
        app.isStill = true;
        app.click("motionTurn");
        QVERIFY(app.ran());
        QVERIFY(!app.player.isPlaying()); // nothing moves by itself
        QVERIFY(app.motion.card().isVisible());
        QCOMPARE(app.player.length(), 1.0);

        auto *joints = app.motion.card().findChild<QMenu *>(u"motionJoints"_s);
        for (auto *action : joints->actions())
            if (!action->isChecked() && (action->text().contains(u"Crank"_s) || action->text().contains(u"Rocker"_s)) && action->isEnabled() && app.motion.card().graph().curves().size() < 2) {
                const QPointer<QAction> clicked = action;
                action->trigger();
                QVERIFY(clicked); // Qt goes on with the entry that was clicked, while the list is filled again
            }
        const auto &graph = app.motion.card().graph();
        QCOMPARE(graph.curves().size(), 2);
        QVERIFY(graph.penOf(0).style() != graph.penOf(1).style() || graph.penOf(0).dashPattern() != graph.penOf(1).dashPattern());
        QVERIFY(graph.penOf(0).color() != graph.penOf(1).color());
        QVERIFY(graph.curves()[0].name != graph.curves()[1].name);
        QVERIFY2(app.ranges().contains(u"swings 43°"_s), qPrintable(app.ranges()));

        app.player.seek(0.25);
        QVERIFY2(std::abs(app.turnDrawn(u"inst-2"_s) - 90) < 0.5, qPrintable(QString::number(app.turnDrawn(u"inst-2"_s))));
        QVERIFY2(graph.valuesNow().contains(u"Crank on Ground 90.0°"_s), qPrintable(graph.valuesNow()));
        auto &scrubber = app.motion.card().scrubber();
        QVERIFY2(scrubber.spoken().startsWith(u"0.25 s"_s), qPrintable(scrubber.spoken()));
        QTest::keyClick(&scrubber, Qt::Key_Right);
        QVERIFY(std::abs(app.player.seconds() - 0.26) < 1e-9);
        QVERIFY(!heard.isEmpty());
        QVERIFY2(heard.last().startsWith(u"0.26 s"_s), qPrintable(heard.last()));
        QTest::keyClick(&scrubber, Qt::Key_Home);
        QCOMPARE(app.player.seconds(), 0.0);
        QTest::mouseClick(&scrubber, Qt::LeftButton, {}, {int(std::lround(graph.placeOf(0.5))), scrubber.height() / 2});
        QVERIFY(std::abs(app.player.seconds() - 0.5) < 0.01);

        app.player.seek(0); // with reduced motion Play shows a moment each second
        QSignalSpy steps(&app.player, &MotionPlayer::moved);
        app.click("motionPlay");
        QVERIFY(app.player.isPlaying());
        QTest::qWait(300);
        QCOMPARE(steps.size(), 0);
        QVERIFY(steps.wait(3000));
        QVERIFY(std::abs(app.player.seconds() - 1.0 / MotionPlayer::STEPS) < 1e-9);
        app.click("motionPause");
        QVERIFY(!app.player.isPlaying());
    }

    void playsAtASpeedToTheEnd() { // SCR-MOTION-01 E2
        Moving app;
        QVERIFY(lamp_parts::linkage(app.project));
        QVERIFY(app.open());
        auto &speed = app.field<QComboBox>("motionSpeed");
        speed.setCurrentIndex(speed.findData(4.0));
        emit speed.activated(speed.currentIndex());
        QCOMPARE(app.player.speed(), 4.0);
        app.click("motionTurn");
        QVERIFY(app.ran());
        QTRY_VERIFY(app.player.seconds() > 0); // it plays when it is there
        QTRY_COMPARE_WITH_TIMEOUT(app.player.seconds(), 1.0, 10000);
        QTRY_VERIFY(!app.player.isPlaying());
        app.key(Qt::Key_Space);
        QVERIFY(app.player.isPlaying());
        app.key(Qt::Key_Space);
        QVERIFY(!app.player.isPlaying());
    }

    void showsTheEarlierCurveDashed() { // R-MOT-008 TC-2; C5, C6, C7; SCR-MOTION-01 E8, S4
        Moving app;
        QVERIFY(lamp_parts::linkage(app.project));
        QVERIFY(app.open());
        QVERIFY(app.turned());
        QVERIFY(app.checked());
        auto &again = app.field<QPushButton>("SCR-MOTION-01.E8");
        QVERIFY(!again.isVisible());
        app.player.seek(0.3);
        QVERIFY(app.motion.showsMoment());
        QVERIFY(lamp_parts::setRocker(app.project, "15 mm"));
        QVERIFY(app.studies.result()->isOutOfDate);
        QVERIFY(again.isVisible());
        QVERIFY(app.motion.card().graph().isGrey());
        QVERIFY(!app.motion.showsMoment()); // the model stands where it stands
        QVERIFY2(!app.headline().startsWith(u"✓"_s), qPrintable(app.headline()));
        QVERIFY(app.field<QLabel>("motionOld").isVisible());
        QVERIFY(rebuilt(app.project));
        again.click();
        QVERIFY(app.ran());
        QVERIFY(!app.studies.result()->isOutOfDate);
        QVERIFY(!app.motion.card().graph().isGrey());
        const auto &graph = app.motion.card().graph();
        QCOMPARE(graph.curves().size(), 2);
        QVERIFY(!graph.curves()[0].isBefore);
        QVERIFY(graph.curves()[1].isBefore);
        QVERIFY(graph.penOf(0).style() == Qt::SolidLine);
        QVERIFY(graph.penOf(1).style() != Qt::SolidLine);
        QVERIFY2(graph.curves()[1].name.contains(u"rocker_l 18 mm"_s), qPrintable(graph.curves()[1].name));
        QVERIFY2(app.ranges().contains(u"swings 51°"_s) && app.ranges().contains(u"swings 43°"_s), qPrintable(app.ranges()));
        app.project.undo(); // back to 18 mm: what was found for 15 mm is of another model
        QTRY_VERIFY(app.studies.result()->isOutOfDate);
        app.project.redo();
        QVERIFY(rebuilt(app.project));
        QTRY_VERIFY(!app.studies.result()->isOutOfDate);
    }

    void leavesEveryJointWhereItStood() { // R-MOT-010 C5: after a study, when it is stopped, undone or closed
        Moving app;
        QVERIFY(lamp_parts::linkage(app.project));
        const auto stands = [&app] { return *app.project.query(u"instances"_s); };
        const auto before = stands();
        QVERIFY(app.open());
        QVERIFY(app.turned());
        QCOMPARE(app.project.undoStep()->command, u"add_study"_s);
        app.player.seek(0.4);
        QVERIFY(app.turnDrawn(u"inst-2"_s) > 90);
        QCOMPARE(stands(), before);
        QCOMPARE(app.project.undoStep()->command, u"add_study"_s); // playing is no step
        app.motion.close();
        QVERIFY(app.turnDrawn(u"inst-2"_s) < 1e-6);
        QCOMPARE(stands(), before);

        QVERIFY(app.open());
        app.click("motionTurn"); // stopped in the middle
        QVERIFY(app.studies.isRunning());
        app.motion.escape();
        QVERIFY(!app.studies.isRunning());
        QVERIFY(app.motion.isInUse());
        QCOMPARE(stands(), before);

        app.player.seek(0.4);
        app.click("motionTurn");
        app.project.undo(); // the study goes while it runs
        QVERIFY(!app.studies.isRunning());
        QVERIFY(!app.studies.result());
        QVERIFY(!app.motion.card().isVisible());
        QVERIFY(app.turnDrawn(u"inst-2"_s) < 1e-6);
        app.project.redo();
        app.click("motionTurn");
        app.project.close();
        QVERIFY(!app.studies.isRunning());
        QVERIFY(!app.motion.isInUse());
        settleLayout();
    }

    void isNotCurrentAfterOpeningAgain() { // R-MOT-008 C4, C5
        QTemporaryDir folder;
        const auto path = folder.filePath(u"lamp.hcad"_s);
        Moving app;
        QVERIFY(lamp_parts::linkage(app.project));
        QVERIFY(app.open());
        QVERIFY(app.turned());
        QVERIFY(app.project.save(path));
        QVERIFY(app.project.open(path));
        app.frame.setWorkspace(WorkspaceFrame::Assembly);
        QVERIFY(app.motion.isInUse() || app.open());
        QCOMPARE(app.studies.list().size(), 1);
        QVERIFY(!app.studies.result());
        QVERIFY(!app.motion.card().isVisible());
        QCOMPARE(app.field<QPushButton>("motionRun").text(), u"Run"_s);
        app.click("motionRun");
        QVERIFY(app.ran());
        QVERIFY(app.ranges().contains(u"swings 43°"_s));
    }

    void stopsAtTheFirstContact() { // R-MOT-009 TC-1; C3, C7; SCR-MOTION-01 E6, S3, I2
        Carriage app;
        QVERIFY(app.open());
        app.isStill = true;
        app.click("motionTravel");
        QVERIFY(app.checked());
        QVERIFY2(app.headline().startsWith(u"✖ "_s), qPrintable(app.headline()));
        QVERIFY(!app.found().isEmpty());
        const auto &contact = app.studies.result()->collisions.contacts.first();
        QVERIFY2(app.found().first()->text().contains(u"Wheel"_s), qPrintable(app.found().first()->text()));
        auto &speed = app.field<QComboBox>("motionSpeed");
        speed.setCurrentIndex(speed.findData(4.0));
        emit speed.activated(speed.currentIndex());
        app.isStill = false;
        app.click("motionPlay");
        QTRY_VERIFY_WITH_TIMEOUT(!app.player.isPlaying(), 20000);
        QCOMPARE(app.player.seconds(), contact.time);
        QVERIFY(app.player.isAtStop());
        QVERIFY(!app.motion.marks().places().isEmpty());
        const auto isScene = [&app](const QString &id) { return app.work.scene().bodies().contains(id.toStdString()); };
        QVERIFY2(isScene(contact.place.first) && isScene(contact.place.second), qPrintable(contact.place.first)); // both can be tinted
        app.player.seek(0);
        QVERIFY(app.motion.marks().places().isEmpty());
        app.found().first()->click();
        QCOMPARE(app.player.seconds(), contact.time);
        QVERIFY(!app.motion.marks().places().isEmpty());
        QVERIFY(app.field<QPushButton>("motionAll").isVisible());
        app.click("motionAll");
        QVERIFY(app.checked());
        QVERIFY(!app.studies.result()->collisions.contacts.isEmpty());
    }

    void saysWhatWasNotChecked() { // R-MOT-009 C8
        Moving app;
        QVERIFY(lamp_parts::linkage(app.project));
        QVERIFY(app.open());
        QVERIFY(app.turned());
        QVERIFY(app.studies.isChecking());
        QVERIFY2(app.headline().contains(u"Not checked yet"_s), qPrintable(app.headline()));
        app.click("motionStop");
        QCOMPARE(app.headline(), u"Not checked: the check was stopped."_s);
        app.field<QCheckBox>("motionCollisions").click();
        QVERIFY(app.checked());
        QCOMPARE(app.headline(), u"Not checked: the collision check is off."_s);
        QVERIFY(!app.field<QCheckBox>("motionReferences").isEnabled());
        app.field<QCheckBox>("motionCollisions").click();
        QVERIFY(app.checked());
        QVERIFY2(!app.headline().startsWith(u"Not checked"_s), qPrintable(app.headline()));
        app.click("motionPress"); // no switch in this project
        QVERIFY(app.ran());
        QVERIFY2(app.headline().startsWith(u"Not checked"_s), qPrintable(app.headline()));
        QVERIFY(!app.motion.card().isVisible());
        QVERIFY(!app.field<QPushButton>("motionPlay").isVisible());
    }

    void saysWhereItCannotGoOn() { // R-MOT-008 TC-5; C8, C9; SCR-MOTION-01 S5
        Moving app;
        QVERIFY(lamp_parts::linkage(app.project, 6, 1.5707963267948966));
        QVERIFY(app.open());
        QVERIFY(app.turned());
        const auto &run = *app.studies.result()->run;
        QCOMPARE(run.halts.size(), 1);
        QVERIFY(run.length() < 1);
        QVERIFY2(app.rows().join(u'\n').contains(run.halts.first().words), qPrintable(app.rows().join(u'\n')));
        for (const auto &curve : app.motion.card().graph().curves())
            QCOMPARE(curve.values.size(), run.times.size());
        QVERIFY(app.checked());
        QVERIFY2(!app.headline().startsWith(u"✓"_s), qPrintable(app.headline()));
    }

    void movesByATable() { // SCR-MOTION-01 E7
        Moving app;
        QVERIFY(lamp_parts::linkage(app.project));
        QVERIFY(app.open());
        app.isStill = true;
        app.click("motionCustom");
        QVERIFY(app.ran());
        auto &table = app.field<QTableWidget>("motionTable");
        QVERIFY(table.isVisible());
        QCOMPARE(table.rowCount(), 2);
        QCOMPARE(table.columnCount(), 2);
        table.item(1, 1)->setText(u"30°"_s);
        QTRY_COMPARE(app.studies.chosen()->rows.first()["keys"_L1][1]["value"_L1].toDouble(), 30.0);
        QVERIFY(app.ran());
        app.player.seek(app.player.length());
        QVERIFY(std::abs(app.turnDrawn(u"inst-2"_s) - 30) < 0.5);
        table.item(1, 1)->setText(u"far"_s);
        QTRY_VERIFY(app.field<QLabel>("motionProblem").isVisible());
        QCOMPARE(table.item(1, 1)->text(), u"30"_s);
        app.click("motionAddTime");
        QCOMPARE(table.rowCount(), 3);
        QVERIFY(app.ran());
        table.item(2, 0)->setText({});
        QTRY_COMPARE(table.rowCount(), 2);
    }

    void dragsWhatIsJoinedAtRest() { // R-MOT-008 C10
        Moving app;
        QVERIFY(lamp_parts::linkage(app.project));
        QVERIFY(app.open());
        QVERIFY(app.turned());
        app.work.choose({u"inst-2"_s});
        const auto before = app.project.undoStep()->command;
        QCOMPARE(app.player.seconds(), 0.0);
        QVERIFY(!app.motion.showsMoment()); // the parts stand where they are, and can be dragged
        app.player.seek(0.2);
        QVERIFY(app.motion.showsMoment());
        app.key(Qt::Key_Right); // moves the time and not the part
        QVERIFY(app.player.seconds() > 0.2);
        QCOMPARE(app.project.undoStep()->command, before);
    }

    void keepsStudiesAndDeletesThem() { // R-MOT-008 C4
        Moving app;
        QVERIFY(lamp_parts::linkage(app.project));
        QVERIFY(app.open());
        QVERIFY(app.turned());
        app.click("motionTurn"); // the same again is the same study
        QVERIFY(app.ran());
        QCOMPARE(app.studies.list().size(), 1);
        app.click("motionTravel");
        QVERIFY(app.ran());
        auto &list = app.field<QComboBox>("motionStudies");
        QCOMPARE(list.count(), 2);
        QCOMPARE(list.currentIndex(), 1);
        emit list.activated(0);
        QVERIFY(app.studies.result()); // it kept what it found
        app.field<QToolButton>("motionDelete").click();
        QCOMPARE(app.studies.list().size(), 1);
        app.project.undo();
        QCOMPARE(app.studies.list().size(), 2);
    }
};

QTEST_MAIN(AssemblyMotionTest)
#include "assembly_motion_test.moc"
