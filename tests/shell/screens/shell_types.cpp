// The dialog of the project types (DLG-SHELL-01).
#include "screen_states.h"

#include "project.h"
#include "project_types.h"
#include "settings.h"
#include "type_dialog.h"

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString &) {
    opened.project->create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {u"motion"_s}});
    opened.types = std::make_unique<ProjectTypes>(*opened.settings);
    opened.window = std::make_unique<TypeDialog>(*opened.project, *opened.types);
}

const ScreenRegistration reg([] {
    ScreenSetup screen;
    screen.id = u"DLG-SHELL-01"_s;
    screen.open = openState;
    return screen;
}());

} // namespace
