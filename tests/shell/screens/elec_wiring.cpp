// The wiring list (SCR-ELEC-06) in the whole window: seven connections of a lamp with a motor and one of them chosen, a project
// without a connection (S1), a preset with a part missing (S2), a pasted pin list with a wrong line (S3), and a cable that a joint moves (S4).
#include "circuit_screen.h"
#include "safety_bench.h"

#include "wiring_mode.h"

#include <QClipboard>
#include <QGuiApplication>

#include <utility>

namespace {

using namespace Qt::StringLiterals;
using circuit_parts::insert;
using joinery_table::run;

const QString EMPTY = u"empty"_s, INCOMPLETE = u"preset incomplete"_s, PASTED = u"paste problems"_s, MOVING = u"one end moves"_s;

bool connect(Project &project, const QString &from, const QString &to) {
    return run(project, u"connect_wire"_s, {{u"from"_s, from}, {u"to"_s, to}});
}

bool parts(Project &project) {
    return insert(project, u"esp32-c3-devkitm-1"_s) && insert(project, u"ws2812b-strip"_s, 0, 70) && insert(project, u"drv8833-driver"_s, 60) &&
           insert(project, u"gear-motor-n20"_s, 110);
}

bool lamp(Project &project) {
    return parts(project) && connect(project, u"LS1.DIN"_s, u"U1.GPIO8"_s) && connect(project, u"LS1.5V"_s, u"U1.5V_1"_s) &&
           connect(project, u"LS1.GND"_s, u"U1.GND1"_s) && connect(project, u"U2.AIN1"_s, u"U1.GPIO4"_s) && connect(project, u"U2.AIN2"_s, u"U1.GPIO5"_s) &&
           connect(project, u"U2.AOUT1"_s, u"M1.1"_s) && connect(project, u"U2.AOUT2"_s, u"M1.2"_s) &&
           run(project, u"set_wire_length"_s, {{u"from"_s, u"LS1.DIN"_s}, {u"to"_s, u"U1.GPIO8"_s}, {u"length"_s, 450}});
}

bool oneDriver(Project &project) {
    return insert(project, u"esp32-devkitc-v4"_s) && insert(project, u"tmc2209-driver"_s, 60) && insert(project, u"stepper-motor-nema-17"_s, 120) &&
           insert(project, u"stepper-motor-nema-17"_s, 180);
}

void openWiring(Opened &opened, const QString &state) {
    auto window = circuit_screen::open<WiringMode>(opened, u"wiring"_s, state.isEmpty() ? lamp : state == INCOMPLETE ? oneDriver : state == MOVING ? safety_bench::slide : parts);
    if (!window)
        return;
    auto &mode = *window->findChild<WiringMode *>();
    const auto corner = render::direction(render::StandardView::isometric);
    window->viewport().setCamera({{60, 25, 0}, corner.azimuth, corner.elevation, 260, false}); // all parts, beside the table
    if (state.isEmpty()) {
        for (int row = 0; row < mode.table().rowCount(); ++row)
            if (mode.table().item(row, 3)->text().contains(u"typed"_s))
                mode.table().selectRow(row);
    } else if (state == INCOMPLETE) {
        circuit_screen::choosePreset(mode.presets(), u"SCR-ELEC-06.E2"_s, u"2-axis stepper controller"_s);
    } else if (state == PASTED) {
        opened.popup = [view = window.get(), &mode]() -> QWidget * {
            QGuiApplication::clipboard()->setText(u"U1 GPIO4 -> U2 AIN1\nU1 GPIO5 -> U2 AIN2\nUU GPIO8 -> LS1 DIN\nU2 AOUT1 -> M1 1\n"_s);
            if (auto *paste = view->findChild<QAbstractButton *>(u"SCR-ELEC-06.E3"_s))
                paste->click();
            auto *dialog = mode.dialog();
            if (!dialog || !QTest::qWaitFor([dialog] { return !dialog->isReading(); }, 20000))
                return nullptr;
            settleLayout();
            return dialog;
        };
    }
    if (!circuit_screen::waitUntilRead(*window, mode))
        return;
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-ELEC-06"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{EMPTY, INCOMPLETE, PASTED, MOVING};
    screen.pictureStates = screen.states;
    screen.open = openWiring;
    return screen;
}());

} // namespace
