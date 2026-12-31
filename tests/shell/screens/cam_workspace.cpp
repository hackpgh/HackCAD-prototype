// The CAM tab (SCR-CAM-01), in the whole window: a job of the router table's top with two setups, whose slot and outline came from the
// model and have their toolpaths, no job yet (S1),
// a job without operations (S7), one whose machine is in no library (S6), and a part that grew larger than the machine.
#include "screen_states.h"

#include "bit_library.h"
#include "cam_bits.h"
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

bool addJob(Project &project, const QString &machine, const QString &name, bool isWithCuts = false) {
    return run(project, u"add_job"_s, {{u"machine"_s, QJsonObject{{u"id"_s, machine}, {u"name"_s, name}}}, {u"body"_s, u"extrude-1"_s}, {u"fromModel"_s, isWithCuts}});
}

/** The cuts that came from the model get their bit, so that they have a toolpath, and the second setup stands beside them. */
bool planCuts(Project &project, const CamMode &mode) {
    const auto give = [&](const QString &operation, const QString &name, const QString &bit) {
        return run(project, u"change_operation"_s, {{u"operation"_s, operation}, {u"name"_s, name}, {u"bit"_s, mode.bits().find(bit)}});
    };
    return run(project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"material"_s, u"softwood"_s}}) && give(u"operation-1"_s, u"T-track"_s, u"carbide3d-201"_s) &&
           give(u"operation-2"_s, u"Outline"_s, u"whiteside-ru2100"_s) && run(project, u"add_setup"_s, {{u"job"_s, u"job-1"_s}, {u"flip"_s, u"x"_s}}) &&
           run(project, u"add_operation"_s, {{u"setup"_s, u"setup-1"_s}, {u"type"_s, u"face"_s}, {u"name"_s, u"Flatten the top"_s}, {u"on"_s, false}});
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
    if (state == NO_OPERATIONS)
        return addJob(project, u"shapeoko-3-xl"_s, u"Shapeoko 3 XL"_s);
    return cam_table::pocket(project, {{2, 4}, {18, 4}, {18, 4.75}, {2, 4.75}}) && addJob(project, u"shapeoko-3-xl"_s, u"Shapeoko 3 XL"_s, true);
}

void openCam(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"router-top"_s, {}, {}});
    const auto space = opened.folder->filePath(u"space"_s);
    if (!cam_bits::fill(space))
        return;
    opened.settings->setSpaceFolder(space);
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!cam_table::readLibraries(*window, *opened.settings, opened.folder->path()) || !model(project, state))
        return;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Cam);
    const auto &mode = *window->findChild<CamMode *>();
    const auto isStill = [&] {
        settleLayout();
        return project.waitForRebuild() &&
               QTest::qWaitFor([&] { return !mode.isReading() && !mode.machines().isReading() && !mode.bits().isReading() && !window->viewport().isMoving(); }, 30000);
    };
    if (!isStill() || !QTest::qWaitFor([&] { return window->viewport().scene().find("extrude-1") != nullptr; }, 20000))
        return;
    if (state.isEmpty()) {
        mode.bits().readAgain(); // the window reads them only once a cut is planned
        if (!isStill() || !planCuts(project, mode))
            return;
    }
    window->viewport().zoomToFit();
    if (!isStill())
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
