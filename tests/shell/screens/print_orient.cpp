// Compare orientations (SCR-PRINT-02): a block standing on its small end on a Prusa MK4, with Orient open on it and its cards shown,
// the recommended one marked.
#include "screen_states.h"

#include "orient_panel.h"
#include "print_prep.h"
#include "print_scenes.h"
#include "project.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QApplication>
#include <QToolButton>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

void openOrient(Opened &opened, const QString &) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"bracket"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    print_scenes::Blocks blocks(project);
    if (!choosePrinter(project, *opened.settings, u"prusa-mk4"_s) || !runCommand(project, "create_part", R"({"name":"Bracket"})") ||
        !blocks.add(0, 0, 40, 20, 60))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Print);
    const auto direction = render::direction(render::StandardView::isometric);
    view.setCamera({{20, 10, 30}, direction.azimuth, direction.elevation, 160, false});
    window->selection().set({render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0}});
    QApplication::processEvents();
    auto &mode = *window->findChild<PrintPrep *>();
    mode.orientButton().click();
    auto &panel = mode.orientPanel();
    if (!QTest::qWaitFor([&] { return panel.isOpen() && !panel.isComparing() && !panel.cards().isEmpty(); }, 15000))
        return;
    QApplication::processEvents();
    QTest::qWait(100); // the cards laid out
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-PRINT-02"_s;
    screen.needsGraphics = true;
    screen.open = openOrient;
    return screen;
}());

} // namespace
