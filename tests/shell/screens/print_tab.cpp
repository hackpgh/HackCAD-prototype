// The Print tab (SCR-PRINT-01) with the filaments of a Bambu P1S + AMS and three bodies on three of its slots, as in the mockup;
// "one slot" puts two colours on a Prusa MK4, which prints one at a time (S5).
#include "screen_states.h"

#include "print_scenes.h"
#include "project.h"
#include "sketch_command.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QApplication>
#include <QJsonObject>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString ONE_SLOT = u"one slot"_s;

bool filament(Project &project, int slot, const QString &material, const QString &colour) {
    return project.execute(commandText(u"set_filament"_s, {{u"slot"_s, slot}, {u"material"_s, material}, {u"colour"_s, colour}}, {}));
}

bool onSlot(Project &project, const QString &body, int slot) {
    return project.execute(commandText(u"set_slot"_s, {{u"body"_s, body}, {u"slot"_s, slot}}, {}));
}

void openPrintTab(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    print_scenes::Blocks blocks(project);
    const bool one = state == ONE_SLOT;
    if (!choosePrinter(project, *opened.settings, one ? u"prusa-mk4"_s : u"bambu-p1s-ams"_s) ||
        !runCommand(project, "create_part", R"({"name":"Toaster"})") || !blocks.add(0, 0, 60, 40, 30) || !blocks.add(70, 0, 30, 30, 8) ||
        !blocks.add(110, 0, 20, 20, 20))
        return;
    const bool coloured = one ? filament(project, 2, u"PLA"_s, u"#1C1C1C"_s) && onSlot(project, u"extrude-3"_s, 2)
                              : filament(project, 1, u"PLA"_s, u"#A8A9AD"_s) && filament(project, 2, u"PLA"_s, u"#F4F4F4"_s) &&
                                    filament(project, 3, u"PLA"_s, u"#1C1C1C"_s) && filament(project, 4, u"PETG"_s, u"#D9B97A"_s) &&
                                    onSlot(project, u"extrude-2"_s, 2) && onSlot(project, u"extrude-3"_s, 4);
    if (!coloured)
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Print);
    const auto direction = render::direction(render::StandardView::isometric);
    view.setCamera({{65, 20, 10}, direction.azimuth, direction.elevation, 150, false});
    QApplication::processEvents();
    QTest::qWait(100); // the slots asked for by the Print tab
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-PRINT-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{ONE_SLOT};
    screen.pictureStates = screen.states;
    screen.open = openPrintTab;
    return screen;
}());

} // namespace
