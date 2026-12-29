// The status block in the corner of the 3D view (SCR-SHELL-08): the outline of the board, with two sketches of the case as references, and
// a board inside a case, which is see-through while the board is selected.
#include "screen_states.h"
#include "sketch_window.h"

#include "project.h"
#include "see_through.h"
#include "selection.h"
#include "sketch_mode.h"
#include "sketch_overlays.h"
#include "start_window.h"
#include "status_block.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QApplication>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString CLOSED = u"closed"_s, HIDDEN = u"a hidden reference"_s, LOST = u"a lost source"_s, SEE_THROUGH = u"a part in front"_s;

void openSeeThrough(Opened &opened) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"pocket arcade"_s, {}, {}});
    if (!runCommand(project, "create_part", R"({"name":"Main board"})") ||
        !runCommand(project, "add_extrude", R"({"part":"part-1","width":120,"depth":80,"distance":2})") ||
        !runCommand(project, "create_part", R"({"name":"Case"})") ||
        !runCommand(project, "add_extrude", R"({"part":"part-2","width":140,"depth":100,"distance":25})") || !project.waitForRebuild())
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    window->selection().set({render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0}});
    if (!QTest::qWaitFor([&] { return !window->viewport().inFront().empty(); }, 20000))
        return;
    auto &block = *window->findChild<StatusBlock *>();
    if (!block.isExpanded())
        block.pill().click();
    QApplication::processEvents();
    opened.window = std::move(window);
}

void openBlock(Opened &opened, const QString &state) {
    if (state == SEE_THROUGH)
        return openSeeThrough(opened);
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"pocket arcade"_s, {}, {}});
    runCommand(project, "create_part", R"({"name":"Main board"})");
    auto window = openSketchWindow(opened, R"({"id":"line-1","kind":"line","start":[-60,-40],"end":[60,-40]},{"id":"line-2","kind":"line","start":[60,-40],"end":[60,40]},
        {"id":"line-3","kind":"line","start":[60,40],"end":[-60,40]},{"id":"line-4","kind":"line","start":[-60,40],"end":[-60,-40]})", {});
    if (!window || !runCommand(project, "create_part", R"({"name":"Case, front shell"})") ||
        !runCommand(project, "add_sketch", R"({"part":"part-2","entities":[{"id":"circle-1","kind":"circle","center":[-40,15],"radius":10},
            {"id":"circle-2","kind":"circle","center":[-40,-15],"radius":10}],"constraints":[]})") ||
        !runCommand(project, "rename_feature", R"({"feature":"sketch-2","name":"Case openings"})") ||
        !runCommand(project, "add_sketch", R"({"part":"part-2","entities":[{"id":"circle-1","kind":"circle","center":[30,15],"radius":6},
            {"id":"circle-2","kind":"circle","center":[45,0],"radius":6}],"constraints":[]})") ||
        !runCommand(project, "rename_feature", R"({"feature":"sketch-3","name":"Button grid"})"))
        return;
    auto &overlays = window->frame().sketchMode().overlays();
    if (!overlays.take(u"sketch-2"_s, OverlayUse::reference) || !overlays.take(u"sketch-3"_s, OverlayUse::reference))
        return;
    if (state == LOST && !runCommand(project, "delete_feature", R"({"feature":"sketch-3"})"))
        return;
    if (state == HIDDEN)
        overlays.setHidden(window->frame().sketchMode().sketch()->overlays.front().id, true);
    QApplication::processEvents();
    auto &block = *window->findChild<StatusBlock *>();
    if (block.isExpanded() != (state != CLOSED))
        block.pill().click();
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-SHELL-08"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{CLOSED, HIDDEN, LOST, SEE_THROUGH};
    screen.pictureStates = QStringList{CLOSED, HIDDEN, LOST, SEE_THROUGH};
    screen.open = openBlock;
    return screen;
}());

} // namespace
