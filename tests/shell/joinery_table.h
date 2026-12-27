// The frame of a small table for the tests of the tool Joinery: four legs of 2 1/4 in and the four aprons between them, all boards of
// their own, as R-WOOD-006 TC-3 and R-WOOD-007 TC-1 have it; and any other board. Sizes in inches.
#pragma once

#include "sketch_command.h"
#include "project.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

#include <array>

namespace joinery_table {

using namespace Qt::StringLiterals;

constexpr double INCH = 25.4;

inline bool run(Project &project, const QString &type, const QJsonObject &args) {
    return project.execute(commandText(type, args, {}));
}

// A board with its low corner here, in a part of its own; the number of the part is the one of its sketch and its body too.
inline bool board(Project &project, int number, const QString &name, const std::array<double, 3> &low, const std::array<double, 3> &size) {
    const auto id = [number](const QString &kind) { return u"%1-%2"_s.arg(kind).arg(number); };
    const std::array<std::array<double, 2>, 4> corners{{{low[0], low[1]}, {low[0] + size[0], low[1]}, {low[0] + size[0], low[1] + size[1]}, {low[0], low[1] + size[1]}}};
    QJsonArray lines;
    for (std::size_t i = 0; i < 4; ++i) {
        const auto &from = corners[i], &to = corners[(i + 1) % 4];
        lines.append(QJsonObject{{u"id"_s, u"line-%1"_s.arg(i + 1)}, {u"kind"_s, u"line"_s}, {u"start"_s, QJsonArray{from[0] * INCH, from[1] * INCH}}, {u"end"_s, QJsonArray{to[0] * INCH, to[1] * INCH}}});
    }
    return run(project, u"create_part"_s, {{u"name"_s, name}}) &&
           run(project, u"add_sketch"_s,
               {{u"part"_s, id(u"part"_s)}, {u"entities"_s, lines}, {u"constraints"_s, QJsonArray()}, {u"attachment"_s, QJsonObject{{u"plane"_s, u"top"_s}, {u"offset"_s, low[2] * INCH}}}}) &&
           run(project, u"add_extrude"_s,
               {{u"part"_s, id(u"part"_s)}, {u"sketch"_s, id(u"sketch"_s)}, {u"regions"_s, QJsonArray{u"line-1+line-2+line-3+line-4"_s}}, {u"distance"_s, size[2] * INCH}, {u"operation"_s, u"new_body"_s}});
}

// Legs extrude-1 to 4, long aprons 5 and 6, short aprons 7 and 8.
inline bool frame(Project &project) {
    const std::array<std::array<double, 2>, 4> feet{{{0, 0}, {39.75, 0}, {39.75, 17.75}, {0, 17.75}}};
    int number = 0;
    for (const auto &foot : feet) {
        ++number;
        if (!board(project, number, u"Leg %1"_s.arg(number), {foot[0], foot[1], 0}, {2.25, 2.25, 29}))
            return false;
    }
    return board(project, 5, u"Apron, front"_s, {2.25, 0.25, 25}, {37.5, 0.75, 4}) && board(project, 6, u"Apron, back"_s, {2.25, 19, 25}, {37.5, 0.75, 4}) &&
           board(project, 7, u"Apron, left"_s, {0.25, 2.25, 25}, {0.75, 15.5, 4}) && board(project, 8, u"Apron, right"_s, {41, 2.25, 25}, {0.75, 15.5, 4}) &&
           project.waitForRebuild();
}

} // namespace joinery_table
