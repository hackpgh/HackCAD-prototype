// The top of a router table of 20 × 14 in for the tests of the CAM tab, and a machine whose travel nobody has entered.
#pragma once

#include "joinery_table.h"
#include "library_rail.h"
#include "settings.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>
#include <QWidget>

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

} // namespace cam_table
