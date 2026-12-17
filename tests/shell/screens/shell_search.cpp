// The command search (SCR-SHELL-03): with the pop-over of what it finds, and of what it does not.
#include "screen_states.h"

#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "workspace_frame.h"

#include <QApplication>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString &state) {
    opened.project->create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->tools().build(u"edges"_s, [] {}, [] {}); // a later issue will; the mockup has it
    window->frame().setWorkspace(WorkspaceFrame::Drawing);
    opened.popup = [&frame = window->frame(), state] {
        frame.searchFor(state.isEmpty() ? u"fil"_s : u"qqq"_s);
        return QApplication::activePopupWidget();
    };
    opened.window = std::move(window);
}

const ScreenRegistration reg([] {
    ScreenSetup screen;
    screen.id = u"SCR-SHELL-03"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"no match"_s};
    screen.open = openState;
    return screen;
}());

} // namespace
