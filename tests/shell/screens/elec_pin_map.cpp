// The pin map (SCR-ELEC-07) in the whole window: the controls of an emulator after their preset, which added an ADC, a project
// without a controller (S1), a stick with no analog pin for it (S4), and two pins of one name (S5).
#include "circuit_screen.h"

#include "pin_map_mode.h"
#include "pin_map_panel.h"

#include <utility>

namespace {

using namespace Qt::StringLiterals;
using circuit_parts::insert;
using joinery_table::run;

const QString NO_CONTROLLER = u"no controller"_s, NO_ANALOG = u"no free pin"_s, CLASH = u"names clash"_s;

bool place(Project &project, const QString &library, double x, double y) {
    return run(project, u"place_on_board"_s, {{u"layout"_s, u"layout-1"_s}, {u"library"_s, library}, {u"x"_s, x}, {u"y"_s, y}});
}

bool controls(Project &project) {
    bool isDone = run(project, u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 200}, {u"height"_s, 120}, {u"corner"_s, 3}}) &&
                  place(project, u"raspberry-pi-zero-2-w"_s, 0, 0);
    for (int i = 0; i < 10; ++i)
        isDone = isDone && place(project, u"tactile-button"_s, -80 + 16 * i, 45);
    return isDone && place(project, u"analog-stick"_s, 70, -30);
}

bool lampAndBell(Project &project) {
    const auto assign = [&](const QString &pin, const QString &to) { return run(project, u"assign_pin"_s, {{u"pin"_s, pin}, {u"to"_s, to}}); };
    const auto name = [&](const QString &pin) { return run(project, u"name_pin"_s, {{u"pin"_s, pin}, {u"name"_s, u"LAMP"_s}}); };
    return insert(project, u"arduino-nano"_s) && insert(project, u"led-red"_s, 60) && insert(project, u"tactile-button"_s, 90) &&
           assign(u"D1.1"_s, u"U1.D9"_s) && assign(u"S1.1"_s, u"U1.D2"_s) && name(u"U1.D9"_s) && name(u"U1.D2"_s);
}

bool stickOnly(Project &project) { return insert(project, u"raspberry-pi-zero-2-w"_s) && insert(project, u"analog-stick"_s, 80); }
bool ledOnly(Project &project) { return insert(project, u"led-red"_s); }

void openPinMap(Opened &opened, const QString &state) {
    auto window = circuit_screen::open<PinMapMode>(
        opened, u"pin_map"_s, state == NO_CONTROLLER ? ledOnly : state == NO_ANALOG ? stickOnly : state == CLASH ? lampAndBell : controls);
    if (!window)
        return;
    auto &mode = *window->findChild<PinMapMode *>();
    if (state.isEmpty()) { // with the drawing of its board over the table
        window->tools().start(u"place_part"_s);
        window->tools().endActive();
        window->tools().start(u"pin_map"_s);
        circuit_screen::choosePreset(mode.presets(), u"SCR-ELEC-07.E2"_s, u"Emulator controls"_s);
    }
    if (!opened.project->waitForRebuild() || !circuit_screen::waitUntilRead(*window, mode))
        return;
    if (state == NO_ANALOG) {
        auto *part = mode.panel().findChild<QComboBox *>(u"pinPart"_s);
        const int index = part ? part->findText(u"stick"_s, Qt::MatchContains) : -1;
        if (index < 0)
            return;
        part->setCurrentIndex(index);
        emit part->activated(index);
        settleLayout();
    } else if (state != NO_CONTROLLER) {
        circuit_screen::selectRow(mode.table(), state == CLASH ? u"D9"_s : u"GPIO 5"_s);
    }
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-ELEC-07"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NO_CONTROLLER, NO_ANALOG, CLASH};
    screen.pictureStates = screen.states;
    screen.open = openPinMap;
    return screen;
}());

} // namespace
