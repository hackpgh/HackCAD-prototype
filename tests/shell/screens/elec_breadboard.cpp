// The breadboard view (SCR-ELEC-01) in the whole window: the night light on a half breadboard with a part selected, holes that are
// joined, a part that would short itself (E4), one that lands well (E3), an empty board (S1), a perfboard and a cut
// stripboard, wires with the next connection (E8, E11), a wire that the circuit does not have (S4), a perfboard turned over (E13), and
// a breadboard that HackCAD made from the circuit of a milled board, without the socket that has no legs for holes (E19, E20).
#include "screen_states.h"

#include "board_mode.h"
#include "board_page.h"
#include "board_paper.h"
#include "joinery_table.h"
#include "model_tree.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QCoreApplication>
#include <QMouseEvent>
#include <QTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::run;

const QString JOINED = u"joined holes"_s, REFUSED = u"refused"_s, LANDS = u"lands"_s, EMPTY = u"empty"_s, PERFBOARD = u"perfboard"_s, STRIPBOARD = u"stripboard"_s, WIRING = u"wiring"_s,
              EXTRA = u"extra connection"_s, UNDERSIDE = u"underside"_s, MADE = u"made from the circuit"_s;

bool board(Project &project, const QString &type) {
    QJsonObject args{{u"type"_s, type}};
    if (type == PERFBOARD || type == STRIPBOARD) {
        args.insert(u"columns"_s, 24);
        args.insert(u"rows"_s, 18);
    }
    return run(project, u"add_layout"_s, args);
}

bool place(Project &project, const QString &library, const QString &hole, const QString &toHole = {}, const QString &value = {}) {
    QJsonObject args{{u"layout"_s, u"layout-1"_s}, {u"library"_s, library}, {u"hole"_s, hole}};
    if (!toHole.isEmpty())
        args.insert(u"to_hole"_s, toHole);
    if (!value.isEmpty())
        args.insert(u"value"_s, value);
    return run(project, u"place_in_holes"_s, args);
}

bool net(Project &project, const QString &name, const QString &role, const QStringList &pins) {
    return run(project, u"add_net"_s, {{u"name"_s, name}, {u"role"_s, role}, {u"pins"_s, QJsonArray::fromStringList(pins)}});
}

bool rail(Project &project, const QString &name, const QString &net) {
    return run(project, u"set_rail_net"_s, {{u"layout"_s, u"layout-1"_s}, {u"rail"_s, name}, {u"net"_s, net}});
}

/** The parts of the night light of R-ELEC-001 beside its Nano; one capacitor is still to be placed. */
bool nightLight(Project &project) {
    return board(project, u"breadboard-half"_s) && place(project, u"arduino-nano"_s, u"d1"_s) &&
           place(project, u"resistor"_s, u"b18"_s, u"b22"_s, u"220 Ω"_s) && place(project, u"led-red"_s, u"d22"_s, u"d23"_s) &&
           place(project, u"photoresistor"_s, u"h19"_s, u"h21"_s) && place(project, u"resistor"_s, u"i19"_s, u"-16"_s, u"10 kΩ"_s) &&
           run(project, u"add_electronic_part"_s,
               {{u"library"_s, u"resistor"_s}, {u"prefix"_s, u"R"_s}, {u"value"_s, u"1 kΩ"_s},
                {u"pins"_s, QJsonArray{QJsonObject{{u"number"_s, u"1"_s}}, QJsonObject{{u"number"_s, u"2"_s}}}}}) &&
           net(project, u"5V"_s, u"supply"_s, {u"U1.5V"_s, u"LDR1.2"_s}) && net(project, u"D9"_s, u"signal"_s, {u"U1.D9"_s, u"R1.1"_s}) &&
           net(project, u"A0"_s, u"signal"_s, {u"U1.A0"_s, u"LDR1.1"_s, u"R2.1"_s}) &&
           net(project, u"GND"_s, u"ground"_s, {u"U1.GND1"_s, u"D1.2"_s, u"R2.2"_s}) &&
           rail(project, u"+"_s, u"net-1"_s) && rail(project, u"-"_s, u"net-4"_s);
}

bool onBoard(Project &project, const QString &command, QJsonObject args) {
    args.insert(u"layout"_s, u"layout-1"_s);
    return run(project, command, args);
}

/** Two wires on 5V, and in EXTRA the connection of one of them is removed. */
bool wired(Project &project, const QString &state) {
    return nightLight(project) && onBoard(project, u"add_wire"_s, {{u"from"_s, u"b12"_s}, {u"to"_s, u"+12"_s}}) &&
           onBoard(project, u"add_wire"_s, {{u"from"_s, u"j21"_s}, {u"to"_s, u"+21"_s}, {u"style"_s, u"flexible"_s}}) &&
           (state == WIRING || onBoard(project, u"remove_connection"_s, {{u"from"_s, u"LDR1.2"_s}, {u"to"_s, u"+"_s}}));
}

/** Two parts on a board to solder; copper is joined and cut on it, as its type has it. */
bool soldered(Project &project, const QString &state) {
    return board(project, state == STRIPBOARD ? STRIPBOARD : PERFBOARD) && place(project, u"resistor"_s, u"c4"_s, u"g4"_s, u"220 Ω"_s) &&
           place(project, u"photoresistor"_s, u"g10"_s, u"i10"_s) &&
           (state == STRIPBOARD ? onBoard(project, u"cut_strip"_s, {{u"hole"_s, u"g7"_s}})
                                : onBoard(project, u"solder_bridge"_s, {{u"holes"_s, QJsonArray{u"g4"_s, u"g5"_s, u"g6"_s, u"g7"_s}}})) &&
           (state != UNDERSIDE || onBoard(project, u"add_wire"_s, {{u"from"_s, u"i10"_s}, {u"to"_s, u"n16"_s}, {u"side"_s, u"bottom"_s}}));
}

/** The night light on a milled board, layout-2, with a socket for its supply, and no breadboard. */
bool milled(Project &project) {
    const QJsonArray pins{QJsonObject{{u"number"_s, u"A4"_s}, {u"name"_s, u"VBUS"_s}}};
    return nightLight(project) &&
           run(project, u"add_electronic_part"_s, {{u"library"_s, u"usb-c-power"_s}, {u"prefix"_s, u"J"_s}, {u"value"_s, QString()}, {u"pins"_s, pins}}) &&
           run(project, u"delete_layout"_s, {{u"layout"_s, u"layout-1"_s}}) &&
           run(project, u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 80}, {u"height"_s, 50}});
}

/** Puts the pointer between two holes of the board without moving the pointer of the computer. */
void pointAt(BoardPaper &paper, const QString &from, const QString &to) {
    const auto *first = paper.sheet().named(from), *last = paper.sheet().named(to);
    if (!first || !last)
        return;
    const auto at = paper.toWidget((first->at + last->at) / 2);
    QMouseEvent event(QEvent::MouseMove, at, paper.mapToGlobal(at), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&paper, &event);
}

void openBreadboard(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"electronics"_s, u"night-light"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    const bool isMade = state == EMPTY                                                   ? board(project, u"breadboard-half"_s)
                        : state == PERFBOARD || state == STRIPBOARD || state == UNDERSIDE ? soldered(project, state)
                        : state == MADE                                                  ? milled(project)
                        : state == WIRING || state == EXTRA                              ? wired(project, state)
                                                                                         : nightLight(project);
    if (!isMade || !project.waitForRebuild())
        return;
    settleLayout();
    auto &mode = *window->findChild<BoardMode *>();
    const auto isRead = [&] { return QTest::qWaitFor([&] { return !mode.isReading() && !window->viewport().isMoving(); }, 30000); };
    if (state == MADE) {
        emit window->findChild<ModelTree *>()->boardWanted(u"layout-2"_s);
    } else {
        window->tools().start(u"place_part"_s);
        window->tools().endActive();
    }
    if (!isRead())
        return;
    settleLayout();
    if (state == MADE) {
        for (const auto &name : {u"viewBreadboard"_s, u"showAsBreadboard"_s}) {
            mode.page().findChild<QAbstractButton *>(name)->click();
            if (!isRead())
                return;
            settleLayout();
        }
    }
    auto &paper = mode.page().paper();
    paper.fit();
    if (state == JOINED) {
        pointAt(paper, u"g19"_s, u"g19"_s);
    } else if (state == REFUSED || state == LANDS) {
        paper.hold({{u"part"_s, u"R3"_s}, {u"rotation"_s, state == REFUSED ? 90 : 0}});
        pointAt(paper, u"a26"_s, state == REFUSED ? u"e26"_s : u"a30"_s);
        if (!isRead())
            return;
    } else if (state == STRIPBOARD) {
        pointAt(paper, u"c12"_s, u"c12"_s);
    } else if (state == WIRING) {
        window->tools().start(u"route"_s);
    } else if (state == UNDERSIDE) {
        paper.setUnderside(true);
    } else if (state != EMPTY && state != EXTRA && state != MADE) {
        paper.select(u"R1"_s);
    }
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-ELEC-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{JOINED, REFUSED, LANDS, EMPTY, PERFBOARD, STRIPBOARD, WIRING, EXTRA, UNDERSIDE, MADE};
    screen.pictureStates = screen.states;
    screen.open = openBreadboard;
    return screen;
}());

} // namespace
