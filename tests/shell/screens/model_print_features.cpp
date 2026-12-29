// The tool Print features (SCR-MODEL-15) on the projects of viewport_print_features_test: a spring between a lever and its liner, as
// in the mockup. "snap" makes a snap fit between a lid and its box instead; "hinge" a living hinge between two shells; "diffuser"
// a diffuser for the window of a plate, before its edge is clicked.
#include "screen_states.h"

#include "print_feature_mode.h"
#include "print_feature_panel.h"
#include "print_scenes.h"
#include "project.h"
#include "selection.h"
#include "start_window.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "waiting.h"

#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QScrollArea>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

void openPrintFeatures(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    if (!print_scenes::printer(project))
        return;
    const bool made = state == u"snap" ? print_scenes::boxAndLid(project)
                      : state == u"hinge"    ? print_scenes::twoShells(project)
                      : state == u"diffuser" ? print_scenes::windowPlate(project)
                                             : print_scenes::linerAndLever(project, 45);
    if (!made)
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    view.setCamera({{30, 30, 25}, direction.azimuth, direction.elevation, 140, false});
    const char *const first = state == u"hinge" ? "extrude-1" : state == u"snap" ? "extrude-2" : "extrude-4";
    const char *const second = state == u"hinge" ? "extrude-2" : "extrude-1";
    if (state != u"diffuser") // a diffuser starts from the edge clicked in the tool
        window->selection().set({render::Item{.body = first, .kind = render::Kind::body, .number = 0},
                                 render::Item{.body = second, .kind = render::Kind::body, .number = 0}});
    window->tools().start(u"print_features"_s);
    QApplication::processEvents();
    auto *mode = window->findChild<PrintFeatureMode *>();
    if (!mode)
        return;
    mode->panel().setKind(state == u"hinge"      ? u"living_hinge"_s
                          : state == u"snap"     ? u"snap_fit"_s
                          : state == u"diffuser" ? u"diffuser"_s
                                                 : u"spring"_s);
    QApplication::processEvents();
    if (state.isEmpty()) { // the travel of the mockup
        auto *travel = mode->panel().travelField().line();
        travel->setFocus();
        travel->selectAll();
        QTest::keyClicks(travel, u"30 mm"_s);
    }
    // No field keeps the focus: one that has it shows its value below (SCR-PARAM-02.E3) only while its window is active, and the
    // test opens others beside it. E5 says why without it.
    // The panel from its top, as in the mockup: the typing above leaves it scrolled to the field.
    if (auto *make = window->findChild<QComboBox *>(u"printFeatureMake"_s)) {
        make->setFocus();
        for (auto *above = make->parentWidget(); above; above = above->parentWidget())
            if (auto *area = qobject_cast<QScrollArea *>(above)) {
                area->ensureWidgetVisible(make);
                break;
            }
    }
    QApplication::processEvents();
    if (!ghostsAnswered(*window))
        return;
    if (!mode->panel().problem().isEmpty())
        qWarning("SCR-MODEL-15 %s: %s", qPrintable(state), qPrintable(mode->panel().problem()));
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-15"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"snap"_s, u"hinge"_s, u"diffuser"_s};
    screen.open = openPrintFeatures;
    return screen;
}());

} // namespace
