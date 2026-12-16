// The Parameters panel (SCR-PARAM-01), with notes, and with nothing in it.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "selection.h"
#include "settings.h"
#include "start_window.h"

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// The panel with the parameters as in its mockup; with too little in it, or with rows that have something to say.
void openParameters(Opened &opened, const QString &state) {
    opened.project->create(Project::Start{u"print3d"_s, u"bit-bins"_s, {}, {}});
    auto &project = *opened.project;
    if (state != u"nothing") {
        runCommand(project, "create_part", R"({"name":"Baseplate"})");
        runCommand(project, "create_part", R"({"name":"Bin"})");
        addValue(project, "grid", "42", "length", "System");
        addValue(project, "unit_h", "7", "length", "System");
        addValue(project, "units_x", "2", "number", "Bin");
        addValue(project, "wall", "1.2", "length", "Bin");
        addValue(project, "inner_w", "units_x * grid - 2 * wall", "length", {}, R"(,"part":"part-2")");
        // What a printer profile will give; the numbers are those of the mockup.
        runCommand(project, "set_printer", R"({"printer":{"id":"mk4","name":"Prusa MK4","values":{"slip":0.2,"press":0.05}}})");
        addValue(project, "length", "units_x * grid", "length", {}, R"(,"part":"part-1","exposed":true)");
        runCommand(project, "set_stock", R"({"part":"part-1","stock":{"id":"ply","name":"plywood 18 mm","values":{"thickness":18.2}}})");
        if (state == u"with notes") { // a part's value that hides the project's, and one that lost its printer
            addValue(project, "wall", "printer.slip * 4", "length", {}, R"(,"part":"part-1")");
            addValue(project, "rib_t", "wall * 2", "length", {}, R"(,"part":"part-1")");
            runCommand(project, "set_printer", "{}");
        }
        runCommand(project, "add_extrude", R"({"part":"part-2","width":"grid","depth":"grid","distance":"wall"})");
    }
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->tools().start(u"parameters"_s);
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-PARAM-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"with notes"_s, u"nothing"_s};
    screen.pictureStates = QStringList{u"with notes"_s, u"nothing"_s};
    screen.open = openParameters;
    return screen;
}());

} // namespace
