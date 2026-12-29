// The rules of a sketch: the list (SCR-SKETCH-02) and the picker of rules for what is selected (DLG-SKETCH-02).
#include "screen_states.h"
#include "sketch_window.h"

#include "left_behind.h"
#include "project.h"
#include "sketch_constrain.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QMenu>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// Four edges of a pod with a hole in it, and as many rules as the state has: the list of them, or the picker of rules for what is selected.
void openRules(Opened &opened, const QString &state, bool picking) {
    const QByteArray shapes = R"({"id":"line-1","kind":"line","start":[-60,-40],"end":[60,-40]},{"id":"line-2","kind":"line","start":[60,-40],"end":[60,40]},
        {"id":"line-3","kind":"line","start":[60,40],"end":[-60,40]},{"id":"line-4","kind":"line","start":[-60,40],"end":[-60,-40]},
        {"id":"circle-1","kind":"circle","center":[-25,12],"radius":12})";
    const QByteArray corners = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},
        {"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},
        {"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},
        {"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]},
        {"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"v-2","type":"vertical","refs":[{"entity":"line-2"}]},
        {"id":"h-3","type":"horizontal","refs":[{"entity":"line-3"}]},{"id":"v-4","type":"vertical","refs":[{"entity":"line-4"}]},
        {"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":120})";
    const QByteArray height = R"(,{"id":"w-2","type":"length","refs":[{"entity":"line-2"}],"value":80})";
    const QByteArray measured = R"(,{"id":"w-2","type":"length","refs":[{"entity":"line-2"}],"value":80,"driving":false})";
    const QByteArray held = R"(,{"id":"k-1","type":"lock","refs":[{"entity":"line-1","at":"start"}],"locked":[-60,-40]},
        {"id":"d-1","type":"radius","refs":[{"entity":"circle-1"}],"value":12},{"id":"k-2","type":"lock","refs":[{"entity":"circle-1","at":"center"}],"locked":[-25,12]})";
    const QByteArray other = R"(,{"id":"w-3","type":"length","refs":[{"entity":"line-1"}],"value":100})";
    const QByteArray rules = picking || state == u"no rules"     ? QByteArray()
                             : state == u"everything is held"    ? corners + height + held
                             : state == u"rules that disagree"   ? corners + height + other
                                                                 : corners + measured;
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"mill stand"_s, {}, {}});
    runCommand(project, "create_part", R"({"name":"Cabinet"})");
    auto window = openSketchWindow(opened, shapes, rules);
    if (!window)
        return;
    auto &view = window->viewport();
    auto &mode = window->frame().sketchMode();
    const auto at = [&](double x, double y) {
        const auto seen = view.camera().project(mode.sketch()->place.at({x, y}), {double(view.width()), double(view.height())}).at;
        return QPointF(seen.x, seen.y);
    };
    const auto pick = [&](double x, double y, Qt::KeyboardModifiers keys = {}) {
        for (const auto type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) {
            QMouseEvent event(type, at(x, y), view.mapToGlobal(at(x, y)), Qt::LeftButton, type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, keys);
            QApplication::sendEvent(&view, &event);
        }
    };
    if (state == u"nothing for the selection")
        pick(-13, 12);
    if (state == u"a polygon" || state == u"a polygon held by a rule") { // a hexagon in the pod, selected by its sides (E8, S8)
        runCommand(project, "draw_shape", R"({"feature":"sketch-1","shape":"polygon","points":[[25,5],[35,5]],"sides":6})");
        if (state != u"a polygon")
            runCommand(project, "add_rule", R"({"feature":"sketch-1","type":"horizontal","items":[{"entity":"line-6"}]})");
        mode.corners().selectShape({u"line-6"_s});
    }
    if (state == u"a pattern") { // the hole twice more in a row, selected (E10)
        runCommand(project, "add_sketch_pattern", R"({"feature":"sketch-1","entities":["circle-1"],"count":3,"spacing":30})");
        mode.corners().selectShape({u"circle-1"_s});
    }
    if (state == u"a reference") { // the openings of the case, shown in the pod (E9)
        runCommand(project, "add_sketch", R"({"part":"part-1","entities":[{"id":"circle-1","kind":"circle","center":[30,10],"radius":8}],"constraints":[]})");
        runCommand(project, "rename_feature", R"({"feature":"sketch-2","name":"Case openings"})");
        runCommand(project, "show_overlay", R"({"feature":"sketch-1","sketch":"sketch-2"})");
        QApplication::processEvents(); // the row of the panel is shown with the next events
    }
    if (!picking && state.isEmpty()) // as in the mockup: one mark is hidden
        runCommand(project, "hide_rules", R"({"feature":"sketch-1","rules":["v-4"],"hidden":true})");
    if (picking && state != u"the menu") {
        const bool none = state == u"nothing fits"; // two corners and a circle
        none ? pick(60, -40) : pick(20, -40);
        none ? pick(60, 40, Qt::ShiftModifier) : pick(60, 10, Qt::ShiftModifier);
        if (none)
            pick(-13, 12, Qt::ShiftModifier);
        opened.popup = [&mode, &view]() -> QWidget * {
            if (!QApplication::activePopupWidget())
                mode.constrain().pickAt(view.mapToGlobal(QPoint(view.width() / 2 - 60, view.height() / 2 - 60)));
            return QApplication::activePopupWidget();
        };
    }
    if (picking && state == u"the menu") {
        pick(20, -40);
        pick(60, 10, Qt::ShiftModifier);
        opened.popup = [at = window.get()]() -> QWidget * {
            auto *menu = at->findChild<QMenu *>(u"DLG-SKETCH-02.E2"_s);
            menu->popup(at->mapToGlobal(QPoint(at->width() / 2, 120)));
            return menu;
        };
    }
    opened.window = std::move(window);
}

const ScreenRegistration list([] {
    ScreenSetup screen;
    screen.id = u"SCR-SKETCH-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"no rules"_s, u"nothing for the selection"_s, u"everything is held"_s, u"rules that disagree"_s, u"a polygon"_s, u"a polygon held by a rule"_s, u"a reference"_s, u"a pattern"_s};
    screen.pictureStates = QStringList{u"no rules"_s, u"nothing for the selection"_s, u"everything is held"_s, u"rules that disagree"_s, u"a polygon held by a rule"_s};
    screen.open = [](Opened &opened, const QString &state) { openRules(opened, state, false); };
    return screen;
}());

const ScreenRegistration picker([] {
    ScreenSetup screen;
    screen.id = u"DLG-SKETCH-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"nothing fits"_s, u"the menu"_s};
    screen.pictureStates = QStringList{u"nothing fits"_s};
    screen.open = [](Opened &opened, const QString &state) { openRules(opened, state, true); };
    return screen;
}());

} // namespace
