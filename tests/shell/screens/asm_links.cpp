// Links and drive (SCR-MOTION-02) in the Assembly workspace: a belt from a wheel to a carriage with a motor; "motor" has the panel of the
// motor alone, "together" two screws that lift one carriage, "incomplete" a link whose joint is gone, "loop" a joint that is driven already, "gears" a printed
// pair whose teeth were checked, "belt" a link with a real belt, "snap" a motor put at the end of a rail.
#include "screen_states.h"

#include "../driven_parts.h"
#include "../geared_parts.h"
#include "../linked_parts.h"
#include "assembly_mode.h"
#include "assembly_work.h"
#include "gear_link_box.h"
#include "link_mode.h"
#include "link_panel.h"
#include "snap_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QComboBox>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString MOTOR = u"motor"_s, TOGETHER = u"together"_s, INCOMPLETE = u"incomplete"_s, LOOP = u"loop"_s, GEARS = u"gears"_s, BELT = u"belt"_s, SNAP = u"snap"_s;

bool linked(Project &project, const QString &state) {
    if (state == TOGETHER)
        return runCommand(project, "add_link", R"({"kind":"screw","drivers":["mate-1","mate-2"],"driven":"mate-3","sizes":{"pitch":2,"starts":4}})");
    return runCommand(project, "add_link", R"({"kind":"belt","drivers":["mate-1"],"driven":"mate-3","sizes":{"pitch":2,"teeth":20}})") &&
           runCommand(project, "add_drive", R"({"mate":"mate-1"})") &&
           (state != INCOMPLETE || runCommand(project, "delete_mates", R"({"mates":["mate-1"]})"));
}

bool made(Project &project, const QString &state) {
    if (state == GEARS)
        return geared_parts::carriage(project) && geared_parts::pair(project);
    if (state == BELT)
        return driven_parts::driven(project, 665) && driven_parts::belt(project);
    if (state == SNAP)
        return driven_parts::rail(project);
    return linked_parts::joined(project) && linked(project, state);
}

// The motor of the library is put down at the end of the rail, as dragging it there does.
bool snap(AssemblyMode &mode, Viewport &view) {
    auto &tool = mode.snap();
    settleLayout();
    const auto end = view.camera().project({0, 0, 100}, {double(view.width()), double(view.height())}).at;
    return tool.offer(u"inst-2"_s, {end.x, end.y}) && QTest::qWaitFor([&tool] { return !tool.isTrying(); }, 20000);
}

void openLinks(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    if (!project.create(Project::Start{u"print3d"_s, u"empty"_s, {}, {}}) || !runCommand(project, "set_units", R"({"units":"mm"})") ||
        !made(project, state))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &frame = *window->findChild<WorkspaceFrame *>();
    frame.setWorkspace(WorkspaceFrame::Assembly);
    if (!project.waitForRebuild())
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    window->viewport().setCamera({{150, 100, 10}, direction.azimuth, direction.elevation, 420, false});
    auto &mode = *frame.modes().find<AssemblyMode>();
    auto &links = mode.links();
    if (state == SNAP) {
        window->viewport().setCamera({{150, 100, 60}, 0, 90, 420, false}); // from above, as the dimensions lie
        if (!snap(mode, window->viewport()))
            return;
    } else if (state == MOTOR) {
        links.drive(u"mate-1"_s);
    } else if (state == LOOP) {
        links.open(u"rack"_s);
        auto &joints = links.panel().driver();
        joints.setCurrentIndex(1);
        emit joints.activated(1);
    } else {
        links.edit(u"link-1"_s);
    }
    if (auto &gears = links.panel().gears(); state == GEARS) {
        settleLayout();
        gears.check();
        if (!QTest::qWaitFor([&gears] { return !gears.isChecking(); }, 30000))
            return;
    }
    if (!QTest::qWaitFor([&] { return !mode.work().isPreparing(); }))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MOTION-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{MOTOR, TOGETHER, INCOMPLETE, LOOP, GEARS, BELT, SNAP};
    screen.open = openLinks;
    return screen;
}());

} // namespace
