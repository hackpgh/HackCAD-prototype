// The simulation of a job (SCR-CAM-03) in the CAM tab, in the whole window: the top of the router table with an outline that runs on its line
// and a clamp in the way, at its first finding (S4), the same job without them (S3), before it is simulated (S1), and changed afterwards (S5).
#include "screen_states.h"

#include "bit_library.h"
#include "cam_bar.h"
#include "cam_bits.h"
#include "cam_mode.h"
#include "cam_table.h"
#include "joinery_table.h"
#include "simulation_bar.h"
#include "simulation_desk.h"
#include "simulation_layer.h"
#include "simulation_panel.h"
#include "start_window.h"
#include "viewport.h"
#include "waiting.h"
#include "workspace_tabs.h"

#include <QAction>
#include <QPushButton>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::INCH;
using joinery_table::run;

const QString CLEAN = u"clean"_s, NOT_RUN = u"not simulated"_s, CHANGED = u"changed since"_s;

bool plan(Project &project) {
    return cam_table::tableTop(project) && cam_table::pocket(project, {{4, 5}, {10, 5}, {10, 8}, {4, 8}}) &&
           run(project, u"add_job"_s,
               {{u"machine"_s, QJsonObject{{u"id"_s, u"shapeoko-3-xl"_s}, {u"name"_s, u"Shapeoko 3 XL"_s}}}, {u"body"_s, u"extrude-1"_s}, {u"fromModel"_s, true}}) &&
           run(project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"material"_s, u"softwood"_s}});
}

bool takeBit(Project &project, const CamMode &mode, const QString &operation, const QString &bit) {
    return run(project, u"change_operation"_s, {{u"operation"_s, operation}, {u"bit"_s, mode.bits().find(bit)}});
}

/** A clamp in the way of the outline, and one in the way of the pocket. */
bool clampsInTheWay(Project &project) {
    QJsonArray clamps;
    for (const double x : {-0.5, 5.5})
        clamps.append(QJsonObject{{u"x"_s, x * INCH}, {u"y"_s, 5 * INCH}, {u"width"_s, INCH}, {u"depth"_s, INCH}, {u"height"_s, 1.2 * INCH}});
    return run(project, u"change_setup"_s, {{u"setup"_s, u"setup-1"_s}, {u"workholding"_s, QJsonObject{{u"kind"_s, u"clamps"_s}, {u"clamps"_s, clamps}}}});
}

void openSimulation(Opened &opened, const QString &state) {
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
    window->viewport().setWantsNoMotion([] { return true; });
    if (!cam_table::readLibraries(*window, *opened.settings, opened.folder->path()) || !plan(project))
        return;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Cam);
    const auto &mode = *window->findChild<CamMode *>();
    const auto isStill = [&] {
        settleLayout();
        return project.waitForRebuild() && QTest::qWaitFor([&] { return !mode.isReading() && !mode.machines().isReading() && !mode.bits().isReading(); }, 30000);
    };
    if (!isStill())
        return;
    mode.bits().readAgain(); // the window reads them only once a cut is planned
    if (!isStill() || !takeBit(project, mode, u"operation-1"_s, u"carbide3d-201"_s) || !takeBit(project, mode, u"operation-2"_s, u"whiteside-ru2100"_s) ||
        (state.isEmpty() && !clampsInTheWay(project)) || !isStill())
        return;
    auto &desk = mode.simulation();
    const auto isDone = [&] { return QTest::qWaitFor([&] { return !desk.run().isRunning(); }, 120000) && isStill(); };
    window->findChild<CamBar *>()->findChild<QAction *>(u"cam-simulate"_s)->trigger();
    settleLayout();
    if (state == NOT_RUN)
        desk.panel().findChild<QPushButton *>(u"simulationCancel"_s)->click();
    if (!isDone() || (state != NOT_RUN && !desk.run().result().isComplete) || (state == CHANGED && !(clampsInTheWay(project) && isStill())))
        return;
    if (state.isEmpty())
        desk.panel().findings().first()->click();
    else
        window->viewport().zoomToFit();
    if (state == CLEAN)
        desk.player().seek(desk.run().result().length * 0.7);
    if (!QTest::qWaitFor([&] { return !window->viewport().isMoving(); }, 10000))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-CAM-03"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{CLEAN, NOT_RUN, CHANGED};
    screen.pictureStates = screen.states;
    screen.open = openSimulation;
    return screen;
}());

} // namespace
