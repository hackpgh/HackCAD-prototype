// The tools that draw splines and change what is drawn: spline, fillet, offset, trim and mirror, with the pointer and the keys
// (R-SKT-012 to R-SKT-014, SCR-SKETCH-01).
#include "drawn_fixture.h"
#include "interface_scale.h"
#include "view_modes.h"

#include <QScopeGuard>

#include <algorithm>
#include <cmath>

namespace {

const QByteArray THREE_LINES = R"({"id":"line-1","kind":"line","start":[0,0],"end":[30,0]},
    {"id":"line-2","kind":"line","start":[10,-20],"end":[10,20]},{"id":"line-3","kind":"line","start":[50,-20],"end":[50,20]})";

// A window with a rectangle of 40 x 20 mm, whose corner is at (-20, 0).
struct WithRectangle : Drawn {
    WithRectangle() { have("rectangle", "[-20,0],[20,20]", "40,20"); }
};

// A test that holds a key while it uses the pointer.
void hold(Drawn &on, Qt::Key key) { QTest::keyPress(&on.view, key); }
void let(Drawn &on, Qt::Key key) { QTest::keyRelease(&on.view, key); }

QJsonObject byId(Drawn &on, const QString &id) { return entityOf(on.sketch().entities, id); }
double radius(const QJsonObject &round) { return round["radius"_L1].toDouble(); }

} // namespace

class ViewportEditTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aSplineThroughClicks();
    void aClosedSpline();
    void pointsOfASpline();
    void aFilletOnlyWhereItFits();
    void aFilletByTheMouse();
    void offsetByKeyAndByMouse();
    void offsetOfWhatIsSelected();
    void trimAndExtend();
    void trimCountsTheRules();
    void aDragTrimsManyPieces();
    void theTrimTool();
    void mirrorWhatIsSelected();
    void mirrorWithoutASelection();
    void movingTheViewKeepsTheStage();
    void toolsTakeTurns();
    void undoTakesAwayWhatIsWorkedOn();
    void reachGrowsWithTheScale();
    void nothingChangesFromTheSide();
};

VIEWPORT_INIT_TEST_CASE(ViewportEditTest)

// R-SKT-012.C1, SCR-SKETCH-01.I2
void ViewportEditTest::aSplineThroughClicks() {
    Drawn on;
    on.tool(u"spline"_s)->trigger();
    QCOMPARE(on.mode().tool(), u"spline"_s);
    QCOMPARE(on.hint(), u"Click where the spline starts"_s);
    on.pick(-40, 0);
    on.pick(-20, 20);
    on.pick(0, 0);
    QVERIFY(on.fields().isEmpty());
    QVERIFY(on.sketch().entities.isEmpty()); // not finished
    on.doubleClick(on.at(30, 10));
    auto splines = on.shapes(u"spline"_s);
    QCOMPARE(splines.size(), 1);
    QCOMPARE(splines[0]["points"_L1].toArray().size(), 4);
    QVERIFY(distanceTo(outlineOf(splines[0]), {-20, 20}) < 0.3);
    QVERIFY(!on.mode().drawing().isDrawing());
    QCOMPARE(on.mode().tool(), u"spline"_s); // ready for the next one
    on.project.undo();
    QVERIFY(on.sketch().entities.isEmpty());

    on.pick(-40, 0);
    on.pick(-10, 10);
    on.move(on.at(20, 30)); // where nobody clicked
    on.press(Qt::Key_Return);
    splines = on.shapes(u"spline"_s);
    QCOMPARE(splines.size(), 1);
    QCOMPARE(splines[0]["points"_L1].toArray().size(), 2);

    on.pick(-40, 40);
    on.pick(-10, 50);
    on.press(Qt::Key_Escape); // drops it
    QVERIFY(!on.mode().drawing().isDrawing());
    QCOMPARE(on.shapes(u"spline"_s).size(), 1);
    on.pick(-40, 40);
    on.press(Qt::Key_Return); // one point is no spline
    QVERIFY(!on.mode().drawing().isDrawing());
    QCOMPARE(on.shapes(u"spline"_s).size(), 1);
}

void ViewportEditTest::aClosedSpline() {
    Drawn on;
    on.tool(u"spline"_s)->trigger();
    on.pick(-20, 0);
    on.pick(20, 0);
    on.pick(20, 30);
    on.pick(-20, 30);
    on.click(on.at(-20, 0) + QPointF(3, 2));
    const auto splines = on.shapes(u"spline"_s);
    QCOMPARE(splines.size(), 1);
    QCOMPARE(splines[0]["points"_L1].toArray().first(), splines[0]["points"_L1].toArray().last());
    QCOMPARE(on.sketch().regions.size(), std::size_t(1));
    QVERIFY(!on.mode().drawing().isDrawing());
}

// R-SKT-012.C2, R-SKT-012.C4
void ViewportEditTest::pointsOfASpline() {
    Drawn on;
    on.have("spline", "[-30,0],[0,20],[30,0]", "");
    const auto points = [&] { return on.shapes(u"spline"_s)[0]["points"_L1].toArray(); };
    const auto line = outlineOf(on.shapes(u"spline"_s)[0]);
    const auto between = line[line.size() / 4];
    on.pick(between.x, between.y);
    QCOMPARE(on.mode().picks().selected().size(), 1);
    QVERIFY(on.hint().contains(u"Double-click"_s));
    on.doubleClick(on.at(between.x, between.y));
    QCOMPARE(points().size(), 4);
    on.project.undo();
    QCOMPARE(points().size(), 3);

    on.pick(0, 20);
    QVERIFY(on.mode().picks().selected().contains(points()[1].toString()));
    on.press(Qt::Key_Delete);
    QCOMPARE(points().size(), 2);
    on.pick(-30, 0);
    on.press(Qt::Key_Backspace); // a spline has two ends
    QCOMPARE(points().size(), 2);
    QCOMPARE(on.hint(), u"A spline needs at least two points"_s);

    on.pull(30, 0, 30, 10); // a point moves, and the curve with it
    QVERIFY(distanceTo(outlineOf(on.shapes(u"spline"_s)[0]), {30, 10}) < 0.3);
    const auto middle = outlineOf(on.shapes(u"spline"_s)[0]);
    const auto half = middle[middle.size() / 2];
    on.pull(half.x, half.y, half.x, half.y + 20); // and the whole of it
    QVERIFY(distanceTo(outlineOf(on.shapes(u"spline"_s)[0]), {half.x, half.y + 20}) < 0.3);
    QVERIFY(distanceTo(outlineOf(on.shapes(u"spline"_s)[0]), {30, 30}) < 0.3);

    on.have("line", "[-40,60],[40,60]", "null");
    on.pick(0, 60);
    on.press(Qt::Key_Delete); // which would otherwise do nothing and say nothing
    QCOMPARE(on.shapes(u"line"_s).size(), 1);
    QCOMPARE(on.hint(), u"Hold T and click what you want to remove"_s);
}

// R-SKT-012 TC-5
void ViewportEditTest::aFilletOnlyWhereItFits() {
    WithRectangle on;
    const auto before = on.sketch().entities;
    on.tool(u"fillet"_s)->trigger();
    QCOMPARE(on.hint(), u"Click a corner of two lines or arcs"_s);
    on.pick(0, 10); // no corner is there
    QCOMPARE(on.hint(), u"Point at a corner of two lines or arcs"_s);
    QVERIFY(on.fields().isEmpty());
    on.pick(20, 20);
    QCOMPARE(on.fields().size(), 1);
    on.move(on.at(15, 12));
    on.type(u"25"_s);
    QCOMPARE(on.reason(), u"Largest that fits: 20"_s);
    on.press(Qt::Key_Return);
    QCOMPARE(on.reason(), u"Largest that fits: 20"_s);
    QCOMPARE(on.sketch().entities, before);
    on.press(Qt::Key_Escape); // the size by the mouse again
    QVERIFY(on.reason().isEmpty());
    on.type(u"5"_s);
    on.press(Qt::Key_Return);
    const auto arcs = on.shapes(u"arc"_s);
    QCOMPARE(arcs.size(), 1);
    QVERIFY(std::abs(radius(arcs[0]) - 5) < 1e-9);
    QCOMPARE(on.rules().count(u"tangent"_s), 2);
    QCOMPARE(on.rules().count(u"radius"_s), 1);
    QCOMPARE(on.shapes(u"point"_s, true).size(), 1); // the corner
    QVERIFY(on.fields().isEmpty());
    QCOMPARE(on.mode().tool(), u"fillet"_s);
    on.project.undo();
    QCOMPARE(on.sketch().entities, before);
}

void ViewportEditTest::aFilletByTheMouse() {
    WithRectangle on;
    on.tool(u"fillet"_s)->trigger();
    on.pick(20, 20);
    on.pick(20, 20); // the same click again makes nothing
    QVERIFY(on.shapes(u"arc"_s).isEmpty());
    on.move(on.at(14, 20));
    QCOMPARE(on.fields()[0]->text(), u"6"_s); // a round number
    on.pick(14, 20);
    QCOMPARE(on.shapes(u"arc"_s).size(), 1);
    QVERIFY(std::abs(radius(on.shapes(u"arc"_s)[0]) - 6) < 1e-9);
    on.pick(-20, 20);
    on.pick(-20, -40); // farther than any radius that fits
    QCOMPARE(on.shapes(u"arc"_s).size(), 2);
    QVERIFY(std::abs(radius(on.shapes(u"arc"_s)[1]) - 20) < 0.1);
    QCOMPARE(on.sketch().regions.size(), std::size_t(1));
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
}

// R-SKT-013.C1, R-SKT-013.C4, SCR-SHELL-06.I4
void ViewportEditTest::offsetByKeyAndByMouse() {
    WithRectangle on;
    on.press(Qt::Key_O);
    QCOMPARE(on.mode().tool(), u"offset"_s);
    QVERIFY(!on.view.camera().perspective); // the key is not for the projection now
    QCOMPARE(on.hint(), u"Click a line, an arc or a circle to copy at a distance"_s);
    on.pick(0, 20);
    QCOMPARE(on.fields().size(), 1);
    on.move(on.at(0, 25.1));
    QCOMPARE(on.fields()[0]->text(), u"5"_s);
    on.move(on.at(0, 17));
    QCOMPARE(on.fields()[0]->text(), QLocale().toString(-3));
    on.type(u"-12"_s);
    QVERIFY2(on.reason().startsWith(u"Largest that fits: "_s), qPrintable(on.reason()));
    on.press(Qt::Key_Return);
    QCOMPARE(on.shapes(u"line"_s).size(), 4);
    on.press(Qt::Key_Escape);
    on.type(u"3"_s);
    on.press(Qt::Key_Return);
    QCOMPARE(on.shapes(u"line"_s).size(), 8);
    QCOMPARE(on.rules().count(u"offset"_s), 1);
    double distant = 0;
    for (const auto &line : on.shapes(u"line"_s))
        distant = std::max(distant, point(line["end"_L1]).y);
    QVERIFY(std::abs(distant - 23) < 1e-6);
    QCOMPARE(on.mode().tool(), u"offset"_s);
    on.project.undo();
    QCOMPARE(on.shapes(u"line"_s).size(), 4);

    on.pick(0, 20);
    on.pick(0, 24);
    QCOMPARE(on.shapes(u"line"_s).size(), 8);
    on.press(Qt::Key_Return); // nothing has begun, so the tool ends
    QVERIFY(on.mode().tool().isEmpty());
    on.mode().finish();
    const bool was = on.view.camera().perspective;
    on.press(Qt::Key_O);
    QCOMPARE(on.view.camera().perspective, !was);
}

void ViewportEditTest::offsetOfWhatIsSelected() {
    Drawn on;
    on.have("line", "[-30,0],[10,0]", "null");
    on.have("line", "[10,0],[10,30]", "null");
    on.pick(-20, 0);
    on.pick(10, 20, Qt::ShiftModifier);
    on.press(Qt::Key_O);
    on.move(on.at(-20, 6));
    QCOMPARE(on.fields()[0]->text(), u"6"_s);
    on.pick(-20, 6);
    QCOMPARE(on.shapes(u"line"_s).size(), 4);
    QVERIFY(std::abs(point(on.shapes(u"line"_s)[2]["start"_L1]).y - 6) < 1e-6 || std::abs(point(on.shapes(u"line"_s)[3]["start"_L1]).y - 6) < 1e-6);
    on.press(Qt::Key_Escape);

    on.have("ellipse", "[-40,40],[-30,40],[-40,45]", "null,null");
    on.pick(-30, 40);
    on.press(Qt::Key_O); // says why, and waits for something else
    QCOMPARE(on.hint(), u"Ellipses and splines can't be offset yet; take lines, arcs and circles"_s);
    QVERIFY(on.fields().isEmpty());
    QCOMPARE(on.mode().tool(), u"offset"_s);
}

// R-SKT-013 TC-4
void ViewportEditTest::trimAndExtend() {
    Drawn on;
    on.openWith(THREE_LINES);
    hold(on, Qt::Key_T);
    QCOMPARE(on.mode().tool(), u"trim"_s);
    QVERIFY(on.tool(u"trim"_s)->isChecked());
    on.pull(20, 8, 20, -8);
    QVERIFY(apart(point(byId(on, u"line-1"_s)["end"_L1]), {10, 0}) < 1e-6);
    QVERIFY(apart(point(byId(on, u"line-1"_s)["start"_L1]), {0, 0}) < 1e-6);
    let(on, Qt::Key_T);
    QVERIFY(on.mode().tool().isEmpty());
    on.project.undo();
    QVERIFY(apart(point(byId(on, u"line-1"_s)["end"_L1]), {30, 0}) < 1e-6);

    hold(on, Qt::Key_T);
    on.pick(29, 0, Qt::ShiftModifier);
    let(on, Qt::Key_T);
    QVERIFY(apart(point(byId(on, u"line-1"_s)["end"_L1]), {50, 0}) < 1e-6);
    QCOMPARE(on.sketch().entities.size(), 3);
}

// R-SKT-013 TC-5
void ViewportEditTest::trimCountsTheRules() {
    Drawn on;
    on.openWith(THREE_LINES + R"(,{"id":"line-4","kind":"line","start":[0,50],"end":[30,50]},{"id":"point-5","kind":"point","position":[15,0]})",
                R"({"id":"c-1","type":"horizontal","refs":[{"entity":"line-1"}]},
                   {"id":"c-2","type":"equal","refs":[{"entity":"line-1"},{"entity":"line-4"}]},
                   {"id":"c-3","type":"midpoint","refs":[{"entity":"point-5"},{"entity":"line-1"}]})");
    hold(on, Qt::Key_T);
    on.pick(22, 0);
    let(on, Qt::Key_T);
    QVERIFY(apart(point(byId(on, u"line-1"_s)["end"_L1]), {10, 0}) < 1e-6);
    QCOMPARE(on.rules().count(u"horizontal"_s), 1);
    QCOMPARE(on.rules().count(u"equal"_s) + on.rules().count(u"midpoint"_s), 0);
    QCOMPARE(on.hint(), u"2 rules no longer applied and were removed"_s);
    on.settings.setGuided(false); // everybody has to know
    QCOMPARE(on.hint(), u"2 rules no longer applied and were removed"_s);
    on.project.undo();
    QCOMPARE(on.rules().size(), 3);
}

void ViewportEditTest::aDragTrimsManyPieces() {
    Drawn on;
    on.openWith(THREE_LINES + R"(,{"id":"line-4","kind":"line","start":[0,10],"end":[30,10]},{"id":"line-5","kind":"line","start":[0,16],"end":[30,16]})");
    const auto before = on.sketch().entities;
    hold(on, Qt::Key_T);
    on.pull(20, 25, 20, -8);
    let(on, Qt::Key_T);
    for (const auto *id : {"line-1", "line-4", "line-5"})
        QVERIFY2(std::abs(point(byId(on, QLatin1String(id))["end"_L1]).x - 10) < 1e-6, id);
    on.project.undo(); // one drag is one step
    QCOMPARE(on.sketch().entities, before);

    // One big step of the mouse crosses them too, and Esc in the middle puts all of it back.
    hold(on, Qt::Key_T);
    on.mouse(QEvent::MouseButtonPress, on.at(20, 25), Qt::LeftButton, Qt::LeftButton);
    on.mouse(QEvent::MouseMove, on.at(20, -8), Qt::NoButton, Qt::LeftButton);
    QVERIFY(std::abs(point(byId(on, u"line-4"_s)["end"_L1]).x - 10) < 1e-6);
    on.press(Qt::Key_Escape);
    QCOMPARE(on.sketch().entities, before);
    on.mouse(QEvent::MouseMove, on.at(20, 25), Qt::NoButton, Qt::LeftButton);
    on.mouse(QEvent::MouseButtonRelease, on.at(20, 25), Qt::LeftButton, Qt::NoButton);
    QCOMPARE(on.sketch().entities, before);
    let(on, Qt::Key_T);
    QVERIFY(on.mode().tool().isEmpty());
}

void ViewportEditTest::theTrimTool() {
    Drawn on;
    on.openWith(THREE_LINES);
    on.tool(u"trim"_s)->trigger();
    QCOMPARE(on.mode().tool(), u"trim"_s);
    QVERIFY(on.hint().contains(u"Shift"_s));
    on.pick(40, 40); // nothing is there
    QCOMPARE(on.hint(), u"Point at the piece to remove"_s);
    on.pick(50, 10); // nothing crosses it, so all of it goes
    QVERIFY(byId(on, u"line-3"_s).isEmpty());
    on.pick(29, 0, Qt::ShiftModifier);
    QCOMPARE(on.hint(), u"Nothing lies ahead of this end"_s);
    hold(on, Qt::Key_T); // is on already
    let(on, Qt::Key_T);
    QCOMPARE(on.mode().tool(), u"trim"_s);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());

    // T does not disturb a tool that has not begun, and nothing at all in the middle of a shape.
    on.press(Qt::Key_L);
    hold(on, Qt::Key_T);
    QCOMPARE(on.mode().tool(), u"trim"_s);
    let(on, Qt::Key_T);
    QCOMPARE(on.mode().tool(), u"line"_s);
    on.pick(-40, 40);
    hold(on, Qt::Key_T);
    QCOMPARE(on.mode().tool(), u"line"_s);
    let(on, Qt::Key_T);
    QVERIFY(on.mode().drawing().isDrawing());
}

// R-SKT-014 TC-1
void ViewportEditTest::mirrorWhatIsSelected() {
    Drawn on;
    on.openWith(R"({"id":"line-1","kind":"line","start":[0,-20],"end":[0,40],"construction":true},{"id":"circle-2","kind":"circle","center":[15,10],"radius":5})");
    on.pick(20, 10);
    on.tool(u"mirror"_s)->trigger();
    QCOMPARE(on.hint(), u"Click the line to mirror across"_s);
    on.pick(40, 40);
    QCOMPARE(on.hint(), u"Click the line to mirror across"_s);
    on.pick(0, 30);
    const auto circles = on.shapes(u"circle"_s);
    QCOMPARE(circles.size(), 2);
    QVERIFY(apart(point(circles[1]["center"_L1]), {-15, 10}) < 1e-6);
    QCOMPARE(on.rules().count(u"symmetric"_s), 1);
    on.project.undo();
    QCOMPARE(on.shapes(u"circle"_s).size(), 1);
}

void ViewportEditTest::mirrorWithoutASelection() {
    Drawn on;
    on.openWith(R"({"id":"line-1","kind":"line","start":[0,-20],"end":[0,40]},{"id":"circle-2","kind":"circle","center":[15,10],"radius":5},
                   {"id":"circle-3","kind":"circle","center":[35,10],"radius":5})");
    on.tool(u"mirror"_s)->trigger();
    QCOMPARE(on.hint(), u"Click what to mirror, then press Enter"_s);
    on.press(Qt::Key_Return); // there is nothing to mirror yet
    QCOMPARE(on.mode().tool(), u"mirror"_s);
    QCOMPARE(on.hint(), u"Select what to mirror first"_s);
    on.pick(20, 10);
    on.pick(40, 10);
    on.pick(20, 10); // not that one
    on.press(Qt::Key_Return);
    QVERIFY(on.mode().sketch());
    on.pick(0, 30);
    QCOMPARE(on.shapes(u"circle"_s).size(), 3);
    QVERIFY(apart(point(on.shapes(u"circle"_s)[2]["center"_L1]), {-35, 10}) < 1e-6);
    QCOMPARE(on.mode().tool(), u"mirror"_s);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
}

// SCR-SKETCH-01.I11: the view turns, pans and zooms in the middle of a change, and the change goes on.
void ViewportEditTest::movingTheViewKeepsTheStage() {
    WithRectangle on;
    on.press(Qt::Key_O);
    on.pick(0, 20);
    on.wheel(on.at(0, 0), 1);
    on.fingers(on.at(0, 0), {20, 10});
    on.drag(Qt::MiddleButton, {300, 300}, {340, 320});
    on.view.modes().set(ViewMode::Pan);
    on.drag(Qt::LeftButton, {300, 300}, {320, 340});
    on.view.modes().set(ViewMode::Orbit);
    on.drag(Qt::LeftButton, {300, 300}, {360, 350});
    on.view.modes().set(ViewMode::Select);
    QCOMPARE(on.mode().tool(), u"offset"_s);
    QCOMPARE(on.fields().size(), 1);
    auto camera = on.view.camera();
    camera.tilt = 20;
    camera.perspective = true;
    on.view.setCamera(camera);
    on.pick(0, 24);
    QCOMPARE(on.shapes(u"line"_s).size(), 8);
    QCOMPARE(on.rules().count(u"offset"_s), 1);
    on.view.modes().set(ViewMode::Pan); // and while the trim tool is on, a drag in this mode moves the view
    on.tool(u"trim"_s)->trigger(); // a tool switches the mode off
    QCOMPARE(on.view.modes().mode(), ViewMode::Select);
    on.view.modes().set(ViewMode::Orbit);
    on.pull(0, 30, 0, -10);
    QCOMPARE(on.shapes(u"line"_s).size(), 8);
}

// One tool ends another, and the fields of one are not left for the other.
void ViewportEditTest::toolsTakeTurns() {
    WithRectangle on;
    on.press(Qt::Key_O);
    on.pick(0, 20);
    QCOMPARE(on.fields().size(), 1);
    on.press(Qt::Key_C);
    QCOMPARE(on.mode().tool(), u"circle"_s);
    QVERIFY(on.fields().isEmpty());
    QVERIFY(!on.tool(u"offset"_s)->isChecked());
    on.pick(60, 0);
    on.move(on.at(65, 0));
    QCOMPARE(on.fields()[0]->text(), u"10"_s);
    on.press(Qt::Key_T); // not in the middle of a shape, and it says so
    QCOMPARE(on.mode().tool(), u"circle"_s);
    QVERIFY(on.mode().hint().contains(u"hold T"_s));
    on.tool(u"fillet"_s)->trigger();
    QCOMPARE(on.mode().tool(), u"fillet"_s);
    QVERIFY(on.fields().isEmpty());
    on.pick(20, 20);
    on.move(on.at(16, 20));
    QCOMPARE(on.fields()[0]->text(), u"4"_s);
    on.press(Qt::Key_Escape);
    QVERIFY(on.fields().isEmpty());
    QCOMPARE(on.mode().tool(), u"fillet"_s);
    on.tool(u"fillet"_s)->trigger(); // again is off
    QVERIFY(on.mode().tool().isEmpty());
    QCOMPARE(on.sketch().entities.size(), 4);
    on.pick(0, 20); // picking works again
    QCOMPARE(on.mode().picks().selected().size(), 1);
}

void ViewportEditTest::undoTakesAwayWhatIsWorkedOn() {
    WithRectangle on;
    on.press(Qt::Key_O);
    on.pick(0, 20);
    on.project.undo(); // the rectangle
    QVERIFY(on.sketch().entities.isEmpty());
    QVERIFY(on.fields().isEmpty());
    QCOMPARE(on.mode().tool(), u"offset"_s);
    on.project.redo();
    on.tool(u"fillet"_s)->trigger();
    on.pick(20, 20);
    QCOMPARE(on.fields().size(), 1);
    on.project.undo();
    QVERIFY(on.fields().isEmpty());
    on.project.undo(); // the sketch
    QVERIFY(!on.mode().sketch());
    QVERIFY(on.mode().tool().isEmpty());
}

void ViewportEditTest::reachGrowsWithTheScale() {
    for (const int percent : {100, 200}) {
        WithRectangle on;
        setInterfaceScale(percent);
        const auto back = qScopeGuard([] { setInterfaceScale(100); });
        on.straight();
        on.tool(u"fillet"_s)->trigger();
        on.click(on.at(20, 20) + QPointF(8, 8)); // 11 pixels away
        QCOMPARE(on.fields().size(), percent == 200 ? 1 : 0);
    }
}

void ViewportEditTest::nothingChangesFromTheSide() {
    WithRectangle on;
    const auto before = on.sketch().entities;
    for (const auto *name : {"fillet", "offset", "trim", "mirror"}) {
        on.tool(QLatin1String(name))->trigger();
        on.view.setCamera({{0, 0, 0}, 0, 0, 200, false});
        on.click(on.view.rect().center() + QPointF(20, 5));
        QCOMPARE(on.hint(), u"The sketch is seen from the side. Turn the view to draw in it"_s);
        QCOMPARE(on.sketch().entities, before);
        on.drag(Qt::LeftButton, on.view.rect().center() + QPointF(20, 25), on.view.rect().center() + QPointF(20, -25));
        QCOMPARE(on.sketch().entities, before);
    }
}

QTEST_MAIN(ViewportEditTest)
#include "viewport_edit_test.moc"
