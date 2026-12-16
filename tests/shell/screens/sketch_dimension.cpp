// The Dimension tool and the labels of sizes (SCR-SKETCH-04): the field for a value on its label, what is seen before that, the four
// angles between two lines, the looks of a label and its menu.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QtTest>

#include <cmath>
#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// As in the mockup: two lines that meet at 105 degrees, and beside them a wall whose thickness has a name, an edge and a hole.
void openDimension(Opened &opened, const QString &state) {
    const QByteArray shapes = R"({"id":"line-1","kind":"line","start":[-30,-20],"end":[30,-20]},
        {"id":"line-2","kind":"line","start":[-30,-20],"end":[-40.352761804100833,18.637033051562731]},
        {"id":"line-3","kind":"line","start":[20,20],"end":[60,20]},{"id":"line-4","kind":"line","start":[20,24],"end":[60,24]},
        {"id":"circle-5","kind":"circle","center":[65,-10],"radius":8}, {"id":"circle-6","kind":"circle","center":[0,30],"radius":6})";
    const QByteArray rules = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"start"},{"entity":"line-2","at":"start"}]},
        {"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"p-1","type":"parallel","refs":[{"entity":"line-3"},{"entity":"line-4"}]},
        {"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":60},
        {"id":"d-1","type":"diameter","refs":[{"entity":"circle-5"}],"value":16},
        {"id":"d-2","type":"radius","refs":[{"entity":"circle-6"}],"value":6,"driving":false})";
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"camera bracket"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Bracket"})");
    addParameter(project, "t", "4 mm");
    if (!runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + shapes + R"(],"constraints":[)" + rules + "]}"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    auto &mode = window->frame().sketchMode();
    mode.open(u"sketch-1"_s);
    if (!QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto send = [&](QEvent::Type type, const QPointF &at, Qt::MouseButton button, Qt::MouseButtons down) {
        QMouseEvent event(type, at, view.mapToGlobal(at), button, down, {});
        QApplication::sendEvent(&view, &event);
    };
    const auto move = [&](double x, double y) {
        const auto seen = view.camera().project(mode.sketch()->place.at({x, y}), {double(view.width()), double(view.height())}).at;
        send(QEvent::MouseMove, {seen.x, seen.y}, Qt::NoButton, Qt::NoButton);
        return QPointF(seen.x, seen.y);
    };
    const auto click = [&](double x, double y) {
        const auto at = move(x, y);
        send(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton);
    };
    const auto type = [&](const char *text) {
        for (; *text; ++text)
            QTest::keyClick(window->focusWidget(), *text);
    };
    mode.useTool(u"dimension"_s);
    click(30, 20);
    click(30, 24);
    click(10, 22);
    type("=t");
    QTest::keyClick(window->focusWidget(), Qt::Key_Return);
    if (state == u"dimension pointing") {
        click(0, 36);
        move(14, 44);
    } else {
        click(10, -20);
        click(-36, 2.3923);
        if (state == u"dimension angles") {
            move(-10, 0);
        } else {
            click(-10, 0);
            type("105");
            if (state == u"dimension placed") {
                QTest::keyClick(window->focusWidget(), Qt::Key_Return);
                mode.escape();
            }
        }
    }
    QCoreApplication::processEvents(); // the list makes room for the new rules
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-SKETCH-04"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"dimension pointing"_s, u"dimension angles"_s, u"dimension placed"_s};
    screen.pictureStates = screen.states;
    screen.open = openDimension;
    return screen;
}());

} // namespace
