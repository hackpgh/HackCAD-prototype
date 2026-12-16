// The card about a rule that cannot hold beside the others (DLG-SKETCH-03), and the note about one that says nothing new.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QEnterEvent>
#include <QPushButton>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// As in the mockup: a rectangle whose halves are 30 wide, and then a width of 50; or a rule against several others.
void openConflict(Opened &opened, const QString &state) {
    const QByteArray shapes = R"({"id":"line-1","kind":"line","start":[-30,20],"end":[30,20]},{"id":"line-2","kind":"line","start":[30,20],"end":[30,-20]},
        {"id":"line-3","kind":"line","start":[30,-20],"end":[-30,-20]},{"id":"line-4","kind":"line","start":[-30,-20],"end":[-30,20]},
        {"id":"line-5","kind":"line","start":[0,-20],"end":[0,20],"construction":true})";
    const QByteArray rules = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},
        {"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},
        {"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},
        {"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]},
        {"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"v-2","type":"vertical","refs":[{"entity":"line-2"}]},
        {"id":"h-3","type":"horizontal","refs":[{"entity":"line-3"}]},{"id":"v-4","type":"vertical","refs":[{"entity":"line-4"}]},
        {"id":"o-1","type":"on","refs":[{"entity":"line-5","at":"end"},{"entity":"line-1"}]},{"id":"v-5","type":"vertical","refs":[{"entity":"line-5"}]},
        {"id":"w-1","type":"horizontal_distance","refs":[{"entity":"line-1","at":"start"},{"entity":"line-5","at":"end"}],"value":30},
        {"id":"w-2","type":"horizontal_distance","refs":[{"entity":"line-5","at":"end"},{"entity":"line-1","at":"end"}],"value":30})";
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"mill stand"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Cabinet"})");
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
    if (state == u"several rules go")
        mode.rules().add(u"horizontal"_s, {{u"line-2"_s, {}}});
    else if (state == u"a rule was dropped")
        mode.rules().add(u"horizontal"_s, {{u"line-1"_s, {}}});
    else
        mode.rules().add(u"length"_s, {{u"line-1"_s, {}}}, 50); // the Dimension tool will
    if (state == u"a way out is shown") {
        auto *button = view.findChild<QPushButton *>(u"DLG-SKETCH-03.E3"_s);
        QEnterEvent enter({5, 5}, {5, 5}, button->mapToGlobal(QPointF(5, 5)));
        QApplication::sendEvent(button, &enter);
    }
    QCoreApplication::processEvents(); // the list makes room for the new rule
    opened.window = std::move(window);
}

const ScreenRegistration card([] {
    ScreenSetup screen;
    screen.id = u"DLG-SKETCH-03"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"several rules go"_s, u"a way out is shown"_s, u"a rule was dropped"_s};
    screen.pictureStates = screen.states;
    screen.open = openConflict;
    return screen;
}());

} // namespace
