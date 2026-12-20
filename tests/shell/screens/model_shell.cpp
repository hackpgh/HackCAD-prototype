// The tool Shell with the top of a box left open and two layers (SCR-MODEL-07): the panel in the properties, with the section and
// its sizes. "draft" has the tool Draft with the front face picked to lean.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "section_view.h"
#include "shell_mode.h"
#include "shell_panel.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
#include <QComboBox>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

void openShell(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Body"})");
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":80,"depth":50,"distance":30})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!project.waitForRebuild() || !QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const bool draft = state == u"draft";
    const auto direction = render::direction(draft ? render::StandardView::front : render::StandardView::top);
    view.setCamera({{40, 25, 15}, direction.azimuth, direction.elevation, 120, false});
    QApplication::processEvents();
    window->tools().start(draft ? u"draft"_s : u"shell"_s);
    QApplication::processEvents();
    auto *mode = window->findChild<ShellMode *>();
    if (!mode)
        return;
    const render::Vec3 face = draft ? render::Vec3{40, 0, 15} : render::Vec3{40, 25, 30};
    const auto seen = view.camera().project(face, {double(view.width()), double(view.height())}).at;
    QTest::mouseClick(&view, Qt::LeftButton, {}, QPoint(int(seen.x), int(seen.y)));
    QApplication::processEvents();
    if (!draft) {
        auto *layers = mode->panel().findChild<QWidget *>(u"SCR-MODEL-07.E4"_s)->findChild<QComboBox *>();
        layers->setCurrentIndex(layers->findData(2)); // as in the mockup: outer and liner
        QApplication::processEvents();
    }
    if (!QTest::qWaitFor([&] { return !mode->panel().section().isEmpty() || draft; }, 20000))
        return;
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-07"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"draft"_s};
    screen.open = openShell;
    return screen;
}());

} // namespace
