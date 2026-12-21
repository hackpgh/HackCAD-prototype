// The dialog for the point that a sketch counts from (DLG-SKETCH-06), over a sketch that has one already.
#include "screen_states.h"
#include "sketch_window.h"

#include "left_behind.h"
#include "project.h"
#include "sketch_origin.h"
#include "start_window.h"
#include "viewport.h"

#include <QDialog>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// The outline of a board, 120 by 65 mm, that counts from a point inside it.
void openOrigin(Opened &opened, const QString &) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"pocket arcade"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Main board"})");
    auto window = openSketchWindow(opened, R"({"id":"line-1","kind":"line","start":[0,0],"end":[120,0]},
        {"id":"line-2","kind":"line","start":[120,0],"end":[120,65]},{"id":"line-3","kind":"line","start":[120,65],"end":[0,65]},
        {"id":"line-4","kind":"line","start":[0,65],"end":[0,0]})", "");
    if (!window || !runCommand(project, "set_origin", R"({"feature":"sketch-1","x":40,"y":25})"))
        return;
    opened.popup = [at = window.get()]() -> QWidget * {
        auto *origin = at->findChild<SketchOrigin *>();
        if (!origin)
            return nullptr;
        origin->ask(at->viewport().mapToGlobal(at->viewport().rect().center()));
        return at->findChild<QDialog *>(u"DLG-SKETCH-06"_s);
    };
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-SKETCH-06"_s;
    screen.needsGraphics = true;
    screen.open = openOrigin;
    return screen;
}());

} // namespace
