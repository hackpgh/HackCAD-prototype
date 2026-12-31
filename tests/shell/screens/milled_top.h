/**
 * @file
 * The CAM tab with the top of the router table on the Shapeoko, a pocket and its outline with their bits, for the screens of the
 * simulation and of the files for the machine.
 */
#pragma once

#include "screen_states.h"

#include "bit_library.h"
#include "cam_bits.h"
#include "cam_mode.h"
#include "cam_table.h"
#include "joinery_table.h"
#include "simulation_desk.h"
#include "start_window.h"
#include "viewport.h"
#include "waiting.h"
#include "workspace_tabs.h"

#include <QJsonObject>
#include <QTest>

#include <memory>

namespace milled_top {

using Qt::StringLiterals::operator""_s;
using joinery_table::run;

inline bool plan(Project &project) {
    return cam_table::tableTop(project) && cam_table::pocket(project, {{4, 5}, {10, 5}, {10, 8}, {4, 8}}) &&
           run(project, u"add_job"_s,
               {{u"machine"_s, QJsonObject{{u"id"_s, u"shapeoko-3-xl"_s}, {u"name"_s, u"Shapeoko 3 XL"_s}}}, {u"body"_s, u"extrude-1"_s}, {u"fromModel"_s, true}}) &&
           run(project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"material"_s, u"softwood"_s}});
}

inline bool takeBit(Project &project, const CamMode &mode, const QString &operation, const QString &bit) {
    return run(project, u"change_operation"_s, {{u"operation"_s, operation}, {u"bit"_s, mode.bits().find(bit)}});
}

/** Waits until everything that the window asked for is there. */
inline bool isStill(Project &project, const StartWindow &window) {
    const auto &mode = *window.findChild<CamMode *>();
    settleLayout();
    return project.waitForRebuild() && QTest::qWaitFor([&] { return !mode.isReading() && !mode.machines().isReading() && !mode.bits().isReading(); }, 30000);
}

/** Waits for the simulation, and for what it changes. */
inline bool isSimulated(Project &project, const StartWindow &window) {
    return QTest::qWaitFor([&] { return !window.findChild<CamMode *>()->simulation().run().isRunning(); }, 120000) && isStill(project, window);
}

/** The window; nothing when it cannot be made. */
inline std::unique_ptr<StartWindow> openWindow(Opened &opened) {
    opened.folder = std::make_unique<QTemporaryDir>();
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"router-top"_s, {}, {}});
    const auto space = opened.folder->filePath(u"space"_s);
    if (!cam_bits::fill(space))
        return nullptr;
    opened.settings->setSpaceFolder(space);
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    window->viewport().setWantsNoMotion([] { return true; });
    if (!cam_table::readLibraries(*window, *opened.settings, opened.folder->path()) || !plan(project))
        return nullptr;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Cam);
    const auto &mode = *window->findChild<CamMode *>();
    if (!isStill(project, *window))
        return nullptr;
    mode.bits().readAgain(); // the window reads them only once a cut is planned
    if (!isStill(project, *window) || !takeBit(project, mode, u"operation-1"_s, u"carbide3d-201"_s) || !takeBit(project, mode, u"operation-2"_s, u"whiteside-ru2100"_s) || !isStill(project, *window))
        return nullptr;
    return window;
}

} // namespace milled_top
