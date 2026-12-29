// The CAM tab (SCR-CAM-01), in the whole window: a job of the router table's top with two setups and some operations, no job yet (S1),
// a job without operations (S7), one whose machine is in no library (S6), and a part that grew larger than the machine.
#include "screen_states.h"

#include "cam_mode.h"
#include "cam_table.h"
#include "project.h"
#include "start_window.h"
#include "viewport.h"
#include "waiting.h"
#include "workspace_tabs.h"

#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::run;

const QString EMPTY = u"empty"_s, NO_OPERATIONS = u"no operations"_s, MISSING = u"machine missing"_s, TOO_LARGE = u"too large"_s;

bool addJob(Project &project, const QString &machine, const QString &name) {
    return run(project, u"add_job"_s, {{u"machine"_s, QJsonObject{{u"id"_s, machine}, {u"name"_s, name}}}, {u"body"_s, u"extrude-1"_s}});
}

bool addOperation(Project &project, const QString &type, const QString &name, bool isOn = true) {
    return run(project, u"add_operation"_s, {{u"setup"_s, u"setup-1"_s}, {u"type"_s, type}, {u"name"_s, name}, {u"on"_s, isOn}});
}

bool model(Project &project, const QString &state) {
    if (state == TOO_LARGE)
        return joinery_table::board(project, 1, u"Bench top"_s, {0, 0, 0}, {40, 15, 0.75}) && project.waitForRebuild() &&
               addJob(project, u"shapeoko-3-xl"_s, u"Shapeoko 3 XL"_s);
    if (!cam_table::tableTop(project))
        return false;
    if (state == EMPTY)
        return true;
    if (state == MISSING)
        return addJob(project, u"big-router"_s, u"Big router"_s);
    if (!addJob(project, u"shapeoko-3-xl"_s, u"Shapeoko 3 XL"_s))
        return false;
    return state == NO_OPERATIONS || (run(project, u"add_setup"_s, {{u"job"_s, u"job-1"_s}, {u"flip"_s, u"x"_s}}) &&
                                      addOperation(project, u"face"_s, u"Flatten the top"_s, false) && addOperation(project, u"pocket"_s, u"T-track"_s) &&
                                      addOperation(project, u"contour"_s, u"Outline"_s));
}

void openCam(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"router-top"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!cam_table::readLibraries(*window, *opened.settings, opened.folder->path()) || !model(project, state))
        return;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Cam);
    settleLayout();
    const auto &mode = *window->findChild<CamMode *>();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return window->viewport().scene().find("extrude-1") != nullptr; }, 20000))
        return;
    window->viewport().zoomToFit();
    if (!QTest::qWaitFor([&] { return !mode.isReading() && !mode.machines().isReading() && !window->viewport().isMoving(); }, 30000))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-CAM-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{EMPTY, NO_OPERATIONS, MISSING, TOO_LARGE};
    screen.pictureStates = screen.states;
    screen.open = openCam;
    return screen;
}());

} // namespace
