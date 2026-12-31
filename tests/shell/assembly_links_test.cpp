// Links between joints and motors in the Assembly workspace: the Links menu, the panel, the list, the Turn handle and a motor that runs
// (SCR-MOTION-02; R-MOT-001, R-MOT-002).
#include "assembly_fixture.h"
#include "drive_box.h"
#include "explode_mode.h"
#include "explode_panel.h"
#include "exploded_view.h"
#include "interference_check.h"
#include "length_field.h"
#include "link_mode.h"
#include "linked_parts.h"
#include "mate_mode.h"
#include "mate_panel.h"
#include "mate_rows.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDial>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QtTest>

namespace {

struct Machine : Opened {
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    AssemblyMode &mode = *frame.modes().find<AssemblyMode>();
    AssemblyWork &work = mode.work();
    LinkMode &links = mode.links();
    LinkPanel &panel = links.panel();
    DriveBox &drive = panel.drive();

    Machine() : Opened("", {1700, 1000}) {
        [&] { QVERIFY2(linked_parts::joined(project), qPrintable(project.problem())); }();
        links.motion().setOwnClock(true);
        frame.setWorkspace(WorkspaceFrame::Assembly);
        settleLayout();
    }
    void run(const char *command, const QByteArray &args) { QVERIFY2(runCommand(project, command, args), qPrintable(project.problem())); }
    QAction &action(const char *name) { return *window.findChild<QAction *>(QLatin1StringView(name)); }
    template <typename Widget> Widget &field(const char *name) { return *panel.findChild<Widget *>(QLatin1StringView(name)); }
    QListWidget &rows() { return window.findChild<MateRows *>()->rows(); }
    double value(const char *mate, int freedom = 0) { return work.mates().mate(QLatin1StringView(mate))->freedoms[freedom].value; }
    // Where the body of the carriage is drawn, along its slide.
    double carriage() {
        for (const auto &[id, body] : view.scene().bodies())
            if (QString::fromStdString(id).startsWith(u"inst-4:"_s))
                return body.at.shift.x;
        return 1e9;
    }
    // A belt from the first wheel to the carriage: 2 mm pitch and 20 teeth.
    void belt() { run("add_link", R"({"kind":"belt","drivers":["mate-1"],"driven":"mate-3","sizes":{"pitch":2,"teeth":20}})"); }
    QListWidgetItem *row(const QString &id) {
        for (int i = 0; i < rows().count(); ++i)
            if (rows().item(i)->data(Qt::UserRole) == id)
                return rows().item(i);
        return nullptr;
    }
    // Clicks a link in the list, which opens it a moment later.
    void open(const QString &id) {
        auto *found = row(id);
        QVERIFY(found);
        rows().scrollToItem(found);
        QTest::mouseClick(rows().viewport(), Qt::LeftButton, {}, rows().visualItemRect(found).center());
        QVERIFY(QTest::qWaitFor([this] { return links.isInUse(); }));
        settleLayout();
    }
    bool drawn() {
        return QTest::qWaitFor([this] { return !links.motion().isWaiting(); });
    }
    // The handle is taken, turned to a notch by way of others, and let go.
    void turn(const QList<int> &notches) {
        drive.handle().setSliderDown(true);
        for (const int notch : notches)
            drive.handle().setSliderPosition(notch);
        QVERIFY(drawn());
        drive.handle().setSliderDown(false);
    }
    static void choose(QComboBox &list, int index) {
        list.setCurrentIndex(index);
        emit list.activated(index);
    }
};

} // namespace

class AssemblyLinksTest : public QObject {
    Q_OBJECT
private slots:
    // E1, E2: the menu, joints that fit, and a ratio that is there before OK.
    void linksTwoJoints() {
        Machine app;
        QVERIFY(app.action("assembly-links").isEnabled());
        QCOMPARE(app.action("assembly-links").menu()->actions().size(), 8); // with a belt drive that is worked out, and a line between
        app.action("link-belt").trigger();
        settleLayout();
        QVERIFY(app.panel.isVisible());
        QCOMPARE(app.panel.driver().currentText(), u"Wheel on Frame"_s);
        QCOMPARE(app.panel.driven().currentData().toString(), u"mate-3"_s); // a slide before a wheel
        QCOMPARE(app.panel.driver().count(), 2);
        QVERIFY(app.panel.size(u"pitch"_s)->isVisible() && !app.panel.size(u"module"_s)->isVisible());
        static_cast<LengthField *>(app.panel.size(u"pitch"_s))->setLength(2);
        emit static_cast<LengthField *>(app.panel.size(u"pitch"_s))->lengthChanged(2);
        static_cast<QSpinBox *>(app.panel.size(u"teeth"_s))->setValue(20);
        QCOMPARE(app.panel.ratio(), u"40 mm per turn"_s);
        QCOMPARE(app.panel.firmware(), u"80.00 steps per mm"_s);
        QVERIFY(app.work.links().links.isEmpty());
        app.field<QPushButton>("linkOk").click();
        QCOMPARE(app.work.links().links.size(), 1);
        QVERIFY(app.links.isInUse()); // it stays open to try the link
        QVERIFY(app.drive.isVisible() && app.field<QPushButton>("linkOk").isHidden());
        QVERIFY(app.row(u"link-1"_s)->text().contains(u"Link · 40 mm per turn"_s));
        app.links.escape();
        QVERIFY(!app.links.isInUse() && app.panel.isHidden());
    }

    // I1, E2, E3: a click in the list; each change counts at once and is a step of undo.
    void changesALink() {
        Machine app;
        app.belt();
        app.open(u"link-1"_s);
        QCOMPARE(app.links.name().value_or(QString()), u"Belt drive"_s);
        app.panel.reverse().click();
        QVERIFY(app.work.links().links[0].isReverse);
        Machine::choose(app.panel.microsteps(), app.panel.microsteps().findText(u"1/32"_s));
        QCOMPARE(app.panel.firmware(), u"160.00 steps per mm"_s);
        static_cast<QSpinBox *>(app.panel.size(u"teeth"_s))->setValue(16);
        QCOMPARE(app.panel.ratio(), u"32 mm per turn"_s);
        app.project.undo();
        QCOMPARE(app.panel.ratio(), u"40 mm per turn"_s);
        app.field<QPushButton>("linkDelete").click();
        QVERIFY(app.work.links().links.isEmpty() && !app.links.isInUse());
    }

    // S3: a joint that is driven already.
    void refusesASecondDrive() {
        Machine app;
        app.belt();
        app.action("link-rack").trigger();
        Machine::choose(app.panel.driver(), 1);
        Machine::choose(app.panel.driven(), app.panel.driven().findData(u"mate-3"_s));
        QCOMPARE(app.panel.problem(), u"This joint is already driven by Belt drive."_s);
        QVERIFY(!app.panel.isAcceptable() && !app.links.accept());
        QCOMPARE(app.work.links().links.size(), 1);
    }

    // S2: what is missing, and another joint in its place.
    void repairsALink() {
        Machine app;
        app.belt();
        app.run("delete_mates", R"({"mates":["mate-1"]})");
        QVERIFY(app.row(u"link-1"_s)->text().contains(u"incomplete"_s));
        app.open(u"link-1"_s);
        QVERIFY(app.field<QLabel>("linkIncomplete").isVisible() && app.panel.driver().currentIndex() < 0);
        QVERIFY(!app.drive.isVisible());
        app.field<QPushButton>("linkRepair").click();
        app.panel.driver().hidePopup();
        Machine::choose(app.panel.driver(), 0);
        QVERIFY(app.work.links().links[0].isWhole && app.drive.isVisible());
        QCOMPARE(app.work.links().links[0].drivers, QStringList{u"mate-2"_s});
    }

    // E5: both wheels drive the carriage.
    void drivesTogether() {
        Machine app;
        app.run("add_link", R"({"kind":"screw","drivers":["mate-1"],"driven":"mate-3","sizes":{"pitch":2,"starts":4}})");
        app.open(u"link-1"_s);
        QCOMPARE(app.panel.ratio(), u"8 mm per turn"_s);
        QCOMPARE(app.panel.together().menu()->actions().size(), 1);
        app.panel.together().menu()->actions().first()->trigger();
        QCOMPARE(app.work.links().links[0].drivers, (QStringList{u"mate-1"_s, u"mate-2"_s}));
        QCOMPARE(app.field<QLabel>("linkOthers").text(), u"Together with Wheel 2 on Frame"_s);
        app.drive.number().setValue(360);
        QVERIFY(std::abs(app.value("mate-2") - 360) < 1e-6 && std::abs(app.value("mate-3") - 8) < 1e-6);
    }

    // E4, A1: the handle goes round more than once, the parts follow in the view, and only letting go changes the project.
    void turnsByHand() {
        Machine app;
        app.belt();
        app.open(u"link-1"_s);
        app.drive.handle().setSliderDown(true);
        for (const int notch : {90, 180, 270, 359, 90})
            app.drive.handle().setSliderPosition(notch);
        QVERIFY(app.drawn());
        QVERIFY2(std::abs(app.drive.number().value() - 450) < 1e-6, qPrintable(app.drive.number().text()));
        QVERIFY(std::abs(app.value("mate-3")) < 1e-9);
        app.drive.handle().setSliderDown(false);
        QVERIFY(std::abs(app.value("mate-1") - 450) < 1e-6 && std::abs(app.value("mate-3") - 50) < 1e-6);
        QCOMPARE(app.drive.handle().value(), 90);
        app.project.undo();
        QVERIFY(std::abs(app.value("mate-1")) < 1e-9);

        // The slide ends at 60 mm, which is one turn and a half.
        app.turn({90, 180, 270, 0, 90, 180, 270});
        QVERIFY(std::abs(app.value("mate-1") - 540) < 1e-4);
        QVERIFY2(app.drive.message().contains(u"60 mm"_s), qPrintable(app.drive.message()));
        app.drive.number().setValue(-90);
        QVERIFY(std::abs(app.value("mate-3") + 10) < 1e-6 && app.drive.message().isEmpty());
        QTest::keyClick(&app.drive.handle(), Qt::Key_Up);
        QVERIFY(std::abs(app.value("mate-1") + 89) < 1e-6);
    }

    // E4: a motor on a joint, its speed, and a run on a clock of the test.
    void runsAMotor() {
        Machine app;
        app.belt();
        app.links.drive(u"mate-1"_s);
        settleLayout();
        QVERIFY(!app.panel.driver().isVisible() && !app.drive.speed().isVisible());
        app.drive.motor().click();
        QCOMPARE(app.work.links().motors.size(), 1);
        QCOMPARE(app.drive.speed().value(), 60.0);
        app.drive.speed().setValue(30);
        QCOMPARE(app.work.links().motors[0].speed, 30.0);
        const auto &motion = app.links.motion();
        app.drive.runButton().click();
        QVERIFY(motion.isRunning());
        app.links.motion().advance(0.5);
        QVERIFY(app.drawn());
        app.links.motion().advance(0.5);
        QVERIFY(app.drawn());
        QVERIFY(std::abs(motion.value() - 180) < 1e-6);
        QVERIFY(std::abs(app.value("mate-1")) < 1e-9);
        app.links.escape(); // ends the run, not the panel
        QVERIFY(!motion.isRunning() && app.links.isInUse());
        QVERIFY(std::abs(app.value("mate-1") - 180) < 1e-6 && std::abs(app.value("mate-3") - 20) < 1e-6);
        app.project.undo();
        QVERIFY(std::abs(app.value("mate-1")) < 1e-9); // the whole run is one step

        app.drive.runButton().click();
        for (int i = 0; i < 40 && motion.isRunning(); ++i) {
            app.links.motion().advance(0.25);
            QVERIFY(app.drawn());
        }
        QVERIFY(!motion.isRunning()); // the slide is at its limit
        QVERIFY(std::abs(app.value("mate-3") - 60) < 1e-4);
        QVERIFY2(app.drive.message().contains(u"60 mm"_s), qPrintable(app.drive.message()));
        app.drive.motor().click();
        QVERIFY(app.work.links().motors.isEmpty());
    }

    // E4: the speed that the part states, until another one is typed.
    void takesTheSpeedOfThePart() {
        Machine app;
        app.run("add_parameter", R"({"name":"speed","formula":"45","part":"part-2"})");
        app.run("add_drive", R"({"mate":"mate-1"})");
        app.links.drive(u"mate-1"_s);
        const auto says = [&] {
            return std::ranges::any_of(app.drive.findChildren<QLabel *>(), [](const auto *label) { return label->isVisible() && label->text() == u"from the part"_s; });
        };
        settleLayout();
        QCOMPARE(app.drive.speed().value(), 45.0);
        QVERIFY(says());
        app.drive.speed().setValue(20);
        QVERIFY(!says());
        QCOMPARE(app.work.links().motors[0].speed, 20.0);
    }

    // What is in a sub-assembly: its link opens it, and moves what is in it.
    void movesInASubAssembly() {
        Machine app;
        app.belt();
        app.run("create_assembly", R"({"name":"Axis","instances":["inst-1","inst-2","inst-3","inst-4"]})");
        app.links.edit(u"link-1"_s);
        settleLayout();
        QVERIFY(!app.work.open().isEmpty());
        QVERIFY(app.drive.isVisible());
        app.drive.number().setValue(90);
        QVERIFY(std::abs(app.value("mate-3") - 10) < 1e-6);
        app.links.escape();
        QVERIFY(!app.work.open().isEmpty()); // Esc closes the panel first
    }

    // A motor is refused where a linked joint has one, by the name of that one.
    void refusesASecondMotor() {
        Machine app;
        app.belt();
        app.run("add_drive", R"({"mate":"mate-1"})");
        app.links.drive(u"mate-3"_s);
        app.drive.motor().click();
        QVERIFY2(app.panel.problem().contains(u"has a motor already"_s), qPrintable(app.panel.problem()));
        QCOMPARE(app.work.links().motors.size(), 1);
    }

    // One panel at a time, and none in another workspace.
    void closesForOthers() {
        Machine app;
        app.belt();
        app.open(u"link-1"_s);
        app.mode.mates().edit(u"mate-1"_s);
        QVERIFY(!app.links.isInUse() && app.mode.mates().isInUse());
        app.links.edit(u"link-1"_s);
        QVERIFY(app.links.isInUse() && !app.mode.mates().isInUse());
        app.frame.setWorkspace(WorkspaceFrame::Model);
        QVERIFY(!app.links.isInUse());
    }

    // Pulling the parts apart ends a motor, and what it moved stands as before; a link opened then puts the parts together again.
    void givesWayToTheExplodedView() {
        Machine app;
        app.belt();
        app.run("add_drive", R"({"mate":"mate-1"})");
        const auto last = app.project.undoStep()->command;
        auto &explode = app.mode.explode();
        const double stood = app.carriage();
        for (const char *tool : {"assembly-explode", "assembly-interference"}) {
            app.links.drive(u"mate-1"_s);
            app.drive.runButton().click();
            app.links.motion().advance(0.5);
            QVERIFY(app.drawn());
            QVERIFY(std::abs(app.carriage() - stood) > 1);
            app.action(tool).trigger();
            QVERIFY(explode.isInUse() && !app.links.isInUse() && !app.links.motion().isRunning());
            QVERIFY(std::abs(app.carriage() - stood) < 1e-6);
            QTRY_VERIFY_WITH_TIMEOUT(explode.isCurrent(), 20000);
            explode.exploded().setShare(1);
            QVERIFY(!explode.exploded().isTogether());
            app.links.edit(u"link-1"_s);
            QVERIFY(app.links.isInUse() && !explode.isInUse() && explode.exploded().isTogether());
            QVERIFY(std::abs(app.carriage() - stood) < 1e-6);
        }
        QCOMPARE(app.project.undoStep()->command, last); // nothing was changed
    }

    // What a check of the open positions found is shown where the check had the parts, also when a link was open before.
    void showsACheckAfterALink() {
        Machine app;
        app.belt();
        auto &explode = app.mode.explode();
        const double stood = app.carriage();
        explode.openCheck();
        explode.panel().findChild<QComboBox *>()->setCurrentIndex(1); // all sliding joints open
        explode.panel().findChild<QPushButton *>(u"checkInterference"_s)->click();
        QTRY_VERIFY_WITH_TIMEOUT(!explode.check().isRunning(), 20000);
        QVERIFY(std::abs(std::abs(app.carriage() - stood) - 60) < 1e-6);
        app.links.drive(u"mate-1"_s);
        app.drive.number().setValue(90);
        app.project.undo();
        QVERIFY(std::abs(app.carriage() - stood) < 1e-6);
        app.links.motion().show(u"mate-1"_s, 0, 45);
        QVERIFY(app.links.motion().isActive());
        explode.openCheck();
        QVERIFY(std::abs(std::abs(app.carriage() - stood) - 60) < 1e-6);
    }
};

QTEST_MAIN(AssemblyLinksTest)
#include "assembly_links_test.moc"
