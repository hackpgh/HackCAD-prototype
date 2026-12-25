// A box cut open along a plane that faces the front (SCR-SHELL-07): with the panel, and with the chip after Done.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "section_mode.h"
#include "start_window.h"
#include "viewport.h"

#include <QApplication>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString DONE = u"done"_s;

void openSection(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"Gridfinity bins"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Bin 2 x 1"})");
    runCommand(project, "add_extrude", R"({"part":"part-1","width":84,"depth":42,"distance":42})");
    if (!project.waitForRebuild() || !runCommand(project, "add_shell", R"({"part":"part-1","body":"extrude-1","faces":[],"wall":2})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving() && view.scene().bounds(); }))
        return;
    const auto bounds = *view.scene().bounds();
    view.setCamera({(bounds.low + bounds.high) * 0.5, -30, 30, 130, true});
    auto &mode = *window->findChild<SectionMode *>();
    mode.open();
    if (state == DONE)
        emit window->findChild<SectionPanel *>()->done();
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-SHELL-07"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{DONE};
    screen.open = openSection;
    return screen;
}());

} // namespace
