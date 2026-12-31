// Belt drives and motors at the end of a rail in the Assembly workspace: three clicks and the length of the belt, a closed loop and its idler,
// and a motor that is dropped at a rail (DLG-MOTION-02, SCR-MOTION-02 E1, E8 and E9; R-MOT-006, R-MOT-007).
#include "assembly_fixture.h"
#include "assembly_links.h"
#include "assembly_tree.h"
#include "belt_mode.h"
#include "belt_panel.h"
#include "driven_parts.h"
#include "length_field.h"
#include "library_drag.h"
#include "library_rail.h"
#include "link_mode.h"
#include "link_panel.h"
#include "mate_mode.h"
#include "snap_mode.h"
#include "snap_panel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDropEvent>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QtTest>

#include <functional>
#include <memory>

namespace {

void type(LengthField &field, const QString &text) {
    field.setFocus();
    field.selectAll();
    QTest::keyClicks(&field, text);
    QTest::keyClick(&field, Qt::Key_Tab); // Enter is OK
}

struct Workshop : Opened {
    QTemporaryDir profile;
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    AssemblyMode &mode = *frame.modes().find<AssemblyMode>();
    AssemblyWork &work = mode.work();
    BeltMode &belts = mode.belts();
    BeltPanel &panel = belts.panel();
    SnapMode &snap = mode.snap();

    explicit Workshop(const std::function<bool(Project &)> &made) : Opened("", {1700, 1000}) {
        [&] {
            settings.setProfileFolder(profile.path());
            QVERIFY2(made(project), qPrintable(project.problem()));
            QVERIFY(rebuilt(project));
            auto &rail = *window.findChild<LibraryRail *>();
            rail.readLibrary();
            QVERIFY(QTest::qWaitFor([&] { return !rail.isReading(); }, 20000));
            frame.setWorkspace(WorkspaceFrame::Assembly);
            look({300, 30, 100}, 1000);
        }();
    }
    void look(const Vec3 &at, double height) {
        view.setCamera({at, 0, 90, height, false});
        settleLayout();
    }
    void run(const char *command, const QByteArray &args) { QVERIFY2(runCommand(project, command, args), qPrintable(project.problem())); }
    QAction &action(const char *name) { return *window.findChild<QAction *>(QLatin1StringView(name)); }
    template <typename Widget> Widget &field(const char *name) { return *window.findChild<Widget *>(QLatin1StringView(name)); }
    QString words(const char *name) { return field<QLabel>(name).isVisible() ? field<QLabel>(name).text() : QString(); }
    bool tried() {
        return QTest::qWaitFor([this] { return !belts.isTrying() && !snap.isTrying(); }, 20000);
    }
    // Clicks the pulley, the idler and, when wanted, the carriage.
    void pick(double apart, bool isClamped = true) {
        action("belt-drive").trigger();
        QVERIFY(panel.isVisible() && belts.wantsEscape());
        click(seen({-32 + 7, 64, 110}));
        click(seen({apart - 32 + 8, 64, 101}));
        if (isClamped)
            click(seen({40, 44, 113}));
        QVERIFY(tried());
    }
    LinkList::Link link() { return work.links().links.value(0); }
    Vec3 shift(const char *path) { return work.list().placementOf(QLatin1StringView(path)).shift; }
    template <typename Event> void send(const QPointF &at) {
        const std::unique_ptr<QMimeData> data(LibraryDrag::dragData({.part = u"stepper-motor-nema-17"_s, .size = {}, .mode = u"footprint"_s, .settings = {}}));
        Event event(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
        QApplication::sendEvent(&view, &event);
    }
    void drop(const QPointF &at) {
        send<QDragEnterEvent>(at);
        send<QDragMoveEvent>(at);
        send<QDropEvent>(at);
        QVERIFY(tried());
    }
    void dragTo(const QPointF &from, const QPointF &to) {
        QTest::mousePress(&view, Qt::LeftButton, {}, from.toPoint());
        QTest::mouseMove(&view, ((from + to) / 2).toPoint());
        QTest::mouseMove(&view, to.toPoint());
        QTest::mouseRelease(&view, Qt::LeftButton, {}, to.toPoint());
    }
};

/** The room in the Properties at 100 %, beside the scroll bar; what a panel needs more than that is cut off. */
constexpr int ROOM = 226;
int widthOf(const QWidget &panel) { return panel.findChild<QScrollArea *>()->widget()->minimumSizeHint().width(); }

bool railOnly(Project &project) { return driven_parts::rail(project); }

} // namespace

class AssemblyBeltsTest : public QObject {
    Q_OBJECT
private slots:
    // DLG-MOTION-02 E1 to E5, S1, A1; R-MOT-006 C1, C2, C5, V1: 40 mm per turn, a loop of 1,370 mm, 1,450 mm to buy, 80 steps per mm.
    void makesABeltDriveWithThreeClicks() {
        Workshop app([](Project &project) { return driven_parts::driven(project, 665); });
        app.action("belt-drive").trigger();
        QVERIFY(app.panel.isVisible());
        QVERIFY2(app.panel.hint().startsWith(u"Click the pulley, then the idler"), qPrintable(app.panel.hint()));
        QVERIFY(!app.panel.isAcceptable());
        app.click(app.seen({-25, 64, 110}));
        QCOMPARE(app.panel.picked(BeltPanel::Pulley).id, u"inst-6"_s);
        QCOMPARE(app.panel.hint(), u"Now click the idler"_s);
        QVERIFY(app.belts.hint().value_or(QString()).startsWith(u"Now click the idler"));
        app.click(app.seen({641, 64, 101}));
        QCOMPARE(app.panel.picked(BeltPanel::Idler).id, u"inst-3"_s);
        QCOMPARE(app.panel.wanted(), BeltPanel::Clamp);
        app.click(app.seen({40, 44, 113}));
        QCOMPARE(app.panel.picked(BeltPanel::Clamp).name, u"Carriage"_s);
        QVERIFY(app.tried());
        QVERIFY2(app.panel.isAcceptable(), qPrintable(app.panel.problem()));
        QCOMPARE(app.words("beltRatio"), u"40 mm per motor turn"_s);
        QCOMPARE(app.words("beltLength"), u"Loop 1370 mm"_s);
        QCOMPARE(app.words("beltBuy"), u"Buy 1450 mm"_s);
        QVERIFY2(app.words("beltFirmware").startsWith(u"80.00 steps per mm"), qPrintable(app.words("beltFirmware")));
        QVERIFY(app.panel.sentence().contains(u"40 mm per motor turn. Loop 1370 mm. Buy 1450 mm."));
        QVERIFY(app.words("beltLine").isEmpty() && app.words("beltMove").isEmpty());
        QVERIFY(app.work.links().links.isEmpty()); // nothing before OK
        QTest::keyClick(&app.view, Qt::Key_Return);
        QVERIFY(!app.belts.isInUse());
        QVERIFY(rebuilt(app.project));
        QCOMPARE(app.work.links().links.size(), 1);
        QVERIFY(app.link().belt && !app.link().belt->isClosed);
        QCOMPARE(app.work.list().instances.size(), 7); // with its clamp
        QVERIFY(app.mode.links().isInUse());           // it goes on to the link, where it can be driven
        QVERIFY2(app.words("linkBelt").contains(u"1370 mm") && app.words("linkBelt").contains(u"1450 mm"), qPrintable(app.words("linkBelt")));
        app.project.undo();
        QVERIFY(app.work.links().links.isEmpty());
        QCOMPARE(app.work.list().instances.size(), 6);
    }

    // E5: the driver board splits each step.
    void showsTheStepsOfTheDriverBoard() {
        Workshop app([](Project &project) { return driven_parts::driven(project, 665); });
        app.pick(665);
        auto &split = app.field<QComboBox>("beltMicrosteps");
        QCOMPARE(split.currentText(), u"1/16"_s);
        QCOMPARE(split.count(), 3);
        split.setCurrentIndex(split.findText(u"1/32"_s));
        emit split.activated(split.currentIndex());
        QVERIFY(app.tried());
        QVERIFY2(app.words("beltFirmware").startsWith(u"160.00 steps per mm"), qPrintable(app.words("beltFirmware")));
    }

    // E2, E6, E7, E8; R-MOT-006 C3, C4: the nearest loop, how far the idler goes for it, and a slot that is too short.
    void fitsAClosedLoop() {
        Workshop app([](Project &project) { return driven_parts::driven(project, 98); });
        app.look({20, 40, 100}, 300);
        app.pick(98);
        auto &kind = app.field<QComboBox>("beltKind");
        QVERIFY(!app.field<LengthField>("beltLoop").isVisible() && !app.field<LengthField>("beltSlot").isVisible());
        kind.setCurrentIndex(1);
        emit kind.activated(1);
        QVERIFY(app.tried());
        QVERIFY2(app.panel.isAcceptable(), qPrintable(app.panel.problem()));
        QVERIFY2(app.words("beltBuy").startsWith(u"Buy the closed loop of "), qPrintable(app.words("beltBuy")));
        auto &loop = app.field<LengthField>("beltLoop");
        QVERIFY(loop.isVisible());
        type(loop, u"240"_s);
        QVERIFY(app.tried());
        QCOMPARE(app.words("beltMove"), u"Move the idler 2.0 mm away from the motor"_s);
        auto &slot = app.field<LengthField>("beltSlot");
        type(slot, u"1"_s);
        QVERIFY(app.tried());
        QVERIFY(!app.panel.isAcceptable());
        QVERIFY2(app.panel.problem().contains(u"slot allows only 1 mm"), qPrintable(app.panel.problem()));
        type(slot, u"5"_s);
        QVERIFY(app.tried());
        QVERIFY(app.panel.isAcceptable());
        app.field<QPushButton>("beltMoveIt").click();
        QVERIFY(app.tried());
        QVERIFY(app.words("beltMove").isEmpty());
        const double before = app.shift("inst-3").x;
        QVERIFY(app.belts.accept());
        QVERIFY(std::abs(app.shift("inst-3").x - before - 2) < 1e-3);
        QVERIFY(app.link().belt && app.link().belt->isClosed);
    }

    // S2, R-MOT-006 C6: how far they are out of line, and the button that lines them up.
    void linesUpThePulleys() {
        Workshop app([](Project &project) { return driven_parts::driven(project, 665, 3); });
        app.pick(665);
        QCOMPARE(app.words("beltLine"), u"The pulleys are 3 mm out of line"_s);
        const double before = app.shift("inst-3").z;
        app.field<QPushButton>("beltLineUp").click();
        QVERIFY(app.tried());
        QVERIFY(app.words("beltLine").isEmpty());
        QVERIFY(app.belts.accept());
        QVERIFY(std::abs(app.shift("inst-3").z - before + 3) < 1e-3);
    }

    // S3, R-MOT-006 C7: a post in the way is named, and drawn in red over what it was.
    void namesWhatIsInTheWay() {
        Workshop app([](Project &project) {
            if (!driven_parts::driven(project, 665))
                return false;
            addBlock(project, 7, R"("width":10,"depth":40,"distance":60)");
            return runCommand(project, "rename_part", R"({"part":"part-7","name":"Post"})") &&
                   linked_parts::put(project, 7, 400, 44, 60);
        });
        const auto reds = [&app] {
            int found = 0;
            const auto picture = app.view.grab().toImage();
            for (int y = 0; y < picture.height(); ++y)
                for (int x = 0; x < picture.width(); ++x)
                    if (const auto colour = picture.pixelColor(x, y); colour.red() > colour.green() + 60 && colour.red() > colour.blue() + 60)
                        ++found;
            return found;
        };
        const int before = reds();
        app.pick(665);
        QVERIFY2(app.words("beltWarning").contains(u"The belt runs into Post, drawn in red."), qPrintable(app.words("beltWarning")));
        QVERIFY(app.panel.isAcceptable()); // it is told and not refused
        QVERIFY2(reds() > before + 50, qPrintable(QString::number(reds())));
    }

    // SCR-MOTION-02 E9: the belt of a link, and the panel to change it; what was picked stays.
    void changesTheBeltOfALink() {
        Workshop app([](Project &project) { return driven_parts::driven(project, 665); });
        app.pick(665);
        QVERIFY(app.belts.accept());
        QVERIFY(rebuilt(app.project));
        app.field<QPushButton>("beltChange").click();
        QVERIFY(app.belts.isInUse() && !app.mode.links().isInUse());
        QVERIFY(app.tried());
        QVERIFY(!app.field<QPushButton>("beltPick-0").isEnabled());
        QCOMPARE(app.field<QPushButton>("beltPick-2").text(), u"Carriage"_s);
        QVERIFY(!app.panel.isAcceptable()); // nothing is changed yet
        auto &split = app.field<QComboBox>("beltMicrosteps");
        split.setCurrentIndex(0);
        emit split.activated(0);
        QVERIFY(app.tried());
        QVERIFY(app.panel.isAcceptable());
        QVERIFY(app.belts.accept());
        QCOMPARE(app.work.links().links.size(), 1);
        QCOMPARE(app.link().belt->wheels.size(), 2);
    }

    // C10: the table of cables and belts in Print BOM.
    void listsTheBeltToBuy() {
        Workshop app([](Project &project) { return driven_parts::driven(project, 665); });
        app.pick(665);
        QVERIFY(app.belts.accept());
        const auto bill = app.project.query(u"parts_list"_s, "{}").value_or(QByteArray());
        QVERIFY2(bill.contains("GT2 belt, 6 mm wide"), bill.constData());
        QVERIFY(bill.contains("1450"));
    }

    // One panel at a time, Esc closes it, and a hand-made link between two joints is still there.
    void opensOnePanelAtATime() {
        Workshop app([](Project &project) { return driven_parts::driven(project, 665); });
        app.action("belt-drive").trigger();
        app.action("link-belt").trigger();
        QVERIFY(!app.belts.isInUse() && app.mode.links().isInUse());
        app.action("belt-drive").trigger();
        QVERIFY(app.belts.isInUse() && !app.mode.links().isInUse());
        settleLayout();
        QVERIFY2(widthOf(app.panel) <= ROOM, qPrintable(QString::number(widthOf(app.panel))));
        QTest::keyClick(&app.view, Qt::Key_Escape);
        QVERIFY(!app.belts.isInUse() && !app.panel.isVisible());
    }

    // R-MOT-007 TC-1, C1 to C5; SCR-MOTION-02 E8
    void snapsAMotorToTheEndOfARail_data() {
        QTest::addColumn<bool>("isBack");
        QTest::addColumn<double>("y");
        QTest::newRow("back") << true << 64.;
        QTest::newRow("front") << false << -64.;
    }
    void snapsAMotorToTheEndOfARail() {
        QFETCH(bool, isBack);
        QFETCH(double, y);
        Workshop app(railOnly);
        app.drop(app.seen({0, 0, 100}) + QPointF(-12, 5));
        QVERIFY(app.snap.isInUse() && app.snap.panel().isVisible());
        QCOMPARE(app.snap.name(), std::optional(app.work.list().instances.last().name));
        app.field<QRadioButton>(isBack ? "snapBack" : "snapFront").click();
        QVERIFY(app.tried());
        for (const auto &[name, value] : {std::pair("snapOut", u"32"_s), std::pair("snapBeside", u"64"_s)}) {
            auto &offset = app.field<LengthField>(name);
            type(offset, value);
            QVERIFY(app.tried());
        }
        QVERIFY(app.field<QCheckBox>("snapPulley").isChecked());
        QVERIFY2(app.snap.panel().isAcceptable(), qPrintable(app.snap.panel().problem()));
        settleLayout();
        QVERIFY2(widthOf(app.snap.panel()) <= ROOM, qPrintable(QString::number(widthOf(app.snap.panel()))));
        QTest::keyClick(&app.view, Qt::Key_Return);
        QVERIFY(!app.snap.isInUse());
        QCOMPARE(app.work.list().instances.size(), 4);
        const auto motor = app.work.list().placementOf(u"inst-3"_s), pulley = app.work.list().placementOf(u"inst-4"_s);
        QVERIFY2(std::hypot(motor.shift.x + 32, motor.shift.y - y) < 1e-3, qPrintable(u"%1, %2"_s.arg(motor.shift.x).arg(motor.shift.y)));
        QVERIFY(std::hypot(pulley.shift.x + 32, pulley.shift.y - y) < 1e-3 && pulley.shift.z > motor.shift.z);
        QCOMPARE(app.work.chosen(), QStringList{u"inst-3"_s});
    }

    // C1: farther than 20 px from the end the motor is only put there.
    void leavesAMotorThatIsFarFromAnyEnd() {
        Workshop app(railOnly);
        app.drop(app.seen({0, 0, 100}) + QPointF(-28, 0));
        QVERIFY(!app.snap.isInUse());
        QCOMPARE(app.work.list().instances.size(), 3);
    }

    // C1, C4: a placed motor that is dragged to the end, and a dimension that is dragged in the view.
    void dragsTheMotorAndItsOffset() {
        Workshop app(railOnly);
        app.click(app.seen({-85, 250, 80}));
        QCOMPARE(app.work.chosen(), QStringList{u"inst-2"_s});
        const auto from = app.seen({-85, 250, 80});
        app.dragTo(from, app.seen({612, 0, 100}));
        QVERIFY(app.snap.isInUse());
        QVERIFY(app.tried());
        const double before = app.snap.plan()["beside"_L1].toDouble();
        const auto grip = app.snap.grips()[1];
        const double scale = std::abs(app.seen({0, 10, 100}).y() - app.seen({0, 0, 100}).y()) / 10; // px per mm
        app.dragTo(grip, grip - QPointF(0, 20 * scale));
        QVERIFY(app.tried());
        const double after = app.snap.plan()["beside"_L1].toDouble();
        QVERIFY2(after > before + 5, qPrintable(u"%1 to %2"_s.arg(before).arg(after)));
        QCOMPARE(app.field<LengthField>("snapBeside").length(), after);
        QVERIFY(app.snap.accept());
        QVERIFY(std::abs(app.shift("inst-2").y - after) < 1e-3);
        QVERIFY(app.shift("inst-2").x > 600);
    }

    // The menu of the tree: the next click picks the rail; what is no rail is told.
    void picksTheRailFromTheTree() {
        Workshop app([](Project &project) { return driven_parts::rail(project) && driven_parts::carriage(project, 665); });
        auto &tree = *app.window.findChild<AssemblyTree *>();
        app.work.choose({u"inst-1"_s});
        QVERIFY(!tree.menu()->findChild<QAction *>(u"motor-beside-rail"_s));
        app.work.choose({u"inst-2"_s});
        auto *beside = tree.menu()->findChild<QAction *>(u"motor-beside-rail"_s);
        QVERIFY(beside);
        beside->trigger();
        QVERIFY(app.snap.isInUse());
        QVERIFY(!app.snap.panel().isAcceptable());
        app.click(app.seen({300, -180, 10}));
        QVERIFY2(app.words("snapProblem").startsWith(u"That is no rail"), qPrintable(app.snap.panel().problem() + app.snap.plan()["end"_L1].toString()));
        app.click(app.seen({500, 5, 120}));
        QVERIFY(app.tried());
        QCOMPARE(app.snap.plan()["end"_L1].toString(), u"end"_s);
        QVERIFY(app.snap.panel().isAcceptable());
        QTest::keyClick(&app.view, Qt::Key_Escape);
        QVERIFY(!app.snap.isInUse());
        QVERIFY(std::abs(app.shift("inst-2").y - 250) < 1e-6); // it stays where it was
    }
};

QTEST_MAIN(AssemblyBeltsTest)
#include "assembly_belts_test.moc"
