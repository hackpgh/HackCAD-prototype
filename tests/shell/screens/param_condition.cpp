// The Condition row (SCR-PARAM-04): a bin whose magnet holes are only built when magnets is yes, opened again while magnets is no,
// so that the panel says "Off at the moment" and the step is grey in the history.
#include "screen_states.h"

#include "left_behind.h"
#include "parameters.h"
#include "project.h"
#include "start_window.h"
#include "timeline.h"
#include "viewport.h"

#include <QApplication>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

void openCondition(Opened &opened, const QString &) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"bit-bins"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Bin"})");
    addValue(project, "magnets", "yes", "yes_no");
    addValue(project, "lid", "yes", "yes_no");
    QString magnets;
    for (const auto &parameter : readParameters(project))
        if (parameter.name == u"magnets")
            magnets = parameter.id;
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":83.5,"depth":41.5,"distance":7})") ||
        !runCommand(project, "add_extrude", R"({"part":"part-1","width":6,"depth":6,"distance":2})") ||
        !runCommand(project, "add_pattern", R"({"part":"part-1","body":"extrude-2","items":"body","kind":"linear",)"
                                            R"("direction1":[0,1,0],"count1":4,"spacing1":10})") ||
        !runCommand(project, "rename_feature", R"({"feature":"pattern-1","name":"Magnet holes"})") ||
        !runCommand(project, "set_condition", R"({"feature":"pattern-1","parameter":")" + magnets.toUtf8() + R"(","value":true})") ||
        !runCommand(project, "edit_parameter", R"({"parameter":")" + magnets.toUtf8() + R"(","formula":"no"})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    window->findChild<Timeline *>()->edit(u"pattern-1"_s); // as Only when… on its menu does, without the focus
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-PARAM-04"_s;
    screen.needsGraphics = true;
    screen.open = openCondition;
    return screen;
}());

} // namespace
