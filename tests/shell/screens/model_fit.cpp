// The tool Fit on a pin that stands in a block (SCR-MODEL-09): the pin picked, the slip fit with its value, the size made, the gap
// section open and the five test sizes.
#include "screen_states.h"

#include "fit_mode.h"
#include "left_behind.h"
#include "project.h"
#include "selection.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

void openFit(Opened &opened, const QString &) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"pin in a block"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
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
    const auto direction = render::direction(render::StandardView::isometric);
    view.setCamera({{20, 10, 10}, direction.azimuth, direction.elevation, 80, false});
    window->selection().set({render::Item{.body = "extrude-2", .kind = render::Kind::body, .number = 0}});
    window->tools().start(u"fits"_s);
    QApplication::processEvents();
    QTest::qWait(200);
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-09"_s;
    screen.needsGraphics = true;
    screen.open = openFit;
    return screen;
}());

} // namespace
