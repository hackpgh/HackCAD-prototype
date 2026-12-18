// The tool Measure with two corners of a block picked (SCR-SHELL-10): the panel in the properties with the distance.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
#include <QtTest>

#include <algorithm>
#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

void openMeasure(Opened &opened, const QString &) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"cam slider"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Base"})");
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto *mesh = view.scene().find("extrude-1");
    if (!mesh)
        return;
    render::Vec3 low{1e9, 1e9, 1e9}, high{-1e9, -1e9, -1e9};
    for (const auto &vertex : mesh->vertices) {
        low = {std::min(low.x, double(vertex.position[0])), std::min(low.y, double(vertex.position[1])), std::min(low.z, double(vertex.position[2]))};
        high = {std::max(high.x, double(vertex.position[0])), std::max(high.y, double(vertex.position[1])), std::max(high.z, double(vertex.position[2]))};
    }
    view.setCamera({(low + high) * 0.5, -30, 35, 70, true}); // the two top corners across the block are both seen
    QApplication::processEvents();
    const auto click = [&](const render::Vec3 &point) {
        const auto seen = view.camera().project(point, {double(view.width()), double(view.height())}).at;
        const QPointF at(seen.x, seen.y);
        QMouseEvent move(QEvent::MouseMove, at, view.mapToGlobal(at), Qt::NoButton, Qt::NoButton, {});
        QApplication::sendEvent(&view, &move);
        QMouseEvent press(QEvent::MouseButtonPress, at, view.mapToGlobal(at), Qt::LeftButton, Qt::LeftButton, {});
        QApplication::sendEvent(&view, &press);
        QMouseEvent release(QEvent::MouseButtonRelease, at, view.mapToGlobal(at), Qt::LeftButton, Qt::NoButton, {});
        QApplication::sendEvent(&view, &release);
        QApplication::processEvents();
    };
    window->tools().start(u"measure"_s); // as Shift+M does
    QApplication::processEvents();
    click({low.x, low.y, high.z});
    click({high.x, high.y, high.z});
    project.waitForRebuild();
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-SHELL-10"_s;
    screen.needsGraphics = true;
    screen.open = openMeasure;
    return screen;
}());

} // namespace
