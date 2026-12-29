// The tool Edge profile on a bin (SCR-MODEL-12): a stepped lip sketch run round the four top edges, joined and upside down, as the mockup
// shows it.
#include "screen_states.h"

#include "edge_profile_mode.h"
#include "edge_profile_panel.h"
#include "left_behind.h"
#include "project.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

// The stepped profile of a Gridfinity lip, closed, on the front plane.
const char *const LIP = R"({"part":"part-1","attachment":{"plane":"front","offset":0},"entities":[)"
                        R"({"id":"line-1","kind":"line","start":[0,0],"end":[2.85,0]},)"
                        R"({"id":"line-2","kind":"line","start":[2.85,0],"end":[0.7,2.15]},)"
                        R"({"id":"line-3","kind":"line","start":[0.7,2.15],"end":[0.7,3.95]},)"
                        R"({"id":"line-4","kind":"line","start":[0.7,3.95],"end":[0,4.65]},)"
                        R"({"id":"line-5","kind":"line","start":[0,4.65],"end":[0,0]}],"constraints":[)"
                        R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},)"
                        R"({"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},)"
                        R"({"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},)"
                        R"({"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-5","at":"start"}]},)"
                        R"({"id":"j-5","type":"coincident","refs":[{"entity":"line-5","at":"end"},{"entity":"line-1","at":"start"}]}]})";

void openEdgeProfile(Opened &opened, const QString &) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"bit bins"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Bin"})");
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":42,"depth":42,"distance":30})") || !runCommand(project, "add_sketch", LIP))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    view.setCamera({{21, 21, 15}, direction.azimuth, direction.elevation, 90, false});
    QApplication::processEvents();
    window->tools().start(u"edge_profile"_s);
    QApplication::processEvents();
    auto *mode = window->findChild<EdgeProfileMode *>();
    if (!mode)
        return;
    auto &panel = mode->panel();
    panel.profileBox().setCurrentIndex(panel.profileBox().findData(u"sketch-1"_s));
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
    click({21, 0, 30});
    click({42, 21, 30});
    click({21, 42, 30});
    click({0, 21, 30});
    panel.operationButton(u"join"_s).click();
    panel.upsideDownButton().click();
    if (!ghostsAnswered(*window))
        return;
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-12"_s;
    screen.needsGraphics = true;
    screen.open = openEdgeProfile;
    return screen;
}());

} // namespace
