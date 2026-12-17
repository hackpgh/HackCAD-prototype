// The model in its window while a step of it cannot be built (SCR-MODEL-01).
#include "screen_states.h"

#include "left_behind.h"
#include "start_window.h"

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString &state) {
    opened.project->create(Project::Start{u"print3d"_s, u"parts box"_s, {}, {}});
    addParameter(*opened.project, "lid", "12 mm");
    runCommand(*opened.project, "create_part", R"({"name":"Box"})");
    runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":80,"depth":50,"distance":30})");
    runCommand(*opened.project, "create_part", R"({"name":"Lid"})");
    runCommand(*opened.project, "add_extrude", R"({"part":"part-2","width":100,"depth":60,"distance":"lid"})");
    if (state == u"a step failed")
        runCommand(*opened.project, "edit_parameter", R"({"parameter":"parameter-1","formula":"-5 mm"})");
    opened.window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"a step failed"_s};
    screen.open = openState;
    return screen;
}());

} // namespace
