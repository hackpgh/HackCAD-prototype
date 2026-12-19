// Editing an earlier step (SCR-MODEL-04): a block with two pockets in five steps, the sketch of the first one open again, with the
// banner and the Used by strip.
#include "screen_states.h"

#include "left_behind.h"
#include "pocketed_block.h"
#include "project.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

using namespace pocketed;

void openEdit(Opened &opened, const QString &) {
    auto &project = *opened.project;
    project.create(Project::Start{u"machining"_s, u"pocketed block"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Block"})");
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":60,"depth":40,"distance":20})") ||
        !sketch(project, rectangle(6, 6, 14, 10)) || !sketch(project, rectangle(26, 6, 14, 10)) || !cut(project, "sketch-1", 4) ||
        !cut(project, "sketch-2", 6))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    window->frame().sketchMode().open(u"sketch-1"_s); // step 2 of 5, which the pocket of extrude-2 is built on
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-04"_s;
    screen.needsGraphics = true;
    screen.open = openEdit;
    return screen;
}());

} // namespace
