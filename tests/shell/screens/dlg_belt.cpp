// The panel of a belt drive (DLG-MOTION-02) in the Assembly workspace: an open belt from a motor at a rail to an idler, clamped to a carriage;
// "picking" waits for the idler, "crooked" has an idler that is 3 mm too high, "blocked" a post in the way, "closed" a loop from the shelf.
#include "screen_states.h"

#include "../driven_parts.h"
#include "assembly_mode.h"
#include "belt_mode.h"
#include "belt_panel.h"
#include "library_rail.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QComboBox>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString PICKING = u"picking"_s, CROOKED = u"crooked"_s, BLOCKED = u"blocked"_s, CLOSED = u"closed"_s;

bool post(Project &project) {
    addBlock(project, 7, R"("width":10,"depth":40,"distance":60)");
    return runCommand(project, "rename_part", R"({"part":"part-7","name":"Post"})") && linked_parts::put(project, 7, 400, 44, 60);
}

void openBelt(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    const double apart = state == CLOSED ? 98 : 665;
    if (!project.create(Project::Start{u"print3d"_s, u"empty"_s, {}, {}}) || !runCommand(project, "set_units", R"({"units":"mm"})") ||
        !driven_parts::driven(project, apart, state == CROOKED ? 3 : 0) || (state == BLOCKED && !post(project)))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &rail = *window->findChild<LibraryRail *>(); // it has the clamp and the closed loops
    rail.readLibrary();
    if (!QTest::qWaitFor([&rail] { return !rail.isReading(); }, 20000))
        return;
    auto &frame = *window->findChild<WorkspaceFrame *>();
    frame.setWorkspace(WorkspaceFrame::Assembly);
    if (!project.waitForRebuild())
        return;
    auto &belts = frame.modes().find<AssemblyMode>()->belts();
    auto &panel = belts.panel();
    belts.open();
    panel.take({u"inst-6"_s, u"GT2 pulley"_s});
    if (state != PICKING) {
        panel.take({u"inst-3"_s, u"GT2 idler"_s});
        panel.take({u"inst-5"_s, u"Carriage"_s});
    }
    if (state == CLOSED) {
        auto &kind = *panel.findChild<QComboBox *>(u"beltKind"_s);
        kind.setCurrentIndex(1);
        emit kind.activated(1);
    }
    if (!QTest::qWaitFor([&belts] { return !belts.isTrying(); }, 20000))
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    window->viewport().setCamera({{apart / 2, 40, 100}, direction.azimuth, direction.elevation, state == CLOSED ? 260.0 : 600.0, false});
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-MOTION-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{PICKING, CROOKED, BLOCKED, CLOSED};
    screen.open = openBelt;
    return screen;
}());

} // namespace
