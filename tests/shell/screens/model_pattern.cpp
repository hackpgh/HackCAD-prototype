// The tool Pattern on a body named Cell (SCR-MODEL-11): a grid of 3 by 2 in the properties, before Enter, as the mockup has it.
// "circular" has the kind Circular; "mirror" is the tool Mirror on the same body; "combine" the tool Combine with a post on it.
#include "screen_states.h"

#include "left_behind.h"
#include "pattern_mode.h"
#include "pattern_panel.h"
#include "project.h"
#include "selection.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QtTest>

#include <memory>
#include <utility>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_s;

void openPattern(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"bit-bins"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Baseplate"})");
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":42,"depth":42,"distance":7})") ||
        !runCommand(project, "rename_feature", R"({"feature":"extrude-1","name":"Cell"})"))
        return;
    if (state == u"combine" && !runCommand(project, "add_extrude", R"({"part":"part-1","width":10,"depth":10,"distance":20})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    std::vector<render::Item> picked{render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0}};
    if (state == u"combine")
        picked.push_back(render::Item{.body = "extrude-2", .kind = render::Kind::body, .number = 0});
    window->selection().set(std::move(picked));
    QApplication::processEvents();
    const auto tool = state == u"mirror" ? u"mirror"_s : state == u"combine" ? u"combine"_s : u"pattern"_s;
    window->tools().start(tool); // as P does, with the cell selected
    QApplication::processEvents();
    auto *pattern = window->findChild<PatternMode *>();
    if (!pattern)
        return;
    auto &panel = pattern->panel();
    if (state == u"circular") {
        panel.kinds().setCurrentIndex(panel.kinds().findData(u"circular"_s));
    } else if (state.isEmpty()) {
        panel.secondDirection().setChecked(true);
    }
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-11"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"circular"_s, u"mirror"_s, u"combine"_s};
    screen.open = openPattern;
    return screen;
}());

} // namespace
