// The tool Fillet with edges picked into two groups on a block, B the same as A (SCR-MODEL-06): the panel in the properties, before
// Enter. "chamfer" is the same picks with Chamfer, where Type and Flip side are.
#include "screen_states.h"

#include "edges_mode.h"
#include "edges_panel.h"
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

void openFillet(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Body"})");
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":80,"depth":50,"distance":30})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    view.setCamera({{40, 25, 15}, direction.azimuth, direction.elevation, 120, false});
    QApplication::processEvents();
    window->tools().start(state == u"chamfer" ? u"chamfer"_s : u"edges"_s); // as F or C does
    QApplication::processEvents();
    auto *edges = window->findChild<EdgesMode *>();
    if (!edges)
        return;
    const auto click = [&](const render::Vec3 &point) {
        const auto seen = view.camera().project(point, {double(view.width()), double(view.height())}).at;
        const QPointF at(seen.x, seen.y); // sent, not posted through the window system, which would make the window active
        QMouseEvent move(QEvent::MouseMove, at, view.mapToGlobal(at), Qt::NoButton, Qt::NoButton, {});
        QApplication::sendEvent(&view, &move);
        QMouseEvent press(QEvent::MouseButtonPress, at, view.mapToGlobal(at), Qt::LeftButton, Qt::LeftButton, {});
        QApplication::sendEvent(&view, &press);
        QMouseEvent release(QEvent::MouseButtonRelease, at, view.mapToGlobal(at), Qt::LeftButton, Qt::NoButton, {});
        QApplication::sendEvent(&view, &release);
        QApplication::processEvents();
    };
    click({40, 0, 30});
    click({80, 25, 30});
    edges->panel().addGroup();
    click({80, 0, 15});
    edges->panel().setSameAs(1, u"A"_s);
    edges->panel().setActiveGroup(0);
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-06"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"chamfer"_s};
    screen.open = openFillet;
    return screen;
}());

} // namespace
