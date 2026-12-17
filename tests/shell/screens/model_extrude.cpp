// The tool Extrude with two regions of a sketch picked (SCR-MODEL-05): the panel in the properties, before Enter.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "sketch_canvas.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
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

void openExtrude(Opened &opened, const QString &) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"cam slider"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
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
    screen.open = openExtrude;
    return screen;
}());

} // namespace
