// The tool Mark as machined (SCR-MACH-04): a plate with its top and its bore marked and the row of the bore under the pointer, and
// the tool just started, with nothing marked (S1).
#include "../core/marked_plate_commands.h"
#include "drawing_window.h"
#include "screen_states.h"

#include "left_behind.h"
#include "machined_mode.h"
#include "machined_panel.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
#include <QTreeWidget>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NOTHING = u"nothing marked"_s;

void openMachined(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"machining"_s, u"empty"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    for (const auto &command : marked::plate_with_bore())
        if (!runWritten(project, command))
            return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    view.setCamera(render::Camera{{30, 30, 10}, -60, 50, 110, false});
    settleLayout();
    window->tools().start(u"mark_machined"_s);
    auto *mode = window->findChild<MachinedMode *>();
    if (!mode)
        return;
    if (state != NOTHING) {
        for (const auto &point : {render::Vec3{50, 50, 20}, render::Vec3{30, 41, 18}}) {
            const auto at = view.camera().project(point, {double(view.width()), double(view.height())}).at;
            QTest::mouseClick(&view, Qt::LeftButton, {}, QPoint(int(at.x), int(at.y)));
            if (!project.waitForRebuild())
                return;
            QApplication::processEvents();
        }
        auto *list = mode->panel().findChild<QTreeWidget *>();
        if (!list || !QTest::qWaitFor([&] { return list->topLevelItemCount() == 2; }, 20000))
            return;
        settleLayout();
        QTest::mouseMove(list->viewport(), list->visualItemRect(list->topLevelItem(1)).center());
    }
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MACH-04"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NOTHING};
    screen.pictureStates = screen.states;
    screen.open = openMachined;
    return screen;
}());

} // namespace
