// The top of a router table of 20 × 14 in for the tests of the CAM tab, and a machine whose travel nobody has entered.
#pragma once

#include "joinery_table.h"
#include "library_rail.h"
#include "settings.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>
#include <QWidget>

#include <array>

namespace cam_table {

using namespace Qt::StringLiterals;

/** The Shapeoko without its travel under another name, as somebody's own file has it: old-mill, in the machines of this folder. */
inline bool addOldMill(const QString &folder) {
    QFile known(QStringLiteral(HACKCAD_DATA "/machines/shapeoko-3-xl.json")), own(folder + u"/machines/old-mill.json"_s);
    if (!QDir(folder).mkpath(u"machines"_s) || !known.open(QIODevice::ReadOnly) || !own.open(QIODevice::WriteOnly))
        return false;
    auto machine = QJsonDocument::fromJson(known.readAll()).object();
    machine.remove("travel"_L1);
    machine["id"_L1] = u"old-mill"_s;
    machine["name"_L1] = u"Old mill"_s;
    return own.write(QJsonDocument(machine).toJson()) > 0;
}

/** Reads the libraries with the old mill in the member's folder. */
inline bool readLibraries(QWidget &window, Settings &settings, const QString &folder) {
    if (!addOldMill(folder))
        return false;
    settings.setProfileFolder(folder);
    auto &rail = *window.findChild<LibraryRail *>();
    rail.readLibrary();
    return QTest::qWaitFor([&] { return !rail.isReading() && rail.parts(); }, 20000);
}

/** The table top as extrude-1. */
inline bool tableTop(Project &project) {
    return joinery_table::board(project, 1, u"Table top"_s, {0, 0, 0}, {20, 14, 0.75}) && project.waitForRebuild();
}

using Corners = QList<std::array<double, 2>>; ///< In in, around a shape.

/** Sinks this shape 3/8 in into the table top, as extrude-2 of sketch-2. */
inline bool pocket(Project &project, const Corners &corners) {
    using joinery_table::INCH;
    using joinery_table::run;
    QJsonArray lines;
    QStringList region;
    for (qsizetype i = 0; i < corners.size(); ++i) {
        const auto id = u"line-%1"_s.arg(i + 1);
        const auto at = [&corners](qsizetype n) { return QJsonArray{corners[n % corners.size()][0] * INCH, corners[n % corners.size()][1] * INCH}; };
        lines << QJsonObject{{u"id"_s, id}, {u"kind"_s, u"line"_s}, {u"start"_s, at(i)}, {u"end"_s, at(i + 1)}};
        region << id;
    }
    return run(project, u"add_sketch"_s,
               {{u"part"_s, u"part-1"_s}, {u"entities"_s, lines}, {u"constraints"_s, QJsonArray()}, {u"attachment"_s, QJsonObject{{u"plane"_s, u"top"_s}, {u"offset"_s, 0.75 * INCH}}}}) &&
           run(project, u"add_extrude"_s,
               {{u"part"_s, u"part-1"_s}, {u"sketch"_s, u"sketch-2"_s}, {u"regions"_s, QJsonArray{region.join(u'+')}}, {u"distance"_s, 0.375 * INCH}, {u"operation"_s, u"cut"_s},
                {u"body"_s, u"extrude-1"_s}, {u"reverse"_s, true}}) &&
           project.waitForRebuild();
}

} // namespace cam_table
