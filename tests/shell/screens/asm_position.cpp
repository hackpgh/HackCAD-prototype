// The Position panel (SCR-ASM-04): a display centred on the window of a front shell, 10 mm from its left edge and not turned, a D-pad that slides and two
// loose parts. "kinds" shows all constraints for the display, "contradiction" a distance that the centring does not allow, "lost" the
// display after its window was deleted.
#include "screen_states.h"

#include "../model.h"
#include "assembly_mode.h"
#include "assembly_work.h"
#include "position_mode.h"
#include "position_panel.h"
#include "project.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QLineEdit>
#include <QPushButton>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString KINDS = u"kinds"_s, CONTRADICTION = u"contradiction"_s, LOST = u"lost"_s;

// The upper left edge of a block.
QByteArray leftEdge(const char *place, int part) {
    const auto step = "extrude-" + QByteArray::number(part);
    return R"({"place":")" + QByteArray(place) + R"(","on":"edge","name":{"feature":")" + step + R"(","path":")" + step + "/line-4/side+" + step +
           R"(/region(line-1,line-2,line-3,line-4)/end"}})";
}

bool makeParts(Project &project) {
    const auto part = [&project](int number, const char *name, const char *size, const char *at) {
        const auto id = QByteArray::number(number);
        return addBlock(project, number, size) && runCommand(project, "rename_part", R"({"part":"part-)" + id + R"(","name":")" + name + "\"}") &&
               runCommand(project, "insert_instance", R"({"part":"part-)" + id + R"(","at":[1,0,0,0,1,0,0,0,1,)" + at + "]}");
    };
    return part(1, "Front shell", R"("width":120,"depth":60,"distance":3)", "0,0,0") &&
           part(2, "Display", R"("width":100,"depth":44,"distance":4)", "0,70,3") && part(3, "D-pad", R"("width":10,"depth":10,"distance":5)", "2,8,3") &&
           part(4, "Pi Zero", R"("width":65,"depth":30,"distance":5)", "0,-40,0") && part(5, "LiPo", R"("width":40,"depth":30,"distance":6)", "75,-40,0") &&
           runCommand(project, "add_sketch",
                      R"({"part":"part-1","attachment":{"plane":"top","offset":3},"entities":[)"
                      R"({"id":"line-1","kind":"line","start":[25,10],"end":[95,10]},{"id":"line-2","kind":"line","start":[95,10],"end":[95,50]},)"
                      R"({"id":"line-3","kind":"line","start":[95,50],"end":[25,50]},{"id":"line-4","kind":"line","start":[25,50],"end":[25,10]}],"constraints":[]})") &&
           runCommand(project, "add_extrude",
                      R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":10,"operation":"cut","body":"extrude-1","reverse":true})") &&
           runCommand(project, "rename_feature", R"({"feature":"extrude-6","name":"Screen window"})");
}

bool addRules(Project &project) {
    const auto shell = leftEdge("inst-1", 1);
    return runCommand(project, "add_placing",
                      R"({"kind":"centre","ends":[{"place":"inst-2"},{"place":"inst-1","on":"edge","opening":true,"name":{"feature":"extrude-1","path":)"
                      R"("extrude-1/region(line-1,line-2,line-3,line-4)/end+extrude-6/line-1/side"}}]})") &&
           runCommand(project, "add_placing", R"({"kind":"angle","ends":[)" + leftEdge("inst-2", 2) + "," + shell + R"(],"value":0})") &&
           runCommand(project, "add_placing", R"({"kind":"distance","ends":[)" + leftEdge("inst-2", 2) + "," + shell + R"(],"value":10})") &&
           runCommand(project, "add_placing", R"({"kind":"distance","ends":[)" + leftEdge("inst-3", 3) + "," + shell + R"(],"value":4})");
}

void openPosition(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"empty"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    if (!makeParts(project) || !project.waitForRebuild() || !addRules(project))
        return;
    if (state == LOST && !runCommand(project, "delete_feature", R"({"feature":"extrude-6"})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &frame = *window->findChild<WorkspaceFrame *>();
    frame.setWorkspace(WorkspaceFrame::Assembly);
    if (!project.waitForRebuild())
        return;
    window->viewport().setCamera({{60, 15, 0}, 0, 90, 230, false});
    auto &mode = *frame.modes().find<AssemblyMode>();
    auto &position = mode.position();
    const auto isReady = [&] { return QTest::qWaitFor([&] { return !position.isTrying() && !mode.work().isPreparing(); }); };
    mode.work().choose({u"inst-2"_s});
    position.open();
    if (!isReady())
        return;
    const auto press = [&position](const QString &name) {
        auto *button = position.panel().findChild<QPushButton *>(name);
        if (button)
            button->click();
        return button != nullptr;
    };
    if (state == LOST) {
        if (!QTest::qWaitFor([&] { return position.panel().findChild<QPushButton *>(u"positionAgain-placing-1"_s) != nullptr; }))
            return;
    } else if (!press(state == KINDS ? u"positionAll"_s : u"positionEdit-placing-3"_s)) {
        return;
    }
    if (state == CONTRADICTION) {
        auto *line = position.panel().findChild<QWidget *>(u"positionLength"_s)->findChild<QLineEdit *>();
        line->selectAll();
        QTest::keyClicks(line, u"12"_s);
        if (!isReady() || !press(u"positionOk"_s))
            return;
    }
    if (!isReady())
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-ASM-04"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{KINDS, CONTRADICTION, LOST};
    screen.pictureStates = QStringList{LOST};
    screen.open = openPosition;
    return screen;
}());

} // namespace
