// The Corners panel (SCR-SKETCH-03): the corners of a rectangle in two groups, as in the mockup; two corners chosen; a size too large for
// its side; and an outline that is not closed.
#include "screen_states.h"
#include "sketch_window.h"

#include "left_behind.h"
#include "project.h"
#include "sketch_corners.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// The case of a pocket arcade, 240 by 105 mm: its top corners r_corner, its bottom ones r_grip; or three sides of it, not closed.
void openCorners(Opened &opened, const QString &state) {
    const bool open = state == u"open shape";
    const QByteArray sides = R"({"id":"line-1","kind":"line","start":[-120,-30],"end":[120,-30]},
        {"id":"line-2","kind":"line","start":[120,-30],"end":[120,75]},{"id":"line-3","kind":"line","start":[120,75],"end":[-120,75]})";
    const QByteArray last = R"(,{"id":"line-4","kind":"line","start":[-120,75],"end":[-120,-30]})";
    const QByteArray joints = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},
        {"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},
        {"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"v-2","type":"vertical","refs":[{"entity":"line-2"}]},
        {"id":"h-3","type":"horizontal","refs":[{"entity":"line-3"}]})";
    const QByteArray closing = R"(,{"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},
        {"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]},
        {"id":"v-4","type":"vertical","refs":[{"entity":"line-4"}]})";
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"pocket arcade"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Case"})");
    addParameter(project, "r_corner", "12 mm");
    addParameter(project, "r_grip", "30 mm");
    auto window = openSketchWindow(opened, open ? sides : sides + last, open ? joints : joints + closing);
    if (!window)
        return;
    if (!open) {
        runCommand(project, "set_corners", R"({"feature":"sketch-1","entity":"line-1","preset":"top_bottom","value":"r_corner"})");
        runCommand(project, "set_corners", R"({"feature":"sketch-1","entity":"line-1","group":"B","value":"r_grip"})");
    }
    auto &view = window->viewport();
    auto &mode = window->frame().sketchMode();
    const auto seen = view.camera().project(mode.sketch()->place.at({0, -30}), {double(view.width()), double(view.height())}).at;
    for (const auto type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) { // the bottom side selects the shape
        QMouseEvent event(type, QPointF(seen.x, seen.y), view.mapToGlobal(QPointF(seen.x, seen.y)), Qt::LeftButton,
                          type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, {});
        QApplication::sendEvent(&view, &event);
    }
    auto &corners = mode.corners();
    if (state == u"two corners chosen") {
        corners.choose(0, false);
        corners.choose(3, true);
    }
    if (state == u"too large")
        corners.setSize(u"A"_s, u"80"_s, {}); // with the 30 of B more than the 105 of a side
    settleLayout(); // the rows of new groups
    opened.window = std::move(window);
}

const ScreenRegistration panel([] {
    ScreenSetup screen;
    screen.id = u"SCR-SKETCH-03"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"two corners chosen"_s, u"too large"_s, u"open shape"_s};
    screen.pictureStates = QStringList{u"too large"_s, u"open shape"_s};
    screen.open = openCorners;
    return screen;
}());

} // namespace
