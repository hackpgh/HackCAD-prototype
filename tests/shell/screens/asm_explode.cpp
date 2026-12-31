// The panel for Explode and Interference (SCR-ASM-02) in the Assembly workspace: a housing with a bearing that is pressed into it, a battery
// that stands a little in a board, and a cover above them. First after a check (S3), "not checked" before one (S1), "clean" without the
// battery (S2), "moved" after the cover was moved (S4), and "exploded" with the parts pulled apart.
#include "screen_states.h"

#include "../model.h"
#include "assembly_mode.h"
#include "assembly_work.h"
#include "explode_mode.h"
#include "explode_panel.h"
#include "exploded_view.h"
#include "project.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QSlider>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NOT_CHECKED = u"not checked"_s, CLEAN = u"clean"_s, MOVED = u"moved"_s, EXPLODED = u"exploded"_s;

bool put(Project &project, int part, double x, double z) {
    return runCommand(project, "insert_instance",
                      QStringLiteral(R"({"part":"part-%1","at":[1,0,0,0,1,0,0,0,1,%2,0,%3]})").arg(part).arg(x).arg(z).toUtf8());
}

bool model(Project &project, const QString &state) {
    addBlock(project, 1, R"("width":120,"depth":60,"distance":10)");
    addBlock(project, 2, R"("width":40,"depth":30,"distance":8)");
    addBlock(project, 3, R"("width":50,"depth":30,"distance":2)");
    addBlock(project, 4, R"("width":120,"depth":60,"distance":3)");
    const char *names[] = {"Housing", "Battery", "Board", "Cover"};
    for (int i = 0; i < 4; ++i)
        if (!runCommand(project, "rename_part", QStringLiteral(R"({"part":"part-%1","name":"%2"})").arg(i + 1).arg(QLatin1StringView(names[i])).toUtf8()))
            return false;
    return runCommand(project, "add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[{"id":"circle-1","kind":"circle",)"
                                             R"("center":[105,45],"radius":11}],"constraints":[]})") &&
           runCommand(project, "add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":7})") &&
           runCommand(project, "add_hole", R"({"part":"part-1","face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},)"
                                           R"("kind":"simple","size":"custom","through":true,"fit":"press","holds":"extrude-5","positions":[{"x":105,"y":45}]})") &&
           put(project, 1, 0, 0) && (state == CLEAN || put(project, 2, 5, 10.2)) && put(project, 3, 44, 10.2) && put(project, 4, 0, 24);
}

void openExplode(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"handheld"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    if (!model(project, state))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 1000);
    window->show();
    auto &frame = *window->findChild<WorkspaceFrame *>();
    frame.setWorkspace(WorkspaceFrame::Assembly);
    if (!project.waitForRebuild())
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    window->viewport().setCamera({{60, 30, 15}, direction.azimuth, direction.elevation, 200, false});
    auto &explode = frame.modes().find<AssemblyMode>()->explode();
    explode.openCheck();
    if (!QTest::qWaitFor([&explode] { return explode.isCurrent(); }, 20000))
        return;
    if (state != NOT_CHECKED) {
        emit explode.panel().checkWanted();
        if (!QTest::qWaitFor([&explode] { return !explode.check().isRunning() && explode.check().found(); }, 20000))
            return;
    }
    if (state == MOVED && (!runCommand(project, "move_instances", R"({"instances":["inst-4"],"by":[1,0,0,0,1,0,0,0,1,0,0,6]})") || !project.waitForRebuild() ||
                           !QTest::qWaitFor([&explode] { return explode.isCurrent(); }, 20000)))
        return;
    if (state == EXPLODED)
        if (auto *slider = explode.panel().findChild<QSlider *>())
            slider->setValue(slider->maximum());
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-ASM-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NOT_CHECKED, CLEAN, MOVED, EXPLODED};
    screen.open = openExplode;
    return screen;
}());

} // namespace
