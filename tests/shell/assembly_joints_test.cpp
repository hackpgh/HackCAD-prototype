// Joints between placed parts in the Assembly workspace: the panel, moving a jointed part, the joints that are made or offered by
// themselves, and Make it move (DLG-ASM-01, SCR-ASM-01 E1, E3, E5, E7; R-ASM-004 to R-ASM-007).
#include "assembly_fixture.h"
#include "boxes.h"
#include "length_field.h"
#include "library_details.h"
#include "library_drag.h"
#include "library_rail.h"
#include "machined_mode.h"
#include "machined_panel.h"
#include "make_it_move.h"
#include "mate_keeping.h"
#include "mate_mode.h"
#include "mate_offers.h"
#include "mate_panel.h"
#include "mate_rows.h"
#include "model_tree.h"
#include "theme.h"
#include "tool_register.h"
#include "value_field.h"

#include <QCheckBox>
#include <QDragEnterEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>
#include <QPushButton>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

// Plate (inst-1) stays still; Post (inst-2) stands 100 mm beside it. Seen from above, a little from the front.
struct Joined : Assembled {
    MateMode &mates = mode.mates();
    MatePanel &panel = mates.panel();

    Joined() {
        put(1, 0, 0);
        put(2, 100, 0);
        mates.setWantsNoMotion([] { return true; });
        view.setCamera({{60, 10, 0}, 0, 60, 200, false});
        settleLayout();
    }
    QListWidget &joints() { return window.findChild<MateRows *>()->rows(); }
    const MateList::Mate &mate(int number = 0) { return work.mates().mates[number]; }
    bool tried() {
        return QTest::qWaitFor([this] { return !mates.isTrying(); });
    }
    // The upper front edge of a part, which runs along x.
    static QByteArray edge(const char *place, int part) {
        const auto step = "extrude-" + QByteArray::number(part);
        return R"({"place":")" + QByteArray(place) + R"(","on":"edge","name":{"feature":")" + step + R"(","path":")" + step + "/line-1/side+" + step +
               R"(/region(line-1,line-2,line-3,line-4)/end"}})";
    }
    // Post slides along the front edge of Plate, and stays where it stands.
    void slider(const QByteArray &more = {}) {
        run("add_mate", R"({"type":"slider","moving":)" + edge("inst-2", 2) + R"(,"still":)" + edge("inst-1", 1) + more + "}");
    }
    // The middle of the upper front edge of Post, and of Plate.
    QPointF ofPost() { return seen(work.list().placementOf(u"inst-2"_s).point({10, 0, 20})); }
    QPointF ofPlate() { return seen(work.list().placementOf(u"inst-1"_s).point({20, 0, 10})); }
    // Types a limit of a slider.
    void type(bool isHighest, const QString &text) {
        auto &line = *panel.limit(u"travel"_s, isHighest)->line();
        line.setFocus();
        line.selectAll();
        QTest::keyClicks(&line, text);
    }
    void press(int key) {
        QTest::keyClick(&view, Qt::Key(key));
    }
};

// A project with a bracket of 80 x 80 x 6 mm that has a bore of 22 mm, placed with its corner at 0,0, and the library.
struct Dropping : Opened {
    QTemporaryDir profile;
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    AssemblyMode &mode = *frame.modes().find<AssemblyMode>();
    AssemblyWork &work = mode.work();
    MateOffers &offers = mode.offers();

    Dropping() : Opened("", {1700, 1000}) {
        [&] {
            settings.setProfileFolder(profile.path());
            addBlock(project, 1, R"("width":80,"depth":80,"distance":6)");
            QVERIFY2(runCommand(project, "add_hole", R"({"part":"part-1","face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},)"
                                                     R"("kind":"simple","size":"custom","diameter":22,"through":true,"positions":[{"x":40,"y":40}]})"),
                     qPrintable(project.problem()));
            QVERIFY(rebuilt(project));
            auto &rail = *window.findChild<LibraryRail *>();
            rail.readLibrary();
            QVERIFY(QTest::qWaitFor([&] { return !rail.isReading(); }, 20000));
            frame.setWorkspace(WorkspaceFrame::Assembly);
            QVERIFY2(runCommand(project, "insert_instance", R"({"part":"part-1"})"), qPrintable(project.problem()));
            view.setCamera({{40, 40, 6}, 0, 90, 200, false});
            settleLayout();
        }();
    }
    template <typename Event> bool send(const QPointF &at) {
        const std::unique_ptr<QMimeData> data(LibraryDrag::dragData({.part = u"stepper-motor-nema-17"_s, .size = u"47 mm long"_s, .mode = u"footprint"_s, .settings = {}}));
        Event event(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
        QApplication::sendEvent(&view, &event);
        return event.isAccepted();
    }
    // Drops the motor 5 px from the rim of the bore, and waits for what is offered.
    void drop() {
        const auto at = seen({29, 40, 6}) - QPointF(5, 0);
        QVERIFY(send<QDragEnterEvent>(at) && send<QDragMoveEvent>(at) && send<QDropEvent>(at));
        QVERIFY(QTest::qWaitFor([this] { return !offers.isLooking(); }, 20000));
    }
    QString hint() { return mode.hint().value_or(QString()) + offers.hint().value_or(QString()); }
    render::Placement motor() { return work.list().placementOf(work.list().places.last().path); }
};

} // namespace

class AssemblyJointsTest : public QObject {
    Q_OBJECT
private slots:
    void joinsWhatIsClicked() { // DLG-ASM-01 E1 to E3, S1, S2, I2; R-ASM-004 C1
        Joined app;
        app.action("assembly-joint").trigger();
        QVERIFY(app.mates.wantsEscape());
        QVERIFY(app.panel.isVisible());
        QCOMPARE(app.panel.type(), u"slider"_s);
        QCOMPARE(app.panel.row(u"slider"_s)->text(), u"Slider\nmoves along one line, like a drawer"_s);
        QCOMPARE(app.panel.pickButton(MatePanel::Moving).text(), u"Click it in the view"_s);
        QCOMPARE(app.panel.pickButton(MatePanel::Still).text(), u"Nothing yet"_s);
        app.click(app.ofPost());
        QVERIFY(app.panel.pick(MatePanel::Moving));
        QCOMPARE(app.panel.pick(MatePanel::Moving)->words, u"Post · straight edge"_s);
        QCOMPARE(app.mates.hint(), u"Now click what it moves on"_s);
        app.click(app.ofPlate());
        QVERIFY(app.panel.pick(MatePanel::Still));
        QCOMPARE(app.panel.pick(MatePanel::Still)->words, u"Plate · straight edge"_s);
        QVERIFY(app.tried());
        QCOMPARE(app.work.mates().mates.size(), 0); // only shown so far
        COMPARE_POINT(app.shift(u"inst-2"_s), 100, 0, 0);
        app.press(Qt::Key_Return);
        QVERIFY(!app.panel.isVisible());
        QCOMPARE(app.work.mates().mates.size(), 1);
        COMPARE_POINT(app.shift(u"inst-2"_s), 100, 0, -10); // edge on edge
        QCOMPARE(app.joints().count(), 1);
        QVERIFY2(app.joints().item(0)->text().startsWith(u"Post on Plate\nSlider"_s), qPrintable(app.joints().item(0)->text()));
        QCOMPARE(app.work.chosen(), QStringList{u"inst-2"_s});
        app.project.undo();
        QCOMPARE(app.work.mates().mates.size(), 0);
        COMPARE_POINT(app.shift(u"inst-2"_s), 100, 0, 0);
        QVERIFY(!app.joints().isVisible());
    }

    void joinsInEveryDisplay_data() { everyDisplay(); }
    void joinsInEveryDisplay() { // R-VIEW-007 C3: a tool takes what is in front, and the arrow of the joint is over the parts
        QFETCH(int, display);
        Joined app;
        app.view.setDisplay(render::Display(display));
        app.action("assembly-joint").trigger();
        app.click(app.ofPost());
        app.click(app.ofPlate());
        QVERIFY(app.panel.pick(MatePanel::Moving) && app.panel.pick(MatePanel::Still));
        QCOMPARE(app.panel.pick(MatePanel::Moving)->words, u"Post · straight edge"_s);
        QCOMPARE(app.panel.pick(MatePanel::Still)->words, u"Plate · straight edge"_s);
        QVERIFY(app.tried());
        savePicture(app.window, u"joint-%1"_s.arg(display));
        const auto image = app.view.offScreen().convertToFormat(QImage::Format_RGB32);
        const double ratio = double(image.width()) / app.view.width();
        const auto accent = viewColours(app.view.palette()).accent;
        int arrow = 0; // of the way that it slides, beside Plate
        for (int x = -15; x < 0; ++x)
            arrow += hasColour(image, app.seen({double(x), 0, 10}) * ratio, accent, 2);
        QVERIFY2(arrow > 10, qPrintable(QString::number(arrow)));
        app.press(Qt::Key_Escape);
        // The top of Plate, and not its underside that shows through it.
        app.action("assembly-joint").trigger();
        app.click(app.seen({20, 20, 10}));
        QVERIFY(app.panel.pick(MatePanel::Moving));
        QCOMPARE(app.panel.pick(MatePanel::Moving)->words, u"Plate · top face"_s);
        QVERIFY(app.panel.pick(MatePanel::Moving)->pick["name"_L1]["path"_L1].toString().endsWith(u"/end"_s));
    }

    void notWhileARebuildWaits() { // R-HIST-016 C3
        Joined app;
        app.action("assembly-joint").trigger();
        app.click(app.ofPost());
        app.click(app.ofPlate());
        QVERIFY(app.tried());
        QVERIFY(QTest::qWaitFor([&] { return !app.mode.keeping().isRunning(); }, 20000));
        const auto isReading = [&] { return app.mates.isTrying() || app.mode.keeping().isRunning(); };
        std::pair before(true, true), after(false, false);
        connect(&app.project, &Project::changed, &app.view, [&] { before = {app.mates.isTrying(), app.mode.keeping().isRunning()}; });
        connect(&app.project, &Project::bodiesChanged, &app.view, [&] { after = {app.mates.isTrying(), app.mode.keeping().isRunning()}; });
        QVERIFY(app.project.executeLater(R"({"schema":1,"id":"wait-1","type":"edit_extrude","args":{"feature":"extrude-1","distance":15}})"));
        QCOMPARE(before, std::pair(false, false));
        QVERIFY(app.project.rebuildWaits());
        QVERIFY(!QTest::qWaitFor(isReading, 300)); // nothing begins to read the shapes
        QVERIFY(app.project.rebuildWaits());
        app.project.requestRebuild();
        QVERIFY(rebuilt(app.project));
        QCOMPARE(after, std::pair(true, true));
        QVERIFY(app.tried());
        QVERIFY(app.mates.accept());
        COMPARE_POINT(app.shift(u"inst-2"_s), 100, 0, -5); // on the edge where it is now
    }

    void escapeAddsNothing() { // DLG-ASM-01 I2
        Joined app;
        app.action("assembly-joint").trigger();
        app.click(app.ofPost());
        app.click(app.ofPlate());
        QVERIFY(app.tried());
        app.press(Qt::Key_Escape);
        QVERIFY(!app.panel.isVisible());
        QCOMPARE(app.work.mates().mates.size(), 0);
        COMPARE_POINT(app.shift(u"inst-2"_s), 100, 0, 0);
        app.action("assembly-joint").trigger();
        QVERIFY(app.project.create(u"print3d"_s)); // another project takes the panel along
        QVERIFY(!app.panel.isVisible());
    }

    void asksForWhatSlides() { // R-ASM-004 TC-4
        Assembled app;
        for (int part = 3; part <= 4; ++part) {
            const auto n = QByteArray::number(part);
            app.run("create_part", R"({"name":"Ball"})");
            app.run("add_sketch", R"({"part":"part-)" + n + R"(","entities":[{"id":"arc-1","kind":"arc","center":[0,0],"radius":15,"startAngle":-1.5707963267948966,"endAngle":1.5707963267948966},)"
                                  R"({"id":"line-1","kind":"line","start":[0,15],"end":[0,-15]}],"constraints":[]})");
            const auto sketch = "sketch-" + QByteArray::number(part - 2); // blocks have none
            app.run("add_revolve", R"({"part":"part-)" + n + R"(","sketch":")" + sketch + R"(","regions":["arc-1+line-1"],"axis":"y"})");
        }
        QVERIFY(rebuilt(app.project));
        app.put(3, 0, 0);
        app.put(4, 100, 0);
        app.view.setCamera({{50, 0, 0}, 0, 90, 200, false});
        settleLayout();
        auto &panel = app.mode.mates().panel();
        app.action("assembly-joint").trigger();
        app.click(app.seen({102, 3, 14}));
        app.click(app.seen({2, 3, 14}));
        QVERIFY(panel.pick(MatePanel::Moving) && panel.pick(MatePanel::Still));
        QVERIFY(QTest::qWaitFor([&] { return !app.mode.mates().isTrying(); }));
        const auto said = app.field<QLabel>("mateProblem").text();
        QVERIFY2(said.contains(u"straight edge"_s) && said.contains(u"flat face"_s), qPrintable(said));
        QVERIFY(!app.mode.mates().accept());
        QCOMPARE(app.work.mates().mates.size(), 0);
        COMPARE_POINT(app.shift(u"inst-1"_s), 0, 0, 0);
    }

    void movesOnlyAsTheJointAllows() { // R-ASM-005 C2, C3, C8; SCR-ASM-01 I2
        Joined app;
        app.slider(R"(,"limits":{"travel":{"lowest":0,"highest":50}})");
        QCOMPARE(app.mate().freedoms.size(), 1);
        app.work.choose({u"inst-2"_s});
        const auto from = app.ofPost();
        app.drag(Qt::LeftButton, from, app.seen({140, 40, 20}));
        const auto moved = app.shift(u"inst-2"_s);
        QVERIFY(moved.x > 110 && moved.x < 150);
        COMPARE_POINT(moved, moved.x, 0, 0);
        app.drag(Qt::LeftButton, app.ofPost(), app.ofPost() + QPointF(600, 0));
        COMPARE_POINT(app.shift(u"inst-2"_s), 150, 0, 0);
        app.project.undo();
        COMPARE_POINT(app.shift(u"inst-2"_s), moved.x, 0, 0);
        app.project.redo();
        COMPARE_POINT(app.shift(u"inst-2"_s), 150, 0, 0);
    }

    void changesAJoint() { // DLG-ASM-01 E4, I1; R-ASM-005 C1, C5, C6
        Joined app;
        app.slider();
        app.run("add_parameter", R"({"name":"travel","formula":"-20 mm"})");
        app.joints().setCurrentRow(0);
        const std::unique_ptr<QMenu> menu(app.window.findChild<MateRows *>()->menu());
        menu->findChild<QAction *>(u"mate-edit"_s)->trigger();
        QTRY_VERIFY(app.panel.isVisible());
        app.type(false, u"-30"_s);
        app.type(true, u"-40"_s);
        QVERIFY(!app.mates.accept());
        QVERIFY(app.field<QLabel>("mateProblem").text().contains(u"above the highest"_s));
        app.type(true, u"travel"_s);
        QVERIFY(app.mates.accept());
        COMPARE_POINT(app.shift(u"inst-2"_s), 80, 0, 0); // at the nearest limit
        QCOMPARE(app.mate().freedoms[0].highest->formula, u"travel"_s);
        app.run("edit_parameter", R"({"parameter":"parameter-1","formula":"-25 mm"})");
        COMPARE_POINT(app.shift(u"inst-2"_s), 75, 0, 0);
        const auto &hint = app.field<QLabel>("hint");
        QVERIFY2(hint.text().contains(u"Post"_s), qPrintable(hint.text())); // says what a limit moved
    }

    void givesTheOthersTheSame() { // DLG-ASM-01 E5; R-ASM-005 C7
        Joined app;
        app.put(2, 100, 60);
        app.work.choose({u"inst-2"_s, u"inst-3"_s});
        app.action("assembly-joint").trigger();
        QVERIFY(app.panel.same().isVisibleTo(&app.panel));
        app.click(app.ofPost());
        app.click(app.ofPlate());
        QVERIFY(app.tried());
        app.panel.same().click();
        QCOMPARE(app.work.mates().mates.size(), 2);
        QCOMPARE(app.mate(1).type, u"slider"_s);
        QCOMPARE(app.mate(1).moving.instance, u"inst-3"_s);
        app.project.undo();
        QCOMPARE(app.work.mates().mates.size(), 0);
    }

    void saysWhatContradicts() { // DLG-ASM-01 E6, S3; R-ASM-004 C5
        Joined app;
        app.run("add_mate", R"({"type":"fastened","moving":{"place":"inst-2"},"still":{"place":"inst-1"}})");
        app.action("assembly-joint").trigger();
        app.click(app.ofPost());
        app.click(app.ofPlate());
        QVERIFY(app.tried());
        const auto said = app.field<QLabel>("mateProblem").text();
        QVERIFY2(said.contains(u"contradict"_s) && said.contains(u"Fixed"_s), qPrintable(said));
        COMPARE_POINT(app.shift(u"inst-2"_s), 100, 0, 0);
        QVERIFY(!app.mates.accept());
        emit app.panel.changeWanted();
        QCOMPARE(app.panel.type(), u"fastened"_s);
    }

    void fixesWhatTouches() { // R-ASM-006 C6, C7; SCR-ASM-01 E3
        Joined app;
        app.run("set_instance", R"({"instance":"inst-2","at":[1,0,0,0,1,0,0,0,1,40,0,0]})"); // side by side
        QVERIFY(QTest::qWaitFor([&] { return app.work.mates().mates.size() == 1; }));
        QVERIFY(app.mate().automatic);
        QCOMPARE(app.mate().type, u"fastened"_s);
        QVERIFY(app.joints().item(0)->text().contains(u"added automatically"_s));
        app.slider();
        QCOMPARE(app.work.mates().mates.size(), 1);
        QCOMPARE(app.mate().type, u"slider"_s);
        app.project.undo();
        QVERIFY(app.mate().automatic);
    }

    void keepsAnotherPartStill() { // R-ASM-004 C10
        Joined app;
        app.work.choose({u"inst-2"_s});
        auto &still = app.field<QCheckBox>("assembly-still");
        QVERIFY(!still.isChecked());
        still.click();
        QVERIFY(still.isChecked());
        app.slider();
        app.run("move_instances", R"({"instances":["inst-1"],"by":[1,0,0,0,1,0,0,0,1,10,50,0]})");
        COMPARE_POINT(app.shift(u"inst-2"_s), 100, 0, 0);
        COMPARE_POINT(app.shift(u"inst-1"_s), 10, 0, 0);
    }

    void offersWhatFits_data() { everyDisplay(); }
    void offersWhatFits() { // R-ASM-006 TC-2
        QFETCH(int, display);
        Dropping app;
        app.view.setDisplay(render::Display(display));
        app.drop();
        QCOMPARE(app.offers.count(), 4);
        QVERIFY2(app.hint().contains(u"1 of 5 holes fits"_s) && app.hint().contains(u"(1 of 4)"_s), qPrintable(app.hint()));
        QCOMPARE(app.work.mates().mates.size(), 0);
        QTest::keyClick(&app.view, Qt::Key_Tab);
        QCOMPARE(app.offers.current(), 1);
        QTest::keyClick(&app.view, Qt::Key_Return);
        QCOMPARE(app.work.mates().mates.size(), 1);
        QCOMPARE(app.work.mates().mates[0].type, u"fastened"_s);
        COMPARE_POINT(app.motor().shift, 40, 40, 6);
        QVERIFY(std::abs(std::abs(app.motor().turned({1, 0, 0}).y) - 1) < 1e-9); // a quarter turn
        app.project.undo();
        QCOMPARE(app.work.mates().mates.size(), 0);
    }

    void escapeLeavesItWhereItWasDropped() { // R-ASM-006 TC-2
        Dropping app;
        app.drop();
        QCOMPARE(app.offers.count(), 4);
        const auto stood = app.motor().shift;
        QTest::keyClick(&app.view, Qt::Key_Escape);
        QCOMPARE(app.offers.count(), 0);
        QVERIFY(rebuilt(app.project));
        QVERIFY(QTest::qWaitFor([&] { return !app.mode.keeping().isRunning(); }, 20000)); // it could have joined it by itself
        QCOMPARE(app.work.mates().mates.size(), 0);
        COMPARE_POINT(app.motor().shift, stood.x, stood.y, stood.z);
        app.project.undo(); // the drop and leaving it are one step
        QCOMPARE(app.work.list().places.size(), 1);
    }

    void makesAPartMove() { // R-ASM-006 TC-4
        Assembled app;
        app.frame.setWorkspace(WorkspaceFrame::Model);
        app.window.selection().set({Item{.body = "extrude-2", .kind = Kind::body, .number = 0}});
        auto &button = app.mode.makeItMove().button();
        QVERIFY(button.isVisible());
        button.click();
        QVERIFY(app.mode.isOpen());
        QVERIFY(app.mode.mates().panel().isVisible());
        QVERIFY(app.mode.mates().panel().pick(MatePanel::Moving));
        QCOMPARE(app.mode.mates().panel().pick(MatePanel::Moving)->words, u"Post"_s);
        QCOMPARE(app.work.list().places.size(), 2);
        COMPARE_POINT(app.shift(u"inst-1"_s), 0, 0, 0);
        COMPARE_POINT(app.shift(u"inst-2"_s), 0, 0, 0);
        app.project.undo(); // all of it is one step
        QCOMPARE(app.work.list().places.size(), 0);
    }

    void makesACircuitBoardMove_data() { // the plate, a component on it, and the part in the tree
        QTest::addColumn<QString>("chosen");
        QTest::newRow("plate") << u"board-1"_s;
        QTest::newRow("component") << u"board_component-1"_s;
        QTest::newRow("in the tree") << QString();
    }
    void makesACircuitBoardMove() { // R-ASM-006 TC-4 with a part that is drawn as a circuit
        QFETCH(QString, chosen);
        Assembled app;
        app.frame.setWorkspace(WorkspaceFrame::Model);
        app.run("add_layout", R"({"type":"milled","width":70,"height":50})");
        app.run("place_on_board", R"({"layout":"layout-1","library":"raspberry-pi-pico","x":0,"y":0})");
        QVERIFY(rebuilt(app.project));
        settleLayout();
        auto &makeItMove = app.mode.makeItMove();
        if (chosen.isEmpty()) {
            QVERIFY(makeItMove.start(u"part-3"_s));
        } else {
            app.window.selection().set({Item{.body = chosen.toStdString(), .kind = Kind::body, .number = 0}});
            QVERIFY(makeItMove.button().isVisible());
            makeItMove.button().click();
        }
        QVERIFY(app.mode.isOpen());
        const auto &pick = app.mode.mates().panel().pick(MatePanel::Moving);
        QVERIFY(pick);
        QCOMPARE(pick->words, u"Board"_s); // the whole of it moves, whichever of its bodies was chosen
        QCOMPARE(app.work.list().places.size(), 3);
    }

    void leavesTheClicksToMarkAsMachined() { // SCR-MACH-04, and back
        Joined app;
        auto &marks = *app.window.findChild<MachinedMode *>();
        app.action("assembly-joint").trigger();
        app.click(app.ofPost());
        QVERIFY(app.panel.pick(MatePanel::Moving));
        app.window.tools().start(u"mark_machined"_s);
        QCOMPARE(app.frame.workspace(), WorkspaceFrame::Model);
        QVERIFY(!app.panel.isVisible());
        QVERIFY(!app.mates.wantsEscape());
        QVERIFY(marks.panel().isVisible());
        app.view.setCamera({{20, 20, 10}, 0, 90, 200, false});
        settleLayout();
        app.click(app.seen({30, 30, 10})); // the top of Plate, beside Post
        QVERIFY(QTest::qWaitFor([&] { return marks.isSettled(); }, 20000));
        QCOMPARE(marks.panel().findChild<QTreeWidget *>()->topLevelItemCount(), 1);
        QVERIFY(!app.panel.pick(MatePanel::Still));

        app.frame.setWorkspace(WorkspaceFrame::Assembly);
        app.view.setCamera({{60, 10, 0}, 0, 60, 200, false});
        settleLayout();
        QVERIFY(!marks.panel().isVisible());
        QVERIFY(app.window.tools().active().isEmpty());
        app.action("assembly-joint").trigger();
        app.click(app.ofPost());
        app.click(app.ofPlate());
        QVERIFY(app.panel.pick(MatePanel::Moving) && app.panel.pick(MatePanel::Still));
        QVERIFY(app.tried());
        app.press(Qt::Key_Return);
        QCOMPARE(app.work.mates().mates.size(), 1);
    }

    void offersNoBreadboard() { // R-ELEC-003: it has no body, so it is no part to place or to join
        Assembled app;
        app.frame.setWorkspace(WorkspaceFrame::Model);
        app.run("add_layout", R"({"type":"breadboard-half"})");
        QVERIFY(rebuilt(app.project));
        settleLayout();
        auto &tree = *app.window.findChild<ModelTree *>();
        const std::unique_ptr<QMenu> menu(tree.rowMenu(u"layout-1"_s));
        QVERIFY(menu->findChild<QAction *>(u"openBoard"_s)); // the row is there
        QVERIFY(!menu->findChild<QAction *>(u"makeItMove"_s));
        QVERIFY(!app.mode.makeItMove().start(u"layout-1"_s));
        QCOMPARE(app.frame.workspace(), WorkspaceFrame::Model);
        app.frame.setWorkspace(WorkspaceFrame::Assembly);
        QCOMPARE(app.work.list().sources.size(), 2);
    }
};

QTEST_MAIN(AssemblyJointsTest)
#include "assembly_joints_test.moc"
