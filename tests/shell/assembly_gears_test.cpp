// Pairs of printed gears in the Assembly workspace: the panel that makes and changes them, the pinion that is dragged round the large
// gear, the check of the teeth, and motors under a gear (DLG-MOTION-01, SCR-MOTION-02 E6 and E7; R-MOT-003 to R-MOT-005, UXR-MOTION-001).
#include "assembly_fixture.h"
#include "assembly_links.h"
#include "gear_drive.h"
#include "gear_link_box.h"
#include "gear_mode.h"
#include "gear_panel.h"
#include "geared_parts.h"
#include "timeline.h"
#include "length_field.h"
#include "library_rail.h"
#include "link_mode.h"
#include "link_panel.h"
#include "mate_mode.h"
#include "tool_register.h"

#include <QDoubleSpinBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QToolButton>
#include <QtTest>

#include <numbers>

namespace {

struct Geared : Opened {
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    AssemblyMode &mode = *frame.modes().find<AssemblyMode>();
    AssemblyWork &work = mode.work();
    GearMode &gears = mode.gears();
    GearPanel &panel = gears.panel();
    GearLinkBox &box = mode.links().panel().gears();

    explicit Geared(bool hasBores = false) : Opened("", {1700, 1000}) {
        [&] { QVERIFY2(geared_parts::carriage(project) && (!hasBores || geared_parts::bores(project)), qPrintable(project.problem())); }();
        frame.setWorkspace(WorkspaceFrame::Assembly);
        view.setCamera({{100, 80, 6}, 0, 90, 220, false});
        settleLayout();
    }
    void run(const char *command, const QByteArray &args) { QVERIFY2(runCommand(project, command, args), qPrintable(project.problem())); }
    QAction &action(const char *name) { return *window.findChild<QAction *>(QLatin1StringView(name)); }
    template <typename Widget> Widget &field(const char *name) { return *window.findChild<Widget *>(QLatin1StringView(name)); }
    bool tried() {
        return QTest::qWaitFor([this] { return !gears.isTrying(); }, 20000);
    }
    QJsonObject ask(const QByteArray &type, const QByteArray &args) {
        return QJsonDocument::fromJson(project.query(QString::fromLatin1(type), args).value_or(QByteArray())).object();
    }
    // Makes a pair with the large gear in the middle, without the panel.
    void pair(const QByteArray &more = {}) {
        QVERIFY2(geared_parts::pair(project, more), qPrintable(project.problem()));
        QVERIFY(rebuilt(project));
    }
    QList<int> teeth() {
        const auto teeth = ask("links", "{}")["links"_L1][0]["gears"_L1]["teeth"_L1];
        return {teeth[0].toInt(), teeth[1].toInt()};
    }
    bool checked() {
        return QTest::qWaitFor([this] { return !box.isChecking(); }, 30000);
    }
};

/** The room in the Properties at 100 %, beside the scroll bar; what a panel needs more than that is cut off. */
constexpr int ROOM = 226;
int widthOf(const GearPanel &panel) { return panel.findChild<QScrollArea *>()->widget()->minimumSizeHint().width(); }

double between(const std::array<Vec3, 2> &middles) { return std::hypot(middles[0].x - middles[1].x, middles[0].y - middles[1].y); }

} // namespace

class AssemblyGearsTest : public QObject {
    Q_OBJECT
private slots:
    // R-MOT-003 V1, R-MOT-004 C3, UXR-MOTION-001 V1: one click, OK, and nothing is left to set up.
    void makesAPairWithOneClick() {
        Geared app;
        app.action("assembly-gears").trigger();
        QVERIFY(app.panel.isVisible() && app.gears.wantsEscape());
        QVERIFY(app.tried());
        QCOMPARE(app.panel.ratio().value(), 3.);
        QVERIFY(app.panel.size(u"medium"_s).isChecked());
        QCOMPARE(app.panel.teeth(GearPanel::Pinion).value(), 20);
        QCOMPARE(app.panel.teeth(GearPanel::Gear).value(), 60);
        QVERIFY2(app.panel.distance().startsWith(u"40"), qPrintable(app.panel.distance()));
        QVERIFY(!app.panel.isAcceptable()); // no place yet
        QVERIFY(!app.panel.more().isChecked() && !app.panel.module().isVisible() && !app.panel.backlash().isVisible());
        app.click(app.seen({80, 80, 6}));
        QVERIFY(app.tried());
        QVERIFY2(app.panel.isAcceptable(), qPrintable(app.panel.problem()));
        const auto stands = app.gears.middles();
        QVERIFY(stands);
        QVERIFY(std::abs(between(*stands) - 40) < 1e-6);
        QVERIFY2(std::hypot((*stands)[1].x - 80, (*stands)[1].y - 80) < 0.5, "the large gear stands where the face was clicked");
        QTest::keyClick(&app.view, Qt::Key_Return);
        QVERIFY(!app.gears.isInUse());
        QVERIFY(rebuilt(app.project));
        QCOMPARE(app.work.list().instances.size(), 3);
        QCOMPARE(app.work.mates().mates.size(), 2);
        QCOMPARE(app.work.links().links.size(), 1);
        QVERIFY(app.mode.links().isInUse() && app.box.isVisible()); // it goes on to the link, where the check and the motors are
        app.project.undo();
        QCOMPARE(app.work.list().instances.size(), 1);
        QVERIFY(app.work.mates().mates.isEmpty() && app.work.links().links.isEmpty());
        QVERIFY(!app.mode.links().isInUse());
    }

    // DLG-MOTION-01 I1: the tool brings the Assembly workspace, and places the part that is there.
    void startsFromTheToolBar() {
        Opened app("", {1700, 1000});
        addBlock(app.project, 1, R"("width":200,"depth":160,"distance":6)");
        auto &frame = *app.window.findChild<WorkspaceFrame *>();
        frame.setWorkspace(WorkspaceFrame::Model);
        auto &tools = app.window.tools();
        tools.start(u"gear_pair"_s);
        auto &mode = *frame.modes().find<AssemblyMode>();
        QVERIFY(QTest::qWaitFor([&] { return mode.gears().isInUse(); }));
        QCOMPARE(frame.workspace(), WorkspaceFrame::Assembly);
        QCOMPARE(mode.work().list().instances.size(), 1);
    }

    // What somebody asks for, and what whole teeth make of it.
    void saysWhatWholeTeethGive() {
        Geared app;
        app.gears.open();
        QVERIFY(app.tried());
        QVERIFY2(app.panel.real().isEmpty(), qPrintable(app.panel.real()));
        app.panel.ratio().setValue(3.141);
        QVERIFY(app.tried());
        const int pinion = app.panel.teeth(GearPanel::Pinion).value(), gear = app.panel.teeth(GearPanel::Gear).value();
        QVERIFY(std::abs(double(gear) / pinion - 3.141) < 0.005);
        QVERIFY2(app.panel.real().contains(u"3.141") && app.panel.real().contains(QString::number(gear)), qPrintable(app.panel.real()));
        QCOMPARE(app.panel.ratio().value(), 3.141); // what was asked for stays
        QCOMPARE(app.panel.real(), u"Whole teeth give 3.143 : 1 instead of 3.141 : 1, with 21 and 66 teeth."_s);
        app.panel.ratio().setValue(4);
        QVERIFY(app.tried());
        QCOMPARE(app.panel.teeth(GearPanel::Gear).value(), 80);
        QVERIFY(app.panel.real().isEmpty());
        app.panel.teeth(GearPanel::Pinion).setValue(8); // R-MOT-003 C6
        QVERIFY(app.tried());
        QVERIFY(!app.panel.isAcceptable() && !app.panel.problem().isEmpty());
    }

    // R-MOT-003 C5, DLG-MOTION-01 S2: two shafts leave only some ratios, which are offered and not taken by themselves.
    void offersWhatFitsBetweenShafts() {
        Geared app(true);
        app.gears.open();
        app.panel.onShafts().click();
        QCOMPARE(app.panel.wanted(), GearPanel::Pinion);
        app.click(app.seen({104, 80, 6})); // the rims of both bores
        QCOMPARE(app.panel.wanted(), GearPanel::Gear);
        app.click(app.seen({64, 80, 6}));
        QVERIFY(app.tried());
        QVERIFY2(app.panel.isAcceptable(), qPrintable(app.panel.problem()));
        QVERIFY2(app.panel.distance().startsWith(u"40"), qPrintable(app.panel.distance()));
        QVERIFY(app.field<QLabel>("gearLock").isVisible());
        QCOMPARE_LE(widthOf(app.panel), ROOM);
        app.panel.ratio().setValue(2.5);
        QVERIFY(app.tried());
        QVERIFY(!app.panel.isAcceptable());
        QVERIFY(app.panel.offers().size() >= 2);
        QVERIFY2(app.panel.offers()[0]->text().contains(u"(23 and 57 teeth)"_s), qPrintable(app.panel.offers()[0]->text()));
        QCOMPARE(app.panel.ratio().value(), 2.5);
        app.panel.offers()[0]->click();
        QVERIFY(app.tried());
        QVERIFY2(app.panel.isAcceptable(), qPrintable(app.panel.problem()));
        QCOMPARE(app.panel.teeth(GearPanel::Pinion).value(), 23);
        QVERIFY(app.gears.accept());
        QCOMPARE(app.teeth(), QList<int>({23, 57}));
    }

    // R-MOT-003 TC-4: the pinion goes 70° round the large gear, and stays as far from it and in its teeth.
    void dragsThePinionRoundTheLargeGear() {
        Geared app;
        app.pair();
        const auto link = app.work.links().links.front().id;
        app.gears.edit(link);
        QVERIFY(app.tried());
        const auto was = *app.gears.middles();
        QVERIFY(std::abs(between(was) - 40) < 1e-6);
        const double start = std::atan2(was[0].y - was[1].y, was[0].x - was[1].x);
        const auto at = [&](double degrees) {
            const double angle = start + degrees * std::numbers::pi / 180;
            return app.seen({was[1].x + 40 * std::cos(angle), was[1].y + 40 * std::sin(angle), was[1].z});
        };
        app.mouse(QEvent::MouseButtonPress, at(0), Qt::LeftButton, Qt::LeftButton);
        for (int step = 1; step <= 14; ++step) {
            app.mouse(QEvent::MouseMove, at(5 * step), Qt::NoButton, Qt::LeftButton);
            QVERIFY(std::abs(between(*app.gears.middles()) - 40) < 1e-6);
        }
        app.mouse(QEvent::MouseButtonRelease, at(70), Qt::LeftButton, Qt::NoButton);
        QVERIFY(rebuilt(app.project));
        QVERIFY(app.tried());
        QVERIFY2(app.panel.problem().isEmpty(), qPrintable(app.panel.problem()));
        const auto now = *app.gears.middles();
        QVERIFY2(std::abs(between(now) - 40) < 5e-4, qPrintable(QString::number(between(now), 'f', 6)));
        const double angle = std::atan2(now[0].y - now[1].y, now[0].x - now[1].x);
        QVERIFY2(std::abs(std::remainder(angle - start, 2 * std::numbers::pi) * 180 / std::numbers::pi - 70) < 0.2, qPrintable(QString::number(angle)));
        COMPARE_POINT(now[1], was[1].x, was[1].y, was[1].z);
        const auto &placed = app.work.list();
        const auto pinion = placed.placementOf(u"inst-2"_s).shift, gear = placed.placementOf(u"inst-3"_s).shift;
        QVERIFY(std::abs(std::hypot(pinion.x - gear.x, pinion.y - gear.y) - 40) < 5e-4);
        QCOMPARE(app.ask("mesh_check", R"({"link":")" + link.toUtf8() + R"("})")["state"_L1].toString(), u"free"_s);
    }

    // Another ratio and tooth size later: the same gears, joints and link.
    void changesTheSameGears() {
        Geared app;
        app.pair();
        app.mode.links().edit(app.work.links().links.front().id);
        settleLayout();
        QVERIFY(app.box.isVisible());
        app.box.check();
        QVERIFY(app.checked());
        QCOMPARE(app.box.said(), u"No tooth collisions in a full turn."_s);
        app.field<QPushButton>("gearChange").click();
        QVERIFY(app.gears.isInUse() && !app.mode.links().isInUse()); // one panel at a time
        QVERIFY(app.tried());
        QCOMPARE(app.panel.ratio().value(), 3.);
        auto &follow = app.field<QToolButton>("gearFollow");
        app.panel.more().click();
        QVERIFY(!follow.isVisible()); // from the printer
        const double printers = app.panel.backlash().length();
        app.panel.backlash().setFocus();
        app.panel.backlash().selectAll();
        QTest::keyClicks(&app.panel.backlash(), "0.3 mm\t");
        QVERIFY(app.tried());
        QVERIFY(follow.isVisible());
        QCOMPARE(app.panel.backlash().length(), 0.3);
        QCOMPARE_LE(widthOf(app.panel), ROOM);
        follow.click();
        QVERIFY(app.tried());
        QVERIFY(!follow.isVisible());
        QCOMPARE(app.panel.backlash().length(), printers);
        app.panel.ratio().setValue(2);
        app.panel.size(u"coarse"_s).click();
        QVERIFY(app.tried());
        QVERIFY2(app.panel.isAcceptable(), qPrintable(app.panel.problem()));
        QVERIFY(app.gears.accept());
        QVERIFY(rebuilt(app.project));
        QCOMPARE(app.work.list().instances.size(), 3);
        QCOMPARE(app.work.mates().mates.size(), 2);
        QCOMPARE(app.work.links().links.size(), 1);
        QCOMPARE(app.teeth(), QList<int>({20, 40}));
        const auto &placed = app.work.list();
        const auto pinion = placed.placementOf(u"inst-2"_s).shift, gear = placed.placementOf(u"inst-3"_s).shift;
        QVERIFY(std::abs(std::hypot(pinion.x - gear.x, pinion.y - gear.y) - 45) < 1e-3);
        // R-MOT-004 C6: the check is out of date.
        QVERIFY(app.mode.links().isInUse());
        QCOMPARE(app.box.said(), u"The gears changed since the last check. Check again."_s);
        app.box.check();
        QVERIFY(app.checked());
        QCOMPARE(app.box.said(), u"No tooth collisions in a full turn."_s);
    }

    // SCR-MOTION-02 E7, R-MOT-005: a motor of the library under the pinion, and only one.
    void putsAMotorUnderAGear() {
        Geared app;
        auto &rail = *app.window.findChild<LibraryRail *>();
        rail.readLibrary();
        QVERIFY(QTest::qWaitFor([&] { return !rail.isReading(); }, 30000));
        app.pair();
        GearDrive drive(app.project, app.work, rail, nullptr);
        QMenu ofHost;
        drive.addTo(ofHost, u"inst-1"_s);
        QVERIFY(ofHost.isEmpty());
        QMenu ofGear;
        drive.addTo(ofGear, u"inst-2"_s);
        QCOMPARE(ofGear.actions().size(), 1);
        QCOMPARE(ofGear.actions().front()->text(), u"Drive this gear"_s);
        auto *motor = ofGear.findChild<QAction *>(u"gear-motor-stepper-motor-nema-17"_s);
        QVERIFY(motor && motor->isEnabled());
        const auto room = ofGear.findChild<QAction *>(u"gear-motor-room-1.5"_s);
        QVERIFY(room && room->isChecked());
        const auto steps = [&] { return app.project.history()->size(); };
        const auto before = steps();
        QSignalSpy done(&drive, &GearDrive::done);
        motor->trigger();
        QCOMPARE(done.size(), 1);
        QVERIFY2(drive.why().isEmpty(), qPrintable(drive.why()));
        QCOMPARE(steps(), before + 1);
        QVERIFY(rebuilt(app.project));
        QCOMPARE(app.work.list().instances.size(), 4);
        const auto *link = app.work.links().link(app.work.links().links.front().id);
        QVERIFY(link && link->gears && link->gears->motors.contains(link->gears->pinionJoint));
        const auto stands = app.work.list().placementOf(app.work.list().places.last().path).shift;
        QVERIFY2(stands.z < 1e-6, qPrintable(QString::number(stands.z))); // under the carriage
        QMenu again;
        drive.fill(again, link->gears->pinionJoint);
        QCOMPARE(again.actions().size(), 1);
        QVERIFY(!again.actions().front()->isEnabled());
    }

    // Esc drops a drag first, then closes; and nothing is left in the project.
    void leavesWithEscape() {
        Geared app;
        app.gears.open();
        app.click(app.seen({80, 80, 6}));
        QVERIFY(app.tried());
        const auto was = *app.gears.middles();
        app.mouse(QEvent::MouseButtonPress, app.seen(was[0]), Qt::LeftButton, Qt::LeftButton);
        app.mouse(QEvent::MouseMove, app.seen({80, 120, was[0].z}), Qt::NoButton, Qt::LeftButton);
        QVERIFY(std::abs((*app.gears.middles())[0].y - was[0].y) > 5);
        app.gears.escape();
        QVERIFY(app.gears.isInUse());
        COMPARE_POINT((*app.gears.middles())[0], was[0].x, was[0].y, was[0].z);
        app.gears.escape();
        QVERIFY(!app.gears.isInUse() && !app.panel.isVisible());
        QCOMPARE(app.work.list().instances.size(), 1);
    }
};

QTEST_MAIN(AssemblyGearsTest)
#include "assembly_gears_test.moc"
