// Who gets the pointer and the keys first in the 3D view while a sketch is open: the tools that change, then those that draw, then
// picking, and the camera below them all (A-UI-1). The order itself is in src/shell/view_layer.h; view_layer_test has its rules.
#include "drawn_fixture.h"
#include "view_modes.h"

#include <QFocusEvent>

#include <cmath>

namespace {

const QByteArray TWO_LINES = R"({"id":"line-1","kind":"line","start":[-40,0],"end":[40,0]},
    {"id":"line-2","kind":"line","start":[0,-20],"end":[0,20]})";

struct WithLines : Drawn {
    WithLines() { openWith(TWO_LINES); }
    QJsonObject line(const char *id) { return entityOf(sketch().entities, QLatin1StringView(id)); }
    bool hasBegun() {
        return mode().drawing().isDrawing() || mode().edits().hasBegun() || mode().findChild<SketchHelpers *>()->measuring.hasBegun();
    }
    void hold(Qt::Key key) { QTest::keyPress(&view, key); }
    void let(Qt::Key key) { QTest::keyRelease(&view, key); }
    void down(const QPointF &at, Qt::MouseButton button, Qt::MouseButtons all) { mouse(QEvent::MouseButtonPress, at, button, all); }
    void pullTo(const QPointF &at, Qt::MouseButtons all) { mouse(QEvent::MouseMove, at, Qt::NoButton, all); }
    void up(const QPointF &at, Qt::MouseButton button, Qt::MouseButtons left) { mouse(QEvent::MouseButtonRelease, at, button, left); }
};

bool isSame(const render::Camera &a, const render::Camera &b) {
    return length(a.centre - b.centre) < 1e-9 && a.azimuth == b.azimuth && a.elevation == b.elevation && a.height == b.height;
}

} // namespace

class ViewportOrderTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void changingComesBeforeDrawing();
    void changingComesBeforePicking();
    void drawingComesBeforePicking();
    void measuringComesBeforePicking();
    void aMarkComesBeforePicking();
    void theCameraGetsTheRest_data();
    void theCameraGetsTheRest();
    void anotherButtonLeavesAPressAlone();
    void aPressThatIsDroppedGoesToNobodyElse();
    void leavingTheViewLetsAKeyGo();
    void escapeGoesOneStepAtATime();
};

VIEWPORT_INIT_TEST_CASE(ViewportOrderTest)

void ViewportOrderTest::changingComesBeforeDrawing() {
    WithLines on;
    on.tool(u"rectangle"_s)->trigger();
    on.hold(Qt::Key_T);
    QCOMPARE(on.mode().tool(), u"trim"_s);
    on.pick(20, 0); // a click that the rectangle would begin with
    QCOMPARE(on.line("line-1")["end"_L1].toArray()[0].toDouble(), 0.0);
    QVERIFY(!on.mode().drawing().isDrawing());
    on.let(Qt::Key_T);
    QCOMPARE(on.mode().tool(), u"rectangle"_s);
    on.pick(10, 5);
    QVERIFY(on.mode().drawing().isDrawing());
}

void ViewportOrderTest::changingComesBeforePicking() {
    WithLines on;
    on.pick(0, 10);
    QCOMPARE(on.mode().picks().selected(), QSet<QString>{u"line-2"_s});
    on.hold(Qt::Key_T);
    on.pick(20, 0);
    on.let(Qt::Key_T);
    QCOMPARE(on.line("line-1")["end"_L1].toArray()[0].toDouble(), 0.0);
    QCOMPARE(on.mode().picks().selected(), QSet<QString>{u"line-2"_s}); // the click was for trimming
}

void ViewportOrderTest::drawingComesBeforePicking() {
    WithLines on;
    on.tool(u"circle"_s)->trigger();
    on.pick(20, 0); // on a line
    QVERIFY(on.mode().drawing().isDrawing());
    QVERIFY(on.mode().picks().selected().isEmpty());
    on.press(Qt::Key_Escape);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
    on.pick(20, 0);
    QCOMPARE(on.mode().picks().selected(), QSet<QString>{u"line-1"_s});
}

void ViewportOrderTest::measuringComesBeforePicking() {
    WithLines on;
    on.press(Qt::Key_D);
    QCOMPARE(on.mode().tool(), u"dimension"_s);
    on.pick(20, 0); // on a line
    QVERIFY(on.mode().findChild<SketchHelpers *>()->measuring.hasBegun());
    QVERIFY(on.mode().picks().selected().isEmpty());
    on.press(Qt::Key_Escape);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
    on.pick(20, 0);
    QCOMPARE(on.mode().picks().selected(), QSet<QString>{u"line-1"_s});
}

// A mark lies on the shape that it is for: a click on it is for the rule, except while a tool draws.
void ViewportOrderTest::aMarkComesBeforePicking() {
    WithLines on;
    QVERIFY(runCommand(on.project, "add_rule", R"({"feature":"sketch-2","type":"horizontal","items":[{"entity":"line-1"}]})"));
    on.view.offScreen(); // which places the marks
    const auto marks = on.mode().marks().marks();
    QCOMPARE(marks.size(), std::size_t(1));
    const auto at = marks.front().box.center();
    on.click(at);
    QCOMPARE(on.mode().rules().chosen(), marks.front().rule);
    QVERIFY(on.mode().picks().selected().isEmpty());
    on.tool(u"circle"_s)->trigger();
    on.click(at);
    QVERIFY(on.mode().drawing().isDrawing());
}

void ViewportOrderTest::theCameraGetsTheRest_data() {
    QTest::addColumn<QString>("tool");
    QTest::addColumn<bool>("held");
    QTest::newRow("no tool") << QString() << false;
    QTest::newRow("a tool that draws") << u"circle"_s << false;
    QTest::newRow("a tool that changes") << u"fillet"_s << false;
    QTest::newRow("the tool that measures") << u"dimension"_s << false;
    QTest::newRow("T held") << QString() << true;
}

// The middle button, the wheel, two fingers, a pinch, Alt, the buttons Pan and Orbit and the view cube, on a line of the sketch.
void ViewportOrderTest::theCameraGetsTheRest() {
    QFETCH(const QString, tool);
    QFETCH(const bool, held);
    WithLines on;
    if (!tool.isEmpty())
        on.tool(tool)->trigger();
    if (held)
        on.hold(Qt::Key_T);
    const auto before = on.mode().tool();
    const auto shapes = on.sketch().entities;
    const auto from = on.at(20, 0), to = from + QPointF(40, 30);
    const auto moves = [&](const char *what, const auto &doing) {
        on.straight();
        const auto was = on.view.camera();
        doing();
        QVERIFY2(!isSame(was, on.view.camera()), what);
        QVERIFY2(on.sketch().entities == shapes, what);
        QVERIFY2(!on.hasBegun(), what);
        QVERIFY2(on.mode().picks().selected().isEmpty(), what);
        QVERIFY2(on.mode().tool() == before, what);
    };
    moves("the middle button", [&] { on.drag(Qt::MiddleButton, from, to); });
    moves("Alt", [&] { on.drag(Qt::LeftButton, from, to, Qt::AltModifier); });
    moves("the wheel", [&] { on.wheel(from, 1); });
    moves("two fingers", [&] { on.fingers(from, {30, 20}); });
    moves("a pinch", [&] { on.pinch(from, 0.2); });
    for (const auto mode : {ViewMode::Pan, ViewMode::Orbit}) {
        on.view.modes().set(mode);
        moves("a mode", [&] { on.drag(Qt::LeftButton, from, to); });
        on.view.modes().set(ViewMode::Select);
    }
    const auto cube = QPointF(on.view.corner().pos()) + QPointF(on.view.corner().width() / 2.0, on.view.corner().width() / 2.0);
    QVERIFY(on.view.isOnCorner(cube));
    on.click(cube);
    QVERIFY(!on.hasBegun());
    QCOMPARE(on.mode().tool(), before);
}

void ViewportOrderTest::anotherButtonLeavesAPressAlone() {
    WithLines on;
    const auto from = on.at(0, 20), to = on.at(0, 35);
    on.move(from);
    on.down(from, Qt::LeftButton, Qt::LeftButton);
    on.pullTo(on.at(0, 25), Qt::LeftButton);
    const auto was = on.view.camera();
    on.down(on.at(0, 25), Qt::MiddleButton, Qt::LeftButton | Qt::MiddleButton);
    on.pullTo(on.at(0, 30), Qt::LeftButton | Qt::MiddleButton);
    on.up(on.at(0, 30), Qt::MiddleButton, Qt::LeftButton);
    on.pullTo(to, Qt::LeftButton);
    QVERIFY(isSame(was, on.view.camera()));
    on.up(to, Qt::LeftButton, Qt::NoButton);
    QVERIFY(std::abs(on.line("line-2")["end"_L1].toArray()[1].toDouble() - 35) < 0.5);
    on.move(on.at(0, 50)); // the button is up
    QVERIFY(std::abs(on.line("line-2")["end"_L1].toArray()[1].toDouble() - 35) < 0.5);
}

// After Esc, or after another tool, the button that is still down does nothing more: no box, no selection and no other shape.
void ViewportOrderTest::aPressThatIsDroppedGoesToNobodyElse() {
    WithLines on;
    const auto shapes = on.sketch().entities;
    on.move(on.at(0, 20));
    on.down(on.at(0, 20), Qt::LeftButton, Qt::LeftButton);
    on.pullTo(on.at(0, 30), Qt::LeftButton);
    QVERIFY(on.sketch().entities != shapes);
    on.press(Qt::Key_Escape);
    QCOMPARE(on.sketch().entities, shapes);
    on.pullTo(on.at(0, 35), Qt::LeftButton);
    on.up(on.at(0, 35), Qt::LeftButton, Qt::NoButton);
    QCOMPARE(on.sketch().entities, shapes);
    QVERIFY(on.mode().picks().selected().isEmpty());
    QVERIFY(on.mode().sketch());

    on.tool(u"line"_s)->trigger();
    on.down(on.at(20, 20), Qt::LeftButton, Qt::LeftButton);
    on.press(Qt::Key_C);
    QCOMPARE(on.mode().tool(), u"circle"_s);
    on.pullTo(on.at(30, 30), Qt::LeftButton);
    on.up(on.at(30, 30), Qt::LeftButton, Qt::NoButton);
    QVERIFY(!on.mode().drawing().isDrawing());
    QCOMPARE(on.sketch().entities, shapes);
}

void ViewportOrderTest::leavingTheViewLetsAKeyGo() {
    for (const auto way : {QEvent::FocusOut, QEvent::WindowDeactivate}) {
        WithLines on;
        on.hold(Qt::Key_T);
        QCOMPARE(on.mode().tool(), u"trim"_s);
        if (way == QEvent::FocusOut) {
            QFocusEvent event(way, Qt::OtherFocusReason);
            QApplication::sendEvent(&on.view, &event);
        } else {
            QEvent event(way);
            QApplication::sendEvent(&on.view, &event);
        }
        QVERIFY(on.mode().tool().isEmpty());
    }
}

// A mode of the view, the shape, the tool, the selection, and the sketch at last (SCR-SKETCH-01.I2).
void ViewportOrderTest::escapeGoesOneStepAtATime() {
    WithLines on;
    on.tool(u"circle"_s)->trigger();
    on.pick(20, 10);
    on.view.modes().set(ViewMode::Pan);
    on.press(Qt::Key_Escape);
    QCOMPARE(on.view.modes().mode(), ViewMode::Select);
    QVERIFY(on.mode().drawing().isDrawing());
    on.press(Qt::Key_Escape);
    QVERIFY(!on.mode().drawing().isDrawing());
    QCOMPARE(on.mode().tool(), u"circle"_s);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
    on.pick(20, 0);
    QCOMPARE(on.mode().picks().selected().size(), 1);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().picks().selected().isEmpty());
    QVERIFY(on.mode().sketch());
    on.press(Qt::Key_Escape);
    QVERIFY(!on.mode().sketch());
}

QTEST_MAIN(ViewportOrderTest)
#include "viewport_order_test.moc"
