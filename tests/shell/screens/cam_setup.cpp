// Add setup (DLG-CAM-02), in the whole window: the top of the router table with two pins on the axis, a margin without room for them (S1),
// a pin beside the axis (S2), and the three stills for less motion (A1); and the setup sheet of that job (SCR-CAM-04).
#include "screen_states.h"

#include "bit_library.h"
#include "cam_bits.h"
#include "cam_mode.h"
#include "cam_table.h"
#include "project.h"
#include "setup_panel.h"
#include "setup_sheet_dialog.h"
#include "setup_tree.h"
#include "setup_work.h"
#include "start_window.h"
#include "tool_register.h"
#include "turn_layer.h"
#include "viewport.h"
#include "waiting.h"
#include "workspace_tabs.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

#include <memory>

namespace {

using namespace Qt::StringLiterals;
using joinery_table::run;

const QString NO_ROOM = u"no room"_s, WRONG = u"pins wrong"_s, STILLS = u"less motion"_s;

/** The window with the CAM tab and a job for the table top. @param margin of the blank, in mm */
std::unique_ptr<StartWindow> openJob(Opened &opened, double margin) {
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
    const QJsonObject machine{{u"id"_s, u"shapeoko-3-xl"_s}, {u"name"_s, u"Shapeoko 3 XL"_s}}, blank{{u"kind"_s, u"margin"_s}, {u"margin"_s, margin}};
    if (!cam_table::readLibraries(*window, *opened.settings, opened.folder->path()) || !cam_table::tableTop(project) || !cam_table::pocket(project, {{2, 4}, {18, 4}, {18, 4.75}, {2, 4.75}}) ||
        !run(project, u"add_job"_s, {{u"machine"_s, machine}, {u"body"_s, u"extrude-1"_s}, {u"blank"_s, blank}, {u"fromModel"_s, true}}))
        return nullptr;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Cam);
    return window;
}

bool isStill(StartWindow &window) {
    auto &mode = *window.findChild<CamMode *>();
    settleLayout();
    return QTest::qWaitFor([&] { return !mode.isReading() && !mode.machines().isReading() && !mode.bits().isReading() && !mode.setups().layer().isTurning() && !window.viewport().isMoving(); }, 30000);
}

QJsonArray setupsOf(const Project &project) {
    return QJsonDocument::fromJson(project.query(u"jobs"_s).value_or(QByteArray())).object()["jobs"_L1][0]["setups"_L1].toArray();
}

/** Turned over the front edge; the first pin half an inch beside the axis when it `isWrong`. */
bool addSetup(Project &project, bool isWrong) {
    if (!run(project, u"add_setup"_s, {{u"job"_s, u"job-1"_s}, {u"flip"_s, u"x"_s}, {u"diameter"_s, 6.35}}))
        return false;
    if (!isWrong)
        return true;
    QJsonArray pins;
    for (const auto &pin : setupsOf(project)[1]["turn"_L1]["pins"_L1].toArray())
        pins.append(QJsonObject{{u"x"_s, pin["x"_L1]}, {u"y"_s, pin["y"_L1].toDouble() - (pins.isEmpty() ? 12.7 : 0)}, {u"diameter"_s, pin["diameter"_L1]}});
    return run(project, u"change_setup"_s, {{u"setup"_s, u"setup-2"_s}, {u"pins"_s, pins}});
}

void openPanel(Opened &opened, const QString &state) {
    auto window = openJob(opened, state == NO_ROOM ? 10 : 19.05);
    if (!window || !isStill(*window) || (state == WRONG && (!addSetup(*opened.project, true) || !isStill(*window))))
        return;
    window->findChild<CamMode *>()->setups().layer().setWantsNoMotion([isAsked = state == STILLS] { return isAsked; });
    if (state == WRONG)
        emit window->findChild<SetupTree *>()->changeSetupWanted(u"setup-2"_s);
    else
        window->findChild<QAction *>(u"cam-setup"_s)->trigger();
    window->viewport().zoomToFit();
    if (!isStill(*window))
        return;
    settleLayout();
    opened.window = std::move(window);
}

void openSheet(Opened &opened, const QString &) {
    auto window = openJob(opened, 19.05);
    auto &project = *opened.project;
    if (!window || !isStill(*window))
        return;
    const auto &mode = *window->findChild<CamMode *>();
    mode.bits().readAgain(); // the window reads them only once a cut is planned
    if (!isStill(*window))
        return;
    const auto give = [&](const QString &operation, const QString &bit) {
        return run(project, u"change_operation"_s, {{u"operation"_s, operation}, {u"bit"_s, mode.bits().find(bit)}});
    };
    if (!give(u"operation-1"_s, u"carbide3d-201"_s) || !give(u"operation-2"_s, u"whiteside-ru2100"_s) || !addSetup(project, false) || !isStill(*window))
        return;
    opened.popup = [&window = *window]() -> QWidget * {
        window.findChild<QAction *>(u"cam-setup-sheet"_s)->trigger();
        return window.findChild<SetupSheetDialog *>();
    };
    opened.window = std::move(window);
}

const ScreenRegistration panel([] {
    ScreenSetup screen;
    screen.id = u"DLG-CAM-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NO_ROOM, WRONG, STILLS};
    screen.pictureStates = screen.states;
    screen.open = openPanel;
    return screen;
}());

const ScreenRegistration sheet([] {
    ScreenSetup screen;
    screen.id = u"SCR-CAM-04"_s;
    screen.needsGraphics = true; // the job is made in the window
    screen.open = openSheet;
    return screen;
}());

} // namespace
