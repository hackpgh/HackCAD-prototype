// The Drawing workspace (SCR-DRAW-01): a sheet of a block in third angle with its front view chosen, a project without sheets,
// and a sheet whose part was deleted, which keeps its lines.
#include "screen_states.h"

#include "drawing_mode.h"
#include "drawing_page.h"
#include "left_behind.h"
#include "project.h"
#include "sheet_paper.h"
#include "start_window.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NO_SHEETS = u"no sheets"_s, DELETED = u"part deleted"_s;

void openDrawing(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"bracket"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    if (!runCommand(project, "create_part", R"({"name":"Bracket"})") ||
        !runCommand(project, "add_extrude", R"({"part":"part-1","width":60,"depth":30,"distance":20})") || !project.waitForRebuild())
        return;
    if (state != NO_SHEETS &&
        !runCommand(project, "add_sheet",
                    R"({"parts":["part-1"],"size":"A4","projection":"third","layout":"plain","scale":1,)"
                    R"("views":[{"kind":"front","x":90,"y":90},{"kind":"top","x":90,"y":150},{"kind":"right","x":170,"y":90},)"
                    R"({"kind":"iso","x":220,"y":160}],"date":"2026-12-22"})"))
        return;
    if (state == DELETED && !runCommand(project, "delete_part", R"({"part":"part-1"})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    window->frame().setWorkspace(WorkspaceFrame::Drawing);
    auto *page = window->frame().modes().find<DrawingMode>()->page();
    if (!page || !QTest::qWaitFor([page] { return !page->isReading(); }, 20000))
        return;
    if (state.isEmpty())
        page->paper().select(u"front"_s);
    QApplication::processEvents();
    QTest::qWait(200);
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-DRAW-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NO_SHEETS, DELETED};
    screen.pictureStates = screen.states;
    screen.open = openDrawing;
    return screen;
}());

} // namespace
