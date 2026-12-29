// The panel of a joint (DLG-ASM-01) in the Assembly workspace: a carriage that slides on a rail up to the parameter "travel"; "several"
// has three chosen parts and offers Same as first, "contradiction" a slider that would move what another joint holds.
#include "screen_states.h"

#include "../model.h"
#include "assembly_mode.h"
#include "assembly_work.h"
#include "mate_mode.h"
#include "mate_panel.h"
#include "project.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QCheckBox>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString SEVERAL = u"several"_s, CONTRADICTION = u"contradiction"_s;

// The upper front edge of a block, which runs along x.
QByteArray edge(const char *place, int part) {
    const auto step = "extrude-" + QByteArray::number(part);
    return R"({"place":")" + QByteArray(place) + R"(","on":"edge","name":{"feature":")" + step + R"(","path":")" + step + "/line-1/side+" + step +
           R"(/region(line-1,line-2,line-3,line-4)/end"}})";
}

bool put(Project &project, int part, int x, int z) {
    return runCommand(project, "insert_instance",
                      R"({"part":"part-)" + QByteArray::number(part) + R"(","at":[1,0,0,0,1,0,0,0,1,)" + QByteArray::number(x) + ",0," + QByteArray::number(z) + "]}");
}

void openJoint(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"empty"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    addBlock(project, 1, R"("width":600,"depth":40,"distance":20)");
    addBlock(project, 2, R"("width":80,"depth":40,"distance":30)");
    if (!runCommand(project, "rename_part", R"({"part":"part-1","name":"Rail"})") ||
        !runCommand(project, "rename_part", R"({"part":"part-2","name":"Carriage"})") ||
        !runCommand(project, "add_parameter", R"({"name":"travel","formula":"500 mm"})") || !put(project, 1, 0, 0) || !put(project, 2, 60, 25))
        return;
    if (state == SEVERAL && (!put(project, 2, 200, 25) || !put(project, 2, 340, 25)))
        return;
    if (state != SEVERAL && !runCommand(project, "add_mate", R"({"type":"slider","moving":)" + edge("inst-2", 2) + R"(,"still":)" + edge("inst-1", 1) +
                                                                 R"(,"limits":{"travel":{"lowest":null,"highest":"travel"}}})"))
        return;
    if (state == CONTRADICTION && !runCommand(project, "add_mate", R"({"type":"fastened","moving":{"place":"inst-2"},"still":{"place":"inst-1"}})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &frame = *window->findChild<WorkspaceFrame *>();
    frame.setWorkspace(WorkspaceFrame::Assembly);
    if (!project.waitForRebuild())
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    window->viewport().setCamera({{300, 20, 20}, direction.azimuth, direction.elevation, 700, false});
    auto &mode = *frame.modes().find<AssemblyMode>();
    auto &mates = mode.mates();
    mates.setWantsNoMotion([] { return true; });
    if (state == SEVERAL) {
        mode.work().choose({u"inst-2"_s, u"inst-3"_s, u"inst-4"_s});
        mates.openForChosen();
    } else {
        mates.edit(u"mate-1"_s);
        if (state == CONTRADICTION)
            for (auto *box : mates.panel().findChildren<QCheckBox *>())
                if (box->objectName() == u"mateTogether"_s)
                    box->click();
    }
    if (!QTest::qWaitFor([&] { return !mates.isTrying() && !mode.work().isPreparing(); }))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-ASM-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{SEVERAL, CONTRADICTION};
    screen.open = openJoint;
    return screen;
}());

} // namespace
