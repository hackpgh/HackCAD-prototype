// The tool Extrude with two regions of a sketch picked (SCR-MODEL-05): the panel in the properties, before Enter. "socket" picks the
// top of a block that a pin stands in instead, with the pin as the part it holds (E7).
#include "screen_states.h"

#include "extrude_mode.h"
#include "extrude_panel.h"
#include "left_behind.h"
#include "project.h"
#include "sketch_canvas.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
#include <QComboBox>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

// Two rectangles of other sizes on the ground plane, 10 × 5 and 8 × 8, so that no card asks for matching ones.
const QByteArray TWO_RECTANGLES = R"({"part":"part-1","constraints":[],"entities":[
    {"id":"line-1","kind":"line","start":[0,0],"end":[10,0]},{"id":"line-2","kind":"line","start":[10,0],"end":[10,5]},
    {"id":"line-3","kind":"line","start":[10,5],"end":[0,5]},{"id":"line-4","kind":"line","start":[0,5],"end":[0,0]},
    {"id":"line-5","kind":"line","start":[20,0],"end":[28,0]},{"id":"line-6","kind":"line","start":[28,0],"end":[28,8]},
    {"id":"line-7","kind":"line","start":[28,8],"end":[20,8]},{"id":"line-8","kind":"line","start":[20,8],"end":[20,0]}]})";

/** Clicks a point of the view, as the mouse does. */
void clickAt(Viewport &view, const render::Vec3 &point) {
    const auto seen = view.camera().project(point, {double(view.width()), double(view.height())}).at;
    const QPointF at(seen.x, seen.y);
    QMouseEvent move(QEvent::MouseMove, at, view.mapToGlobal(at), Qt::NoButton, Qt::NoButton, {});
    QApplication::sendEvent(&view, &move);
    QMouseEvent press(QEvent::MouseButtonPress, at, view.mapToGlobal(at), Qt::LeftButton, Qt::LeftButton, {});
    QApplication::sendEvent(&view, &press);
    QMouseEvent release(QEvent::MouseButtonRelease, at, view.mapToGlobal(at), Qt::LeftButton, Qt::NoButton, {});
    QApplication::sendEvent(&view, &release);
    QApplication::processEvents();
}

/** E7: a block 40 x 20 x 10 with a pin of Ø8 in it, its top picked, Extrude on and the pin chosen as the part it holds. */
void openSocket(Opened &opened) {
    auto &project = *opened.project;
    runCommand(project, "create_part", R"({"name":"Block"})");
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})") ||
        !runCommand(project, "add_sketch",
                    R"({"part":"part-1","attachment":{"plane":"top","offset":4},"entities":[{"id":"circle-1","kind":"circle",)"
                    R"("center":[30,10],"radius":4}],"constraints":[]})") ||
        !runCommand(project, "add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":20})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto direction = render::direction(render::StandardView::top);
    view.setCamera({{20, 10, 5}, direction.azimuth, direction.elevation, 60, false});
    clickAt(view, {8, 10, 10});
    window->tools().start(u"extrude"_s);
    QApplication::processEvents();
    auto *mode = window->findChild<ExtrudeMode *>();
    if (!mode)
        return;
    if (auto *holds = mode->panel().findChild<QComboBox *>(u"SCR-MODEL-05.E7"_s))
        holds->setCurrentIndex(holds->findData(u"extrude-2"_s));
    QApplication::processEvents();
    QTest::qWait(200); // the ghost asked for by the panel
    opened.window = std::move(window);
}

void openExtrude(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"cam slider"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    if (state == u"socket") {
        openSocket(opened);
        return;
    }
    runCommand(project, "create_part", R"({"name":"End plate"})");
    if (!runCommand(project, "add_sketch", TWO_RECTANGLES))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto click = [&](double x, double y) {
        const auto seen = view.camera().project(readSketch(project, u"sketch-1"_s)->place.at({x, y}),
            {double(view.width()), double(view.height())}).at;
        const QPointF at(seen.x, seen.y);
        QMouseEvent move(QEvent::MouseMove, at, view.mapToGlobal(at), Qt::NoButton, Qt::NoButton, {});
        QApplication::sendEvent(&view, &move);
        QMouseEvent press(QEvent::MouseButtonPress, at, view.mapToGlobal(at), Qt::LeftButton, Qt::LeftButton, {});
        QApplication::sendEvent(&view, &press);
        QMouseEvent release(QEvent::MouseButtonRelease, at, view.mapToGlobal(at), Qt::LeftButton, Qt::NoButton, {});
        QApplication::sendEvent(&view, &release);
        QApplication::processEvents();
    };
    window->tools().start(u"extrude"_s); // as E does over the view
    QApplication::processEvents();
    click(5, 2.5);
    click(24, 4);
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-05"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"socket"_s};
    screen.open = openExtrude;
    return screen;
}());

} // namespace
