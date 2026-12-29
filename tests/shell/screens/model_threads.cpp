// The standard sizes of the tool Hole (SCR-MACH-03) in a plate 12 mm thick, with one place clicked: a counterbore for an M5 socket head
// screw as in the mockup, a thread whose drill comes out below (S1), a head size of one's own (S2) and a countersink in inches.
#include "screen_states.h"

#include "hole_mode.h"
#include "hole_panel.h"
#include "left_behind.h"
#include "preview_ghost.h"
#include "project.h"
#include "start_window.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "waiting.h"

#include <QApplication>
#include <QLineEdit>
#include <QPushButton>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString COMES_OUT = u"drill comes out"_s, OWN_SIZE = u"own size"_s, INCHES = u"countersunk in inches"_s;

void openThreads(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"machining"_s, u"empty"_s, {}, {}});
    runCommand(project, "set_units", state == INCHES ? R"({"units":"in_decimals"})" : R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Plate"})");
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":80,"depth":50,"distance":12})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto direction = render::direction(render::StandardView::top);
    view.setCamera(render::Camera{{40, 25, 12}, direction.azimuth, direction.elevation, 90, false});
    QApplication::processEvents();
    window->tools().start(u"hole"_s);
    QApplication::processEvents();
    auto *hole = window->findChild<HoleMode *>();
    if (!hole)
        return;
    auto &panel = hole->panel();
    panel.setKind(state == COMES_OUT ? u"tapped"_s : state == INCHES ? u"countersink"_s : u"counterbore"_s);
    if (state != INCHES)
        panel.setSize(u"M5"_s);
    const auto seen = view.camera().project(render::Vec3{30, 25, 12}, {double(view.width()), double(view.height())}).at;
    QTest::mouseClick(&view, Qt::LeftButton, {}, QPoint(int(seen.x), int(seen.y)));
    if (state == OWN_SIZE) {
        auto *head = panel.sizeField(u"head"_s).line();
        head->setFocus();
        head->selectAll();
        QTest::keyClicks(head, u"11"_s);
    }
    const auto *ghost = hole->findChild<PreviewGhost *>();
    const auto *through = panel.findChild<QWidget *>(u"holeMakeThrough"_s);
    if (!QTest::qWaitFor([&] { return ghost->isCurrent() && ghost->body() && through->isHidden() == (state != COMES_OUT); }, 20000))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MACH-03"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{COMES_OUT, OWN_SIZE, INCHES};
    screen.pictureStates = screen.states;
    screen.open = openThreads;
    return screen;
}());

} // namespace
