// The card that says what a step lost (DLG-MODEL-01), in the window, as it opens from the banner or the status bar.
#include "screen_states.h"

#include "broken_project.h"
#include "repair_mode.h"
#include "start_window.h"

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

// An edge that a shape follows was made by a block that is gone; or its line was drawn again, and one edge is much like it.
void openState(Opened &opened, const QString &state) {
    opened.project->create(Project::Start{u"print3d"_s, u"parts box"_s, {}, {}});
    if (!loseTheEdge(*opened.project, state == u"matched by likeness"))
        return;
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    window->findChild<RepairMode *>()->open();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-MODEL-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"matched by likeness"_s};
    screen.open = openState;
    return screen;
}());

} // namespace
