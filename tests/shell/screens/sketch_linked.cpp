// The chip and the banner of linked sketches (SCR-SKETCH-07): "Hole pattern" of Plate, linked into three parts, open for editing. "an instance"
// selects the linked sketch of Bracket, "menu" opens its menu, and in "source broken" the pattern cannot be solved any more.
#include "screen_states.h"

#include "../linked_holes.h"
#include "camera.h"
#include "model_tree.h"
#include "selection.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QMenu>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString INSTANCE = u"an instance"_s, MENU = u"menu"_s, BROKEN = u"source broken"_s;

void openLinked(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"empty"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    linked_holes::Blocks shop;
    if (!shop.make(project) || (state == BROKEN && (!shop.tieToWays(project) || !shop.breakWays(project))))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    window->frame().setWorkspace(WorkspaceFrame::Model);
    if (!project.waitForRebuild())
        return;
    const auto above = render::direction(render::StandardView::top);
    window->viewport().setCamera({{30, 30, 5}, above.azimuth, above.elevation, 110, false});
    const auto instance = shop.instances.first();
    if (state.isEmpty())
        window->frame().sketchMode().open(shop.source);
    else
        window->selection().set({render::Item{instance.toStdString(), render::Kind::body, 0}});
    if (!QTest::qWaitFor([&] { return !window->viewport().isMoving(); }))
        return;
    settleLayout();
    window->viewport().grab(); // the label of the sketch is placed while the view draws
    settleLayout();
    if (state == MENU)
        opened.popup = [window = window.get(), instance]() -> QWidget * {
            auto *menu = window->findChild<ModelTree *>()->rowMenu(instance);
            menu->popup(window->mapToGlobal(QPoint(180, 260)));
            return menu;
        };
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-SKETCH-07"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{INSTANCE, MENU, BROKEN};
    screen.pictureStates = QStringList{BROKEN};
    screen.open = openLinked;
    return screen;
}());

} // namespace
