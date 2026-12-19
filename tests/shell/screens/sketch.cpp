// The sketch in its window (SCR-SKETCH-01): empty, with shapes, with the face lost, being drawn in and being changed.
#include "screen_states.h"
#include "mark_toggle.h"

#include "left_behind.h"
#include "project.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QtTest>

#include <cmath>
#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

// A mouse over the view of a sketch, in the coordinates of the sketch.
struct Pointer {
    Viewport &view;
    SketchMode &mode;

    void to(const QPointF &at) const {
        QMouseEvent event(QEvent::MouseMove, at, view.mapToGlobal(at), Qt::NoButton, Qt::NoButton, {});
        QApplication::sendEvent(&view, &event);
    }
    QPointF move(double x, double y) const {
        const auto seen = view.camera().project(mode.sketch()->place.at({x, y}), {double(view.width()), double(view.height())}).at;
        to({seen.x, seen.y});
        return {seen.x, seen.y};
    }
    void click(double x, double y) const {
        const auto at = move(x, y);
        for (const auto type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) {
            QMouseEvent event(type, at, view.mapToGlobal(at), Qt::LeftButton, type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, {});
            QApplication::sendEvent(&view, &event);
        }
    }
};

// Projects the upper side of a motor that stands in the case, beside a drawn rectangle (R-SKT-026, R-SKT-027).
void projectIn(StartWindow &window, Project &project, const QString &state) {
    window.show();
    auto &mode = window.frame().sketchMode();
    const Pointer pointer{window.viewport(), mode};
    mode.useTool(u"rectangle"_s);
    pointer.click(10, 0);
    pointer.click(45, 25);
    mode.escape();
    mode.useTool(u"project"_s);
    if (state == u"projecting a face")
        return pointer.move(-25, -25), void();
    pointer.click(-25, -25);
    mode.escape();
    if (state == u"projecting lost")
        runCommand(project, "delete_part", R"({"part":"part-2"})");
    else
        pointer.click(-30, -10);
    pointer.to({5, 5});
}

// Clicks through a sketch: what is drawn there already, a rectangle in the middle of it, or an outline that crosses itself.
void drawIn(StartWindow &window, const QString &state) {
    window.show(); // in its size, which says where the places are
    auto &view = window.viewport();
    auto &mode = window.frame().sketchMode();
    const Pointer pointer{view, mode};
    const auto moveTo = [&](const QPointF &at) { pointer.to(at); };
    const auto move = [&](double x, double y) { return pointer.move(x, y); };
    const auto click = [&](double x, double y) { pointer.click(x, y); };
    if (state == u"drawing with a crossing") {
        mode.useTool(u"line"_s);
        for (const auto &[x, y] : {std::pair(-40.0, -20.0), {40.0, 25.0}, {42.0, -20.0}, {-45.0, 22.0}, {-40.0, -20.0}})
            click(x, y);
        return;
    }
    if (state.startsWith(u"changing")) {
        mode.useTool(u"spline"_s);
        for (const auto &[x, y] : {std::pair(-40.0, 10.0), {-20.0, 25.0}, {5.0, 12.0}, {30.0, 28.0}})
            click(x, y);
        window.findChild<QAction *>(u"finishSketch"_s)->trigger(); // Enter, also where the window is not the active one
    }
    mode.useTool(u"rectangle"_s);
    click(-55, -35);
    click(55, 35);
    if (state == u"changing a corner") { // with more than fits there
        mode.useTool(u"fillet"_s);
        click(55, -35);
        QTest::keyClick(&view, Qt::Key_9);
        QTest::keyClick(window.focusWidget(), Qt::Key_9);
        return;
    }
    if (state == u"changing by an offset") {
        mode.useTool(u"offset"_s);
        click(0, -35);
        move(5, -20);
        return;
    }
    if (state == u"changing by a trim") {
        mode.useTool(u"line"_s);
        click(20, -34);
        click(20, 34);
        mode.escape();
        QTest::keyPress(&view, Qt::Key_T);
        move(20, 0);
        return;
    }
    mode.useTool(u"ellipse"_s);
    click(30, 0);
    click(45, 0);
    click(30, 8);
    mode.useTool(u"slot"_s);
    click(-40, -20);
    click(-15, -20);
    click(-15, -15);
    if (state == u"drawing a rectangle") {
        mode.useTool(u"rectangle"_s);
        click(-40, 0);
        moveTo({370, 260}); // in pixels: a new size of the window does not move the pointer
        QTest::keyClick(&view, Qt::Key_2);
    } else { // a polygon that cannot be
        mode.useTool(u"polygon"_s);
        click(-30, 10);
        move(-20, 15);
        for (const auto key : {Qt::Key_Tab, Qt::Key_Tab, Qt::Key_2})
            QTest::keyClick(window.focusWidget(), key);
    }
}

// A window in which a sketch is open: an empty one on a face, one with shapes, or one whose face is gone.
void openSketch(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"pocket arcade"_s, {}, {}});
    runCommand(project, "create_part", R"({"name":"Case"})");
    runCommand(project, "add_extrude", R"({"part":"part-1","width":120,"depth":80,"distance":20})");
    const bool projecting = state.startsWith(u"projecting");
    if (projecting) {
        runCommand(project, "create_part", R"({"name":"Motor"})");
        runCommand(project, "add_extrude", R"({"part":"part-2","width":50,"depth":30,"distance":30})");
    } else {
        runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":40,"distance":40})");
    }
    const bool drawing = projecting || state.startsWith(u"drawing") || state.startsWith(u"changing");
    const QByteArray shapes = R"({"id":"line-1","kind":"line","start":[-60,-40],"end":[60,-40]},{"id":"line-2","kind":"line","start":[60,-40],"end":[60,40]},
        {"id":"line-3","kind":"line","start":[60,40],"end":[-60,40]},{"id":"line-4","kind":"line","start":[-60,40],"end":[-60,-40]},
        {"id":"circle-1","kind":"circle","center":[-35,16],"radius":8})";
    const bool lost = state == u"face lost", fromFar = state == u"small on screen";
    // Seen from far, the rules of the sides and the size of the circle give way (R-SKT-046).
    const QByteArray rules = fromFar ? QByteArray(R"({"id":"h1","type":"horizontal","refs":[{"entity":"line-1"}]},
        {"id":"v2","type":"vertical","refs":[{"entity":"line-2"}]},{"id":"h3","type":"horizontal","refs":[{"entity":"line-3"}]},
        {"id":"v4","type":"vertical","refs":[{"entity":"line-4"}]},{"id":"d1","type":"diameter","refs":[{"entity":"circle-1"}],"value":16})")
                                   : QByteArray();
    const QByteArray feature = lost ? "extrude-2" : "extrude-1";
    const bool made = runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + (state.isEmpty() || drawing ? QByteArray() : shapes) +
                                          R"(],"constraints":[)" + rules + R"(],"attachment":{"face":{"feature":")" + feature + R"(","path":")" + feature +
                                          R"(/region(line-1,line-2,line-3,line-4)/end"}}})");
    if (!made || (lost && !runCommand(project, "delete_feature", R"({"feature":"extrude-2"})")))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900); // the view fits the sketch to its size
    if (state == u"choosing a plane") { // the tool Sketch waits, with the plane buttons in the hint bar (E15)
        window->show();
        window->tools().start(u"sketch"_s);
        opened.window = std::move(window);
        return;
    }
    window->frame().sketchMode().open(u"sketch-1"_s);
    if (!QTest::qWaitFor([&] { return !window->viewport().isMoving(); }))
        return;
    if (fromFar) {
        auto camera = window->viewport().camera();
        camera.height *= 12; // the long sides about 100 px, the short ones and the circle less
        window->viewport().setCamera(camera);
        window->show(); // the count comes with the picture that leaves the marks out
        if (!QTest::qWaitFor([&] { return window->findChild<HiddenMarks *>()->count() > 0; }))
            return;
    }
    if (projecting)
        projectIn(*window, project, state);
    else if (drawing)
        drawIn(*window, state);
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-SKETCH-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"face lost"_s, u"with shapes"_s, u"small on screen"_s, u"choosing a plane"_s};
    screen.statePrefixes = QStringList{u"drawing"_s, u"changing"_s, u"projecting"_s};
    screen.pictureStates = QStringList{u"face lost"_s, u"with shapes"_s, u"drawing a rectangle"_s, u"drawing what cannot be"_s, u"drawing with a crossing"_s, u"changing a corner"_s, u"changing by an offset"_s, u"changing by a trim"_s, u"projecting a face"_s, u"projecting done"_s, u"projecting lost"_s};
    screen.open = openSketch;
    return screen;
}());

} // namespace
