// The panel of a lift mechanism (DLG-MOTION-06) in the Assembly workspace: a panel of 10.2 lb on mechanisms for 14 to 22 lb; "good" has one of
// 16 lb, "bad" one of 32 lb, "unknown" a panel without a material, and "single" has one mechanism where the range is for two.
#include "screen_states.h"

#include "../lift_parts.h"
#include "assembly_mode.h"
#include "library_rail.h"
#include "lift_checks.h"
#include "lift_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString GOOD = u"good"_s, BAD = u"bad"_s, UNKNOWN = u"unknown"_s, SINGLE = u"single"_s;

void openLift(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    const double pounds = state == GOOD ? 16 : state == BAD ? 32 : state == UNKNOWN ? 0 : 10.2;
    if (!project.create(Project::Start{u"woodworking"_s, u"empty"_s, {}, {}}) || !lift_parts::table(project, pounds, state != SINGLE) ||
        (state == UNKNOWN && !lift_parts::cut(project)))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &rail = *window->findChild<LibraryRail *>(); // it has the mechanism that fits better
    rail.readLibrary();
    if (!QTest::qWaitFor([&rail] { return !rail.isReading(); }, 20000))
        return;
    auto &frame = *window->findChild<WorkspaceFrame *>();
    frame.setWorkspace(WorkspaceFrame::Assembly);
    auto &mode = *frame.modes().find<AssemblyMode>();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&mode] { return mode.checks().isCurrent(); }, 20000))
        return;
    mode.lifts().open(u"inst-2"_s);
    window->viewport().setCamera({{300, 40, 200}, -35, 15, 700, false});
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-MOTION-06"_s;
    screen.needsGraphics = true;
    screen.states = screen.pictureStates = QStringList{GOOD, BAD, UNKNOWN, SINGLE};
    screen.open = openLift;
    return screen;
}());

} // namespace
