// The Assembly workspace (SCR-ASM-01) with a slider: a folded gantry, two rails and a bracket. "open" has the gantry open in place,
// "simplified" a rail chosen while the gantry is drawn simply, "missing" a bracket whose part was deleted, "empty" nothing placed,
// "model" a part chosen in Model with Make it move.
#include "screen_states.h"

#include "assembly_mode.h"
#include "assembly_work.h"
#include "left_behind.h"
#include "project.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QtTest>

#include <algorithm>
#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

bool makeParts(Project &project) {
    const auto part = [&project](int number, const char *name, const char *size) {
        return runCommand(project, "create_part", QByteArray(R"({"name":")") + name + "\"}") &&
               runCommand(project, "add_extrude", R"({"part":"part-)" + QByteArray::number(number) + "\"," + size + "}");
    };
    return part(1, "Y rail", R"("width":400,"depth":20,"distance":20)") && part(2, "Plate", R"("width":80,"depth":120,"distance":8)") &&
           part(3, "Motor", R"("width":42,"depth":42,"distance":40)") && part(4, "Bracket", R"("width":30,"depth":60,"distance":40)");
}

bool put(Project &project, int part, int x, int y, int z) {
    return runCommand(project, "insert_instance",
                      R"({"part":"part-)" + QByteArray::number(part) + R"(","at":[1,0,0,0,1,0,0,0,1,)" + QByteArray::number(x) + ',' +
                          QByteArray::number(y) + ',' + QByteArray::number(z) + "]}");
}

void openAssembly(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"cam-slider"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    if (!makeParts(project))
        return;
    if (state != u"empty") {
        if (!put(project, 2, 0, 0, 20) || !put(project, 3, 0, 0, 28) ||
            !runCommand(project, "create_assembly", R"({"name":"Gantry","instances":["inst-1","inst-2"]})") || !put(project, 1, 0, -40, 0) ||
            !put(project, 1, 0, 40, 0) || !put(project, 4, 160, 0, 20))
            return;
        if (state == u"missing" && !runCommand(project, "delete_part", R"({"part":"part-4"})"))
            return;
    }
    // The gantry slides on the first rail and the bracket is held by the other, which HackCAD joins to the gantry that lies on it.
    if (state.isEmpty() &&
        (!runCommand(project, "add_mate",
                     R"({"type":"slider","moving":{"place":"inst-3"},"still":{"place":"inst-4","on":"edge","name":{"feature":"extrude-1",)"
                     R"("path":"extrude-1/line-1/side+extrude-1/region(line-1,line-2,line-3,line-4)/end"}},"limits":{"travel":{"lowest":0,"highest":300}}})") ||
         !runCommand(project, "add_mate", R"({"type":"fastened","moving":{"place":"inst-6"},"still":{"place":"inst-5"}})")))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &frame = *window->findChild<WorkspaceFrame *>();
    if (state == u"model") {
        if (!project.waitForRebuild())
            return;
        window->selection().set({render::Item{.body = "extrude-2", .kind = render::Kind::body, .number = 0}});
        settleLayout();
        opened.window = std::move(window);
        return;
    }
    frame.setWorkspace(WorkspaceFrame::Assembly);
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    view.setCamera({{0, 0, 20}, direction.azimuth, direction.elevation, 380, false});
    auto &work = frame.modes().find<AssemblyMode>()->work();
    if (state == u"open")
        work.openGroup(u"inst-3"_s);
    else if (state == u"simplified")
        work.choose({u"inst-4"_s});
    else if (state == u"missing")
        work.choose({u"inst-6"_s});
    if (!QTest::qWaitFor([&work] { return !work.isPreparing(); }))
        return;
    if (state.isEmpty() && !QTest::qWaitFor([&work] { return std::ranges::any_of(work.mates().mates, &MateList::Mate::automatic); }))
        return;
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-ASM-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"open"_s, u"simplified"_s, u"missing"_s, u"empty"_s, u"model"_s};
    screen.open = openAssembly;
    return screen;
}());

} // namespace
