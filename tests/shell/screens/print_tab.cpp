// The Print tab (SCR-PRINT-01) with the filaments of a Bambu P1S + AMS and three bodies on three of its slots, packed, as in the
// mockup; "one slot" puts two colours on a Prusa MK4, which prints one at a time (S5); "empty" has no body (S1), "too big" one that
// does not fit (S2), "overhangs" a table on its legs with Supports on (S3), and "out of date" a body made taller after packing (S4).
#include "screen_states.h"

#include "print_prep.h"
#include "print_scenes.h"
#include "project.h"
#include "sketch_command.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QAction>
#include <QApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QMenu>
#include <QToolButton>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString ONE_SLOT = u"one slot"_s, EMPTY = u"empty"_s, TOO_BIG = u"too big"_s, OVERHANGS = u"overhangs"_s, OUT_OF_DATE = u"out of date"_s;

bool filament(Project &project, int slot, const QString &material, const QString &colour) {
    return project.execute(commandText(u"set_filament"_s, {{u"slot"_s, slot}, {u"material"_s, material}, {u"colour"_s, colour}}, {}));
}

bool onSlot(Project &project, const QString &body, int slot) {
    return project.execute(commandText(u"set_slot"_s, {{u"body"_s, body}, {u"slot"_s, slot}}, {}));
}

/** The bodies of the state, on their slots; false when one could not be made. */
bool makeBodies(Project &project, const QString &state) {
    print_scenes::Blocks blocks(project);
    if (state == EMPTY)
        return true;
    if (!runCommand(project, "create_part", R"({"name":"Toaster"})"))
        return false;
    if (state == OVERHANGS) // a table on its legs
        return blocks.add(0, 0, 60, 60, 5, 20) && blocks.add(0, 0, 10, 10, 20, 0, "extrude-1") && blocks.add(50, 0, 10, 10, 20, 0, "extrude-1") &&
               blocks.add(0, 50, 10, 10, 20, 0, "extrude-1") && blocks.add(50, 50, 10, 10, 20, 0, "extrude-1") &&
               project.execute(commandText(u"set_orientation"_s, {{u"body"_s, u"extrude-1"_s}, {u"down"_s, QJsonArray{0, 0, -1}}}, {}));
    if (!blocks.add(0, 0, state == TOO_BIG ? 300 : 60, 40, 30) || !blocks.add(70, 0, 30, 30, 8) || !blocks.add(110, 0, 20, 20, 20))
        return false;
    if (state == ONE_SLOT)
        return filament(project, 2, u"PLA"_s, u"#1C1C1C"_s) && onSlot(project, u"extrude-3"_s, 2);
    return filament(project, 1, u"PLA"_s, u"#A8A9AD"_s) && filament(project, 2, u"PLA"_s, u"#F4F4F4"_s) &&
           filament(project, 3, u"PLA"_s, u"#1C1C1C"_s) && filament(project, 4, u"PETG"_s, u"#D9B97A"_s) &&
           onSlot(project, u"extrude-2"_s, 2) && onSlot(project, u"extrude-3"_s, 4);
}

/** Packs the plates with Pack ▸ Auto, as the member does, and waits for them. */
bool pack(StartWindow &window, Project &project) {
    auto *mode = window.findChild<PrintPrep *>();
    auto *autoPack = mode ? mode->packButton().menu()->findChild<QAction *>(u"packAuto"_s) : nullptr;
    if (!autoPack || !autoPack->isEnabled())
        return false;
    autoPack->trigger();
    return QTest::qWaitFor([&] { return !mode->isPacking() && !project.rebuild().isRunning; }, 15000);
}

void openPrintTab(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    const bool prusa = state == ONE_SLOT || state == EMPTY || state == TOO_BIG || state == OVERHANGS;
    if (!choosePrinter(project, *opened.settings, prusa ? u"prusa-mk4"_s : u"bambu-p1s-ams"_s) || !makeBodies(project, state))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Print);
    const auto direction = render::direction(render::StandardView::isometric);
    view.setCamera({{state == OVERHANGS ? 30.0 : 65.0, state == OVERHANGS ? 30.0 : 20.0, 10}, direction.azimuth, direction.elevation, 150, false});
    QApplication::processEvents();
    QTest::qWait(100); // the slots asked for by the Print tab
    if ((state.isEmpty() || state == ONE_SLOT || state == OUT_OF_DATE) && !pack(*window, project))
        return;
    if (state == OUT_OF_DATE && (!runCommand(project, "edit_extrude", R"({"feature":"extrude-1","distance":45})") || !project.waitForRebuild()))
        return;
    if (state == OVERHANGS) {
        window->selection().set({render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0}});
        auto &mode = *window->findChild<PrintPrep *>();
        mode.supportsButton().click();
        if (!QTest::qWaitFor([&] { return mode.supportsText().contains(u"Supports needed"_s); }, 15000)) // contains: screen_words_test marks the texts
            return;
    }
    QApplication::processEvents();
    QTest::qWait(100); // the plates and the marks drawn
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-PRINT-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{ONE_SLOT, EMPTY, TOO_BIG, OVERHANGS, OUT_OF_DATE};
    screen.pictureStates = screen.states;
    screen.open = openPrintTab;
    return screen;
}());

} // namespace
