// The tool Split on a box (SCR-MODEL-10): the panel in the properties with a split through the middle and 3 pins. "enclosure" makes
// a two-part enclosure of the box instead; "lip" puts a lip on the split of a box that is already hollow; "lip_bodies" a lip between
// two hollow halves made by hand, both selected.
#include "screen_states.h"

#include "left_behind.h"
#include "print_scenes.h"
#include "project.h"
#include "selection.h"
#include "split_mode.h"
#include "split_panel.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QApplication>
#include <QComboBox>
#include <QtTest>

#include <memory>
#include <vector>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

void openSplit(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"split box"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    const bool bodies = state == u"lip_bodies";
    if (bodies && !print_scenes::twoHalves(project))
        return;
    if (!bodies && (!runCommand(project, "create_part", R"({"name":"Box"})") ||
                    !runCommand(project, "add_extrude", R"({"part":"part-1","width":80,"depth":50,"distance":30})")))
        return;
    if (state == u"lip" && (!runCommand(project, "add_shell", R"({"part":"part-1","body":"extrude-1","wall":2})") || // a lip needs a hollow body
                              !runCommand(project, "add_split", R"({"part":"part-1","body":"extrude-1","plane":"top","offset":15})")))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    view.setCamera({{40, 25, 15}, direction.azimuth, direction.elevation, 140, false});
    std::vector<render::Item> selected{render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0}};
    if (bodies)
        selected.push_back(render::Item{.body = "extrude-2", .kind = render::Kind::body, .number = 0});
    window->selection().set(selected);
    window->tools().start(u"split"_s);
    QApplication::processEvents();
    auto *mode = window->findChild<SplitMode *>();
    if (!mode)
        return;
    if (!state.isEmpty()) {
        auto *make = mode->panel().findChild<QComboBox *>(u"splitMake"_s);
        make->setCurrentIndex(make->findData(bodies ? u"lip"_s : state));
        QApplication::processEvents();
    }
    if (bodies) { // no split is there: the lip goes between the bodies
        auto *split = mode->panel().findChild<QWidget *>(u"SCR-MODEL-10.E9"_s)->findChild<QComboBox *>();
        split->setCurrentIndex(split->count() - 1);
        QApplication::processEvents();
    }
    if (!ghostsAnswered(*window))
        return;
    if (!mode->panel().problem().isEmpty())
        qWarning("SCR-MODEL-10 %s: %s", qPrintable(state), qPrintable(mode->panel().problem()));
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-10"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"enclosure"_s, u"lip"_s, u"lip_bodies"_s};
    screen.open = openSplit;
    return screen;
}());

} // namespace
