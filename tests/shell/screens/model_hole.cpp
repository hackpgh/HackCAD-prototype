// The tool Hole with one place clicked on the top of a plate (SCR-MODEL-08): the panel in the properties, before Enter. The
// mockup's state has the type Slot; "tapped" has the type Tapped, where the Thread field is; and in a
// woodworking project the pattern of a router base, about the edge of a bit opening (E8).
#include "screen_states.h"

#include "hole_mode.h"
#include "hole_panel.h"
#include "left_behind.h"
#include "library_rail.h"
#include "preview_ghost.h"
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

const QString PATTERN = u"pattern of a router base"_s;

void openHole(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"cam slider"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Carriage"})");
    const bool isTable = state == PATTERN;
    if (!runCommand(project, "add_extrude", isTable ? R"({"part":"part-1","width":300,"depth":300,"distance":20})"
                                                    : R"({"part":"part-1","width":80,"depth":50,"distance":8})"))
        return;
    if (isTable && (!runCommand(project, "set_type", R"({"type":"woodworking","basedOn":"woodworking","toolSets":[]})") ||
                    !runCommand(project, "add_hole", R"({"part":"part-1","face":{"feature":"extrude-1",)"
                                                     R"("path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"kind":"simple",)"
                                                     R"("size":"custom","diameter":60,"through":true,"positions":[{"x":150,"y":150}]})")))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto direction = render::direction(render::StandardView::top);
    const auto *rail = window->findChild<LibraryRail *>();
    if (isTable && !QTest::qWaitFor([rail] { return rail->parts() && !rail->isReading(); }, 20000))
        return;
    view.setCamera(isTable ? render::Camera{{150, 150, 20}, direction.azimuth, direction.elevation, 330, false}
                           : render::Camera{{40, 25, 8}, direction.azimuth, direction.elevation, 90, false});
    QApplication::processEvents();
    window->tools().start(u"hole"_s); // as H does
    QApplication::processEvents();
    auto *hole = window->findChild<HoleMode *>();
    if (!hole)
        return;
    if (isTable)
        hole->panel().patterns().setCurrentIndex(hole->panel().patterns().findData(u"router-base-milwaukee"_s));
    else
        hole->panel().setKind(state == u"tapped" ? u"tapped"_s : u"slot"_s);
    const auto seen = view.camera().project(isTable ? render::Vec3{180, 150, 20} : render::Vec3{70, 40, 8}, {double(view.width()), double(view.height())}).at;
    QTest::mouseClick(&view, Qt::LeftButton, {}, QPoint(int(seen.x), int(seen.y)));
    QApplication::processEvents();
    if (isTable) { // with the ghost of its four holes
        const auto *ghost = hole->findChild<PreviewGhost *>();
        if (!QTest::qWaitFor([ghost] { return ghost->isCurrent() && ghost->body(); }, 20000))
            return;
    }
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-08"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"tapped"_s, PATTERN};
    screen.open = openHole;
    return screen;
}());

} // namespace
