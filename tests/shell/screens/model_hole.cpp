// The tool Hole with one place clicked on the top of a plate (SCR-MODEL-08): the panel in the properties, before Enter. The
// mockup's state has the type Slot; "tapped" has the type Tapped, where the Thread field is.
#include "screen_states.h"

#include "hole_mode.h"
#include "hole_panel.h"
#include "left_behind.h"
#include "project.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

void openHole(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"cam slider"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Carriage"})");
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":80,"depth":50,"distance":8})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto direction = render::direction(render::StandardView::top);
    view.setCamera({{40, 25, 8}, direction.azimuth, direction.elevation, 90, false});
    QApplication::processEvents();
    window->tools().start(u"hole"_s); // as H does
    QApplication::processEvents();
    auto *hole = window->findChild<HoleMode *>();
    if (!hole)
        return;
    hole->panel().setKind(state == u"tapped" ? u"tapped"_s : u"slot"_s);
    const auto seen = view.camera().project({70, 40, 8}, {double(view.width()), double(view.height())}).at;
    QTest::mouseClick(&view, Qt::LeftButton, {}, QPoint(int(seen.x), int(seen.y)));
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-08"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"tapped"_s};
    screen.open = openHole;
    return screen;
}());

} // namespace
