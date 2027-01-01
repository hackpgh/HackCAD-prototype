// The board view (SCR-ELEC-02) in the whole window: the night light on a two-layer board with one connection still open and a part
// selected, a trace selected, everything routed (S3), a trace too close to another, a new board (S1), an empty board without a bit
// (S2), a part without a height after Board to 3D (S8), a net without room after Assist (S4), a jumper over what was in the way (E15), a board with 64 connections (E20), one with a
// gap that the bit of its milling job does not get through (E18, S9), and a board under a case where one part follows its window and the other window follows
// its part (E12, E13).
#include "linked_board.h"
#include "screen_states.h"

#include "add_board_dialog.h"
#include "board_mode.h"
#include "board_page.h"
#include "board_paper.h"
#include "control_case.h"
#include "joinery_table.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QJsonDocument>
#include <QTest>

#include <cmath>
#include <initializer_list>
#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::run;

const QString TRACE = u"trace"_s, ROUTED = u"routed"_s, FAULT = u"fault"_s, NEW_BOARD = u"new board"_s, NO_BIT = u"no bit"_s, NO_HEIGHT = u"no height"_s;
const QString NO_ROOM = u"no room"_s, LARGE = u"large"_s, CASE = u"case"_s, GAP = u"gap"_s, JUMPER = u"jumper"_s;

bool change(Project &project, const QString &type, QJsonObject args) {
    args.insert(u"layout"_s, u"layout-1"_s);
    return run(project, type, args);
}

bool board(Project &project, double width, double height) {
    return run(project, u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, width}, {u"height"_s, height}, {u"corner"_s, 3}});
}

bool place(Project &project, const QString &library, double x, double y, double rotation = 0) {
    return change(project, u"place_on_board"_s, {{u"library"_s, library}, {u"x"_s, x}, {u"y"_s, y}, {u"rotation"_s, rotation}});
}

bool net(Project &project, const QString &name, const QString &role, const QStringList &pins) {
    return run(project, u"add_net"_s, {{u"name"_s, name}, {u"role"_s, role}, {u"pins"_s, QJsonArray::fromStringList(pins)}});
}

bool trace(Project &project, const QString &layer, std::initializer_list<QPointF> along) {
    QJsonArray points;
    for (const auto &point : along)
        points.append(QJsonArray{point.x(), point.y()});
    return change(project, u"add_trace"_s, {{u"layer"_s, layer}, {u"points"_s, points}});
}

/** The night light of R-ELEC-001 on 100 × 50 mm: nine of its ten connections are drawn, all on the bottom but one. */
bool nightLight(Project &project) {
    const auto bottom = u"bottom"_s;
    return board(project, 100, 50) &&
           change(project, u"set_board_rules"_s, {{u"bit"_s, QJsonObject{{u"kind"_s, u"v"_s}, {u"angle"_s, 30}, {u"tip"_s, 0.1}, {u"depth"_s, 0.1}}}}) &&
           place(project, u"arduino-nano"_s, 0, 0) && place(project, u"resistor"_s, 20, 10.16) && place(project, u"resistor"_s, -14, 2, 270) &&
           place(project, u"led-red"_s, 33, 10.16) && place(project, u"tactile-button"_s, 20, -7.62) && place(project, u"photoresistor"_s, -25, 10.16) &&
           net(project, u"5V"_s, u"supply"_s, {u"U1.5V"_s, u"LDR1.1"_s}) && net(project, u"D2"_s, u"signal"_s, {u"U1.D2"_s, u"S1.1"_s}) &&
           net(project, u"D9"_s, u"signal"_s, {u"U1.D9"_s, u"R1.1"_s}) && net(project, u"LED_A"_s, u"signal"_s, {u"R1.2"_s, u"D1.1"_s}) &&
           net(project, u"A0"_s, u"signal"_s, {u"U1.A0"_s, u"LDR1.2"_s, u"R2.1"_s}) &&
           net(project, u"GND"_s, u"ground"_s, {u"U1.GND1"_s, u"U1.GND2"_s, u"D1.2"_s, u"S1.2"_s, u"R2.2"_s}) &&
           trace(project, bottom, {{7.62, 10.16}, {14.92, 10.16}}) && trace(project, bottom, {{25.08, 10.16}, {31.73, 10.16}}) &&
           trace(project, bottom, {{7.62, -7.62}, {17.55, -7.62}}) && trace(project, bottom, {{34.27, 10.16}, {34.27, -7.62}, {22.45, -7.62}}) &&
           trace(project, bottom, {{22.45, -7.62}, {22.45, -10.16}, {7.62, -10.16}}) && trace(project, bottom, {{-7.62, 10.16}, {-23.3, 10.16}}) &&
           trace(project, bottom, {{-14, 7.08}, {-14, 10.16}}) && trace(project, bottom, {{-7.62, -10.16}, {-26.7, -10.16}, {-26.7, 10.16}}) &&
           trace(project, u"top"_s, {{-14, -3.08}, {-14, -15.24}, {-7.62, -15.24}});
}

/** One copper layer, where locked traces of 5V and GND from edge to edge part the two pads of SDA. */
bool walledOff(Project &project) {
    const auto resistor = u"resistor"_s, signal = u"signal"_s, bottom = u"bottom"_s;
    return run(project, u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 13.2}, {u"copper"_s, 1}}) && place(project, resistor, -20, 0) &&
           place(project, resistor, 22, 0) && place(project, resistor, -2, 0, 90) && place(project, resistor, 6, 0, 90) &&
           net(project, u"SDA"_s, signal, {u"R1.2"_s, u"R2.1"_s}) && net(project, u"GND"_s, u"ground"_s, {u"R3.1"_s, u"R3.2"_s}) &&
           net(project, u"5V"_s, u"supply"_s, {u"R4.1"_s, u"R4.2"_s}) && trace(project, bottom, {{-2, -5.08}, {-2, 5.08}}) && trace(project, bottom, {{6, -5.08}, {6, 5.08}});
}

/** 33 resistors side by side: 32 connections on each of their two nets. */
bool large(Project &project) {
    QStringList first, second;
    if (!board(project, 200, 100))
        return false;
    for (int i = 0; i < 33; ++i) {
        if (!place(project, u"resistor"_s, -75 + (25 * (i % 7)), 30 - (15 * (i / 7))))
            return false;
        first << u"R%1.1"_s.arg(i + 1);
        second << u"R%1.2"_s.arg(i + 1);
    }
    return net(project, u"5V"_s, u"supply"_s, first) && net(project, u"GND"_s, u"ground"_s, second);
}

/** Gives a part its place from the opening in the case with its middle at `x`. */
bool fromCase(Project &project, const QString &part, double x) {
    const auto read = QJsonDocument::fromJson(project.query(u"board_case"_s, R"({"layout":"layout-1"})").value_or(QByteArray()));
    const auto openings = read[u"openings"].toArray();
    for (const auto &one : openings)
        if (std::abs(one[u"x"].toDouble() - x) < 1)
            return change(project, u"place_from_case"_s, {{u"part"_s, part}, {u"opening"_s, one[u"opening"]}});
    return false;
}

/** A plate of 240 x 108 mm over a board of 220 x 88 mm, with a window for each of two parts: the first follows its window, the second moves it. */
bool underCase(Project &project) {
    const auto window = [&project](int number, double x) {
        return module_case::cutOut(project, number, {{u"plane"_s, u"top"_s}, {u"offset"_s, 6}}, {x - 35, -20}, {x + 35, 20}, {{u"distance"_s, 10}});
    };
    const auto pi = u"raspberry-pi-zero-2-w"_s;
    if (!control_case::plate(project, {-120, -54}, {120, 54}, 8, 2) || !window(2, -55) || !window(3, 55) || !board(project, 220, 88) || !place(project, pi, -50, 0) ||
        !place(project, pi, 55, 0) || !project.waitForRebuild())
        return false;
    return fromCase(project, u"U1"_s, -55) && project.waitForRebuild() && fromCase(project, u"U2"_s, 55) && project.waitForRebuild() &&
           change(project, u"reverse_case_link"_s, {{u"part"_s, u"U2"_s}}) && project.waitForRebuild();
}

bool model(Project &project, const QString &state) {
    if (state == NEW_BOARD)
        return true;
    if (state == NO_BIT)
        return board(project, 100, 60);
    if (state == NO_HEIGHT)
        return board(project, 80, 60) && place(project, u"raspberry-pi-pico"_s, 0, 0);
    if (state == NO_ROOM || state == JUMPER)
        return walledOff(project);
    if (state == LARGE)
        return large(project);
    if (state == CASE)
        return underCase(project);
    if (!nightLight(project))
        return false;
    if (state == ROUTED)
        return trace(project, u"bottom"_s, {{-7.62, -15.24}, {0, -15.24}, {0, -10.16}, {7.62, -10.16}});
    // The last bend of the ground beside the button comes too close to the wire of D2.
    return state != FAULT || change(project, u"change_trace"_s, {{u"trace"_s, u"trace-5"_s}, {u"segment"_s, 1}, {u"by"_s, QJsonObject{{u"x"_s, 0}, {u"y"_s, 1.8}}}});
}

/** From the job of a board back to the board, which changed since. */
void openGap(Opened &opened) {
    auto window = openLinkedBoard(opened);
    if (!window || !board_mill::press(*opened.project, *window, u"sourceBoard"_s))
        return;
    window->findChild<BoardMode *>()->page().paper().fit();
    settleLayout();
    opened.window = std::move(window);
}

void openBoard(Opened &opened, const QString &state) {
    if (state == GAP) {
        openGap(opened);
        return;
    }
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"electronics"_s, u"night-light"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!model(project, state) || !project.waitForRebuild())
        return;
    settleLayout();
    auto &mode = *window->findChild<BoardMode *>();
    const auto isRead = [&] { return QTest::qWaitFor([&] { return !mode.isReading() && !window->viewport().isMoving(); }, 30000); };
    if (state == NEW_BOARD) {
        window->tools().start(u"board"_s);
        mode.dialog()->findChild<QAbstractButton *>(u"boardDraw"_s)->click();
        mode.dialog()->findChild<QAbstractButton *>(u"DLG-ELEC-01.E2"_s)->click();
    } else {
        window->tools().start(state == TRACE ? u"route"_s : u"place_part"_s);
        window->tools().endActive();
    }
    if (!isRead())
        return;
    if (state == NO_HEIGHT)
        mode.page().findChild<QAbstractButton *>(u"SCR-ELEC-02.E16"_s)->click();
    else if (state != NEW_BOARD && state != NO_BIT)
        window->tools().start(u"design_check"_s);
    settleLayout();
    if (!isRead())
        return;
    if (state.isEmpty() || state == TRACE)
        mode.page().paper().select(state == TRACE ? u"trace-5"_s : u"R1"_s);
    if (state == NO_ROOM || state == JUMPER) {
        auto &paper = mode.page().paper();
        QTest::mouseClick(&paper, Qt::LeftButton, {}, paper.toWidget({-11, 0}).toPoint()); // the open connection of SDA
        settleLayout();
        window->findChild<QAbstractButton *>(state == JUMPER ? u"makeJumper"_s : u"routeAssist"_s)->click();
        if (!isRead())
            return;
    }
    settleLayout();
    mode.page().paper().fit();
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-ELEC-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{TRACE, ROUTED, FAULT, NEW_BOARD, NO_BIT, NO_HEIGHT, NO_ROOM, LARGE, CASE, GAP, JUMPER};
    screen.pictureStates = QStringList{FAULT, NO_BIT, NO_HEIGHT, NO_ROOM, LARGE, CASE};
    screen.open = openBoard;
    return screen;
}());

} // namespace
