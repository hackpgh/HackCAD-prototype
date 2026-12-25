// The question of what to do with a sketch (DLG-SKETCH-05): the case's openings dropped on the open outline of the board, the pointer on
// Show as reference; and a sketch that is a reference already, which can only be added (S2).
#include "screen_states.h"
#include "sketch_window.h"

#include "left_behind.h"
#include "overlay_card.h"
#include "project.h"
#include "sketch_mode.h"
#include "sketch_overlays.h"
#include "start_window.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString REFUSED = u"shown already"_s;

void openQuestion(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"pocket arcade"_s, {}, {}});
    runCommand(project, "create_part", R"({"name":"Main board"})");
    auto window = openSketchWindow(opened, R"({"id":"line-1","kind":"line","start":[-60,-40],"end":[60,-40]},{"id":"line-2","kind":"line","start":[60,-40],"end":[60,40]},
        {"id":"line-3","kind":"line","start":[60,40],"end":[-60,40]},{"id":"line-4","kind":"line","start":[-60,40],"end":[-60,-40]})", {});
    if (!window || !runCommand(project, "create_part", R"({"name":"Case"})") ||
        !runCommand(project, "add_sketch", R"({"part":"part-2","entities":[{"id":"circle-1","kind":"circle","center":[-40,15],"radius":10},
            {"id":"circle-2","kind":"circle","center":[-40,-15],"radius":10}],"constraints":[]})") ||
        !runCommand(project, "rename_feature", R"({"feature":"sketch-2","name":"Case openings"})"))
        return;
    auto &overlays = window->frame().sketchMode().overlays();
    if (state == REFUSED && !overlays.take(u"sketch-2"_s, OverlayUse::reference))
        return;
    if (!overlays.ask(u"sketch-2"_s, QPoint(80, 60))) // a place that does not go with the size of the view
        return;
    if (state != REFUSED)
        overlays.preview(u"sketch-2"_s, OverlayUse::reference); // I1
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-SKETCH-05"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{REFUSED};
    screen.pictureStates = QStringList{REFUSED};
    screen.open = openQuestion;
    return screen;
}());

} // namespace
