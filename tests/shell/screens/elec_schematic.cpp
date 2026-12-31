// The schematic (SCR-ELEC-03) in the whole window: the night light drawn from its netlist, a part selected beside its breadboard,
// a net selected, what it says when a key would change it (I4), and a circuit without parts (S1).
#include "screen_states.h"

#include "board_mode.h"
#include "board_page.h"
#include "circuit_views.h"
#include "joinery_table.h"
#include "project.h"
#include "schematic_paper.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QAction>
#include <QTest>
#include <QWidget>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::run;

const QString SPLIT = u"beside the breadboard"_s, NET = u"net"_s, REFUSED = u"read-only"_s, EMPTY = u"empty"_s;

bool nightLight(Project &project) {
    const auto place = [&project](const QString &library, const QString &hole, const QString &toHole = {}, const QString &value = {}) {
        QJsonObject args{{u"layout"_s, u"layout-1"_s}, {u"library"_s, library}, {u"hole"_s, hole}};
        if (!toHole.isEmpty())
            args.insert(u"to_hole"_s, toHole);
        if (!value.isEmpty())
            args.insert(u"value"_s, value);
        return run(project, u"place_in_holes"_s, args);
    };
    const auto net = [&project](const QString &name, const QString &role, const QStringList &pins) {
        return run(project, u"add_net"_s, {{u"name"_s, name}, {u"role"_s, role}, {u"pins"_s, QJsonArray::fromStringList(pins)}});
    };
    return place(u"arduino-nano"_s, u"d1"_s) && place(u"resistor"_s, u"b18"_s, u"b22"_s, u"220 Ω"_s) && place(u"led-red"_s, u"c22"_s, u"c25"_s) &&
           place(u"tactile-button"_s, u"e27"_s) && place(u"photoresistor"_s, u"h21"_s, u"h19"_s) && place(u"resistor"_s, u"i19"_s, u"-19"_s, u"10 kΩ"_s) &&
           net(u"5V"_s, u"supply"_s, {u"U1.5V"_s, u"LDR1.1"_s}) && net(u"D2"_s, u"signal"_s, {u"U1.D2"_s, u"S1.1"_s}) &&
           net(u"D9"_s, u"signal"_s, {u"U1.D9"_s, u"R1.1"_s}) && net(u"LED_A"_s, u"signal"_s, {u"R1.2"_s, u"D1.1"_s}) &&
           net(u"A0"_s, u"signal"_s, {u"U1.A0"_s, u"LDR1.2"_s, u"R2.1"_s}) &&
           net(u"GND"_s, u"ground"_s, {u"U1.GND1"_s, u"U1.GND2"_s, u"D1.2"_s, u"S1.2"_s, u"R2.2"_s});
}

void openSchematic(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"electronics"_s, u"night-light"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!run(project, u"add_layout"_s, {{u"type"_s, u"breadboard-half"_s}}) || (state != EMPTY && !nightLight(project)) || !project.waitForRebuild())
        return;
    settleLayout();
    auto &mode = *window->findChild<BoardMode *>();
    const auto isRead = [&] { return QTest::qWaitFor([&] { return !mode.isReading() && !window->viewport().isMoving(); }, 30000); };
    window->tools().start(u"place_part"_s);
    window->tools().endActive();
    if (!isRead())
        return;
    mode.page().findChild<QAbstractButton *>(u"viewSchematic"_s)->click();
    if (state == SPLIT)
        mode.page().findChild<QAction *>(u"splitBreadboard"_s)->trigger();
    if (!isRead())
        return;
    settleLayout();
    auto &drawing = mode.page().views().schematic();
    if (state == NET)
        emit drawing.markPicked({.net = u"net-6"_s});
    else if (state != EMPTY)
        emit drawing.markPicked({.part = u"R1"_s});
    if (state == REFUSED) {
        QTest::keyClick(&drawing, Qt::Key_Delete);
        window->findChild<QWidget *>(u"hint"_s)->setObjectName(u"SCR-ELEC-03.E6"_s); // the line under every workspace
    }
    if (!isRead())
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-ELEC-03"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{SPLIT, NET, REFUSED, EMPTY};
    screen.pictureStates = screen.states;
    screen.open = openSchematic;
    return screen;
}());

} // namespace
