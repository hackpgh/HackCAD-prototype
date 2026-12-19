// The model in its window: the corner widget as a cube (SCR-SHELL-02) and the buttons of the view (SCR-SHELL-06, also with axes chosen,
// from below and with the ground grid off).
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "theme.h"
#include "viewport.h"

#include <QAbstractButton>
#include <QApplication>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString &state) {
    if (state == u"axes chosen"_s)
        opened.settings->setCornerWidget(CornerWidget::Axes);
    if (state == u"grid off"_s) // S7
        opened.settings->setShowsGrid(false);
    opened.project->create(Project::Start{u"woodworking"_s, u"bookshelf"_s, {}, {}});
    // Boards stand in for the mockups' models, which need sketches, joints and holes.
    runCommand(*opened.project, "create_part", R"({"name":"Shelf"})");
    runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":600,"depth":240,"distance":18})");
    runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":18,"depth":240,"distance":300})");
    opened.window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    if (state == u"bottom view"_s) {
        opened.window->resize(1440, 900);
        auto &view = static_cast<StartWindow &>(*opened.window).viewport();
        auto camera = view.camera();
        const auto from = render::direction(render::StandardView::bottom);
        camera.azimuth = from.azimuth;
        camera.elevation = from.elevation;
        view.setPlace({camera, true});
        opened.window->grab(); // lays the window out; what the view says of itself follows its picture
        QApplication::processEvents();
    }
}

const ScreenRegistration cube([] {
    ScreenSetup screen;
    screen.id = u"SCR-SHELL-02"_s;
    screen.needsGraphics = true;
    screen.open = openState;
    return screen;
}());

const ScreenRegistration buttons([] {
    ScreenSetup screen;
    screen.id = u"SCR-SHELL-06"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"axes chosen"_s, u"bottom view"_s, u"grid off"_s};
    screen.open = openState;
    screen.morePictures = [](const QString &state, const QString &name, const QDir &pictures) {
    if (state == u"bottom view"_s || state == u"grid off"_s)
        return;
    // with a button on, which no clause of its own describes
    for (const auto theme : {Theme::Light, Theme::Dark}) {
        useTheme(theme);
        const auto panning = openScreen(u"SCR-SHELL-06"_s, state);
        panning.window->findChild<QAbstractButton *>(u"SCR-SHELL-06.E9"_s)->click();
        pictureOf(panning).save(pictures.filePath(name + (theme == Theme::Light ? u" Pan on.png"_s : u" Pan on dark.png"_s)));
        const auto tilted = openScreen(u"SCR-SHELL-06"_s, state); // S5
        auto &view = static_cast<StartWindow &>(*tilted.window).viewport();
        auto camera = view.camera();
        camera.rotate(camera.back(), 35, camera.centre);
        view.setCamera(camera);
        pictureOf(tilted).save(pictures.filePath(name + (theme == Theme::Light ? u" tilted.png"_s : u" tilted dark.png"_s)));
    }
    useTheme(Theme::Light);
};
    return screen;
}());

} // namespace
