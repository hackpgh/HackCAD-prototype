// A workshop with a sheet of plywood and a board, and a cabinet with drawers in it, for the tests of the tools Cabinet, Drawers and
// Panel from boards and for their screens.
#pragma once

#include "joinery_table.h"

#include <QJsonDocument>

namespace cabinet_table {

using namespace Qt::StringLiterals;
using joinery_table::INCH;
using joinery_table::run;

inline QJsonObject stock(const QString &id, const QString &name, const QString &form, const std::array<double, 3> &inches) {
    return {{u"id"_s, id},
            {u"name"_s, name},
            {u"form"_s, form},
            {u"values"_s, QJsonObject{{u"thickness"_s, inches[0] * INCH}, {u"width"_s, inches[1] * INCH}, {u"length"_s, inches[2] * INCH}}}};
}

inline bool use(Project &project, const QJsonObject &stock) { return run(project, u"use_stock"_s, {{u"stock"_s, stock}, {u"project"_s, true}}); }

inline bool useSheet(Project &project) { return use(project, stock(u"own-birch"_s, u"3/4 in birch plywood"_s, u"sheet"_s, {0.71, 48, 96})); }
inline bool useLumber(Project &project) { return use(project, stock(u"own-pine"_s, u"1 × 8"_s, u"board"_s, {0.75, 7.25, 96})); }

// The cabinet of the mockup of DLG-WOOD-01: 21 in wide, 26 in deep and 27 in high; its first step is cabinet-1.
inline bool cabinet(Project &project) {
    return useSheet(project) && run(project, u"add_cabinet"_s, {{u"width"_s, u"21 in"_s}, {u"depth"_s, u"26 in"_s}, {u"height"_s, u"27 in"_s}}) && project.waitForRebuild();
}

inline bool drawers(Project &project, int count) {
    return run(project, u"add_drawers"_s, {{u"cabinet"_s, u"cabinet-1"_s}, {u"count"_s, count}, {u"heights"_s, u"even"_s}, {u"fronts"_s, u"overlay"_s}}) &&
           project.waitForRebuild(120000);
}

inline QJsonObject read(const Project &project, const QString &view) { return QJsonDocument::fromJson(project.query(view).value_or(QByteArray())).object(); }

} // namespace cabinet_table
