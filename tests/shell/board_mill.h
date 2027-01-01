// A circuit board of the project where two traces run too close for the blunt bit of the space, the machine that mills it, and the way
// to its milling job in the window, for the tests of Mill this board and the pictures of its two screens.
#pragma once

#include "bit_library.h"
#include "cam_board.h"
#include "cam_mode.h"
#include "board_mode.h"
#include "joinery_table.h"
#include "project.h"
#include "settings.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QDir>
#include <QTest>

namespace board_mill {

using namespace Qt::StringLiterals;

using joinery_table::run;

/** A machine of this member beside the one that comes with HackCAD; it is ready, and marked for circuit boards or not. */
inline bool addMachine(const QString &profiles, bool isMarked) {
    const auto id = u"board-mill"_s;
    QFile known(QStringLiteral(HACKCAD_DATA "/machines/shapeoko-3-xl.json")), own(profiles + u"/machines/%1.json"_s.arg(id));
    if (!QDir(profiles).mkpath(u"machines"_s) || !known.open(QIODevice::ReadOnly) || !own.open(QIODevice::WriteOnly))
        return false;
    auto machine = QJsonDocument::fromJson(known.readAll()).object();
    machine["id"_L1] = id;
    machine["name"_L1] = u"Board mill"_s;
    machine["fileMode"_L1] = u"setup"_s;
    machine["circuitBoards"_L1] = isMarked;
    return own.write(QJsonDocument(machine).toJson()) > 0;
}

/** The only V-bit cuts 0.285 + 2 * 0.1 * tan 30 = 0.40 mm wide. */
inline bool fillWithBluntBit(const QString &space) {
    return cam_bits::write(space, cam_board::pointed(u"blunt"_s, u"Blunt V-bit"_s, 60, 0.285)) && cam_bits::write(space, cam_board::bit(u"drill-09"_s, u"0.9 mm drill"_s, u"drill"_s, 0.9)) &&
           cam_bits::write(space, cam_board::bit(u"mill"_s, u"1/16 in flat"_s, u"flat"_s, 1.5875));
}

/** Three resistors on 60 x 40 mm with two connections, still open. */
inline bool board(Project &project) {
    const auto place = [&project](double x, double y) { return run(project, u"place_on_board"_s, {{u"layout"_s, u"layout-1"_s}, {u"library"_s, u"resistor"_s}, {u"x"_s, x}, {u"y"_s, y}}); };
    const auto connect = [&project](const QString &from, const QString &to) { return run(project, u"connect_pins"_s, {{u"from"_s, from}, {u"to"_s, to}}); };
    return run(project, u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 40}, {u"copper"_s, 1}}) && place(10, 8) && place(10, -8) && place(-15.08, 12) &&
           connect(u"R1.1"_s, u"R3.2"_s) && connect(u"R2.1"_s, u"R3.1"_s);
}

/** Draws the two connections, 1 mm wide, with 0.28 mm between them at (-10, 1). */
inline bool closeTraces(Project &project) {
    const auto trace = [&project](const QList<QPointF> &points) {
        QJsonArray all;
        for (const auto &one : points)
            all << QJsonValue(QJsonArray{one.x(), one.y()});
        return run(project, u"add_trace"_s, {{u"layout"_s, u"layout-1"_s}, {u"layer"_s, u"bottom"_s}, {u"points"_s, all}, {u"width"_s, 1}});
    };
    return trace({{4.92, 8}, {4.92, 1.64}, {-10, 1.64}, {-10, 12}}) && trace({{4.92, -8}, {-10, -8}, {-10, 0.36}, {-20.16, 0.36}, {-20.16, 12}});
}

/** Whether everything between the board and its job came to rest in this window. */
inline bool isQuiet(const QWidget &window) {
    const auto &cam = *window.findChild<CamMode *>();
    const auto *work = window.findChild<QObject *>(u"millWork"_s);
    return !window.findChild<BoardMode *>()->isReading() && !cam.isReading() && !cam.machines().isReading() && !cam.bits().isReading() && !(work && work->property("isReading").toBool());
}

inline bool settled(Project &project, const QWidget &window) {
    for (int round = 0; round < 3; ++round) { // what one answer starts is waited for as well
        settleLayout();
        if (!project.waitForRebuild() || !QTest::qWaitFor([&window] { return isQuiet(window); }, 60000))
            return false;
        QTest::qWait(60);
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    return isQuiet(window);
}

/** Clicks the button of this name that is in sight. */
inline bool press(Project &project, const QWidget &window, const QString &name) {
    for (auto *button : window.findChildren<QAbstractButton *>(name))
        if (button->isVisible() && button->isEnabled()) {
            button->click();
            return settled(project, window);
        }
    return false;
}

} // namespace board_mill
