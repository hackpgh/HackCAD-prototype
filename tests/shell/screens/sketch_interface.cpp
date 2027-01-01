// The panel of the interface sketch of a joint (SCR-SKETCH-08): the two halves of a case, held by a fixed joint, with a ring drawn where they
// meet. "menu" is how it opens, "no shape" how it starts, and in "does not fit" the cut would go through the thin half.
#include "screen_states.h"

#include "../model.h"
#include "camera.h"
#include "interface_mode.h"
#include "mate_rows.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "value_field.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString MENU = u"menu"_s, NO_SHAPE = u"no shape"_s, NOT_FITTING = u"does not fit"_s;

QByteArray meetingFace(int part, const char *side) {
    const auto id = QByteArray::number(part), step = "extrude-" + id;
    return R"({"place":"inst-)" + id + R"(","on":"face","name":{"feature":")" + step + R"(","path":")" + step + "/region(line-1,line-2,line-3,line-4)/" + side + R"("}})";
}

bool makeHalves(Project &project, bool isThin) {
    return addBlock(project, 1, R"("width":80,"depth":50,"distance":20)") &&
           addBlock(project, 2, R"("width":80,"depth":50,"distance":)" + QByteArray(isThin ? "2" : "12")) &&
           runCommand(project, "rename_part", R"({"part":"part-1","name":"Front half"})") &&
           runCommand(project, "rename_part", R"({"part":"part-2","name":"Back half"})") &&
           runCommand(project, "insert_instance", R"({"part":"part-1"})") &&
           runCommand(project, "insert_instance", R"({"part":"part-2","at":[1,0,0,0,1,0,0,0,1,0,0,20]})") &&
           runCommand(project, "add_mate",
                      R"({"type":"fastened","name":"Halves","still":)" + meetingFace(1, "end") + R"(,"moving":)" + meetingFace(2, "start") + "}");
}

void openInterface(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"empty"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    if (!makeHalves(project, state == NOT_FITTING) || !project.waitForRebuild())
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &frame = window->frame();
    frame.setWorkspace(WorkspaceFrame::Assembly);
    if (!project.waitForRebuild())
        return;
    settleLayout();
    auto &joints = *window->findChild<MateRows *>();
    joints.rows().setCurrentRow(0);
    if (state == MENU) {
        opened.popup = [&joints]() -> QWidget * {
            auto *menu = joints.menu();
            menu->popup(joints.mapToGlobal(QPoint(40, 60)));
            return menu;
        };
        opened.window = std::move(window);
        return;
    }
    auto &mode = *frame.modes().find<InterfaceMode>();
    const std::unique_ptr<QMenu> menu(joints.menu());
    menu->findChild<QAction *>(u"SCR-SKETCH-08.E1"_s)->trigger();
    if (!mode.isInUse() || !frame.sketchMode().sketch())
        return;
    if (state != NO_SHAPE) {
        const auto sketch = frame.sketchMode().sketch()->id.toUtf8();
        for (const auto *radius : {"10", "14"})
            if (!runCommand(project, "draw_shape",
                            R"({"feature":")" + sketch + R"(","automatic":false,"shape":"circle","points":[[0,0],[)" + radius + ",0]]}"))
                return;
        auto *depth = window->findChild<ValueField *>(u"SCR-SKETCH-08.E5"_s)->line();
        depth->selectAll();
        QTest::keyClicks(depth, u"4"_s);
        if (!QTest::qWaitFor([&] { return state == NOT_FITTING ? mode.ghost().isFailed() : mode.ghost().isCurrent(); }, 20000))
            return;
    }
    if (!QTest::qWaitFor([&] { return !window->viewport().isMoving(); }))
        return;
    const auto corner = render::direction(render::StandardView::isometric);
    window->viewport().setCamera({{40, 25, 20}, corner.azimuth, corner.elevation, 120, false});
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-SKETCH-08"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{MENU, NO_SHAPE, NOT_FITTING};
    screen.pictureStates = QStringList{NO_SHAPE, NOT_FITTING};
    screen.open = openInterface;
    return screen;
}());

} // namespace
