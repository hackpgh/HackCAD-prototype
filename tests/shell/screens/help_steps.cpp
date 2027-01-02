// The step card (SCR-HELP-02) over the fields of Joinery, in the whole window: a shelf in a side is picked, so the first step is done
// and the joint is the next one; and the one line of a tool with many steps that the member has learned (S2).
#include "screen_states.h"

#include "joinery_table.h"
#include "joint_mode.h"
#include "project.h"
#include "selection.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::board;

const QString LEARNED = u"learned"_s;

void openSteps(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // a member who has used nothing yet
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"bookshelf"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!board(project, 1, u"Side panel"_s, {0, 0, 0}, {0.75, 11, 30}) || !board(project, 2, u"Shelf"_s, {0.75, 0, 15}, {24, 11, 0.75}) ||
        !project.waitForRebuild())
        return;
    settleLayout();
    if (!QTest::qWaitFor([&] { return window->viewport().scene().find("extrude-2") != nullptr; }, 20000))
        return;
    window->viewport().zoomToFit();
    window->selection().set({render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0},
                             render::Item{.body = "extrude-2", .kind = render::Kind::body, .number = 0}});
    if (state == LEARNED) {
        opened.settings->addLearnedUse(u"hole_wizard"_s, 6);
        window->selection().clear();
        window->tools().start(u"hole_wizard"_s);
        settleLayout();
        opened.window = std::move(window);
        return;
    }
    window->tools().start(u"joinery"_s);
    settleLayout();
    const auto *mode = window->findChild<JointMode *>();
    if (!QTest::qWaitFor([&] { return mode->isCurrent() && !window->viewport().isMoving(); }, 20000))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-HELP-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{LEARNED};
    screen.pictureStates = screen.states;
    screen.open = openSteps;
    return screen;
}());

} // namespace
