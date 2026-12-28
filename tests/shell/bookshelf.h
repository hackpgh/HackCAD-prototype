// The bookshelf of R-WOOD-019: two equal sides and three equal shelves of plywood, a dado for each end of a shelf. On request the top
// shelf is too short, so that its dado in the second side does not hold and Test fit has one place to look at, or a leg with a bow stands beside it, which gets a template.
#pragma once

#include "cabinet_table.h"
#include "project.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

#include <array>
#include <cmath>
#include <cstddef>

namespace bookshelf {

using namespace Qt::StringLiterals;
using joinery_table::INCH;
using joinery_table::run;

inline constexpr double SHORT = 1.0 / 16; // of the shelf that does not fit, in inches

// Says from what the parts with these numbers are cut.
inline bool cutFrom(Project &project, const QJsonObject &stock, int first, int last) {
    QJsonArray parts;
    for (int i = first; i <= last; ++i)
        parts << u"part-%1"_s.arg(i);
    return run(project, u"use_stock"_s, {{u"stock"_s, stock}, {u"parts"_s, parts}});
}

// A shelf 24 in long from this height on, drawn at its end, so that its length is the one of the extrude.
inline bool shelf(Project &project, int number, const QString &name, double high) {
    const std::array<std::array<double, 2>, 4> corners{{{0, high}, {11.25, high}, {11.25, high + 0.75}, {0, high + 0.75}}};
    QJsonArray lines;
    for (std::size_t i = 0; i < 4; ++i) {
        const auto &from = corners[i], &to = corners[(i + 1) % 4];
        lines << QJsonObject{{u"id"_s, u"line-%1"_s.arg(i + 1)}, {u"kind"_s, u"line"_s}, {u"start"_s, QJsonArray{from[0] * INCH, from[1] * INCH}}, {u"end"_s, QJsonArray{to[0] * INCH, to[1] * INCH}}};
    }
    const auto part = u"part-%1"_s.arg(number);
    return run(project, u"create_part"_s, {{u"name"_s, name}}) &&
           run(project, u"add_sketch"_s,
               {{u"part"_s, part}, {u"entities"_s, lines}, {u"constraints"_s, QJsonArray()}, {u"attachment"_s, QJsonObject{{u"plane"_s, u"right"_s}, {u"offset"_s, 0.75 * INCH}}}}) &&
           run(project, u"add_extrude"_s,
               {{u"part"_s, part}, {u"sketch"_s, u"sketch-%1"_s.arg(number)}, {u"regions"_s, QJsonArray{u"line-1+line-2+line-3+line-4"_s}}, {u"distance"_s, 24 * INCH}, {u"operation"_s, u"new_body"_s}});
}

// The sides are extrude-1 and 2, the shelves 3 to 5.
inline bool make(Project &project, double tooShort = 0) {
    using joinery_table::board;
    if (!board(project, 1, u"Side"_s, {0, 0, 0}, {0.75, 11.25, 36}) || !board(project, 2, u"Side 2"_s, {24.75, 0, 0}, {0.75, 11.25, 36}))
        return false;
    for (int i = 0; i < 3; ++i)
        if (!shelf(project, 3 + i, i == 0 ? u"Shelf"_s : u"Shelf %1"_s.arg(i + 1), 4.0 + 12 * i))
            return false;
    if (!cutFrom(project, cabinet_table::stock(u"own-ply"_s, u"3/4 in plywood"_s, u"sheet"_s, {0.75, 48, 96}), 1, 5) || !project.waitForRebuild())
        return false;
    for (int side = 1; side <= 2; ++side)
        for (int one = 3; one <= 5; ++one)
            if (!run(project, u"add_joint"_s,
                     {{u"kind"_s, u"dado"_s}, {u"first"_s, u"extrude-%1"_s.arg(side)}, {u"second"_s, u"extrude-%1"_s.arg(one)}, {u"gap"_s, u"0 in"_s}}) ||
                !project.waitForRebuild())
                return false;
    return tooShort == 0 || (run(project, u"edit_extrude"_s, {{u"feature"_s, u"extrude-5"_s}, {u"distance"_s, (24 - tooShort) * INCH}}) && project.waitForRebuild());
}

// A leg 16 in high and 2 in wide whose right edge bows out by 3/4 in, 1 1/2 in thick; it is extrude-6.
inline bool leg(Project &project) {
    const double x = 34, wide = 2, high = 16, bow = 0.75, radius = (high * high / 4 + bow * bow) / (2 * bow), half = std::asin(high / 2 / radius);
    const auto at = [](double u, double v) { return QJsonArray{u * INCH, v * INCH}; };
    const auto line = [](const QString &id, const QJsonArray &from, const QJsonArray &to) {
        return QJsonObject{{u"id"_s, id}, {u"kind"_s, u"line"_s}, {u"start"_s, from}, {u"end"_s, to}};
    };
    const QJsonArray shapes{line(u"line-1"_s, at(x, 0), at(x + wide, 0)), line(u"line-2"_s, at(x + wide, high), at(x, high)), line(u"line-3"_s, at(x, high), at(x, 0)),
                            QJsonObject{{u"id"_s, u"arc-1"_s}, {u"kind"_s, u"arc"_s}, {u"center"_s, at(x + wide + bow - radius, high / 2)},
                                        {u"radius"_s, radius * INCH}, {u"startAngle"_s, -half}, {u"endAngle"_s, half}}};
    return run(project, u"create_part"_s, {{u"name"_s, u"Leg"_s}}) &&
           run(project, u"add_sketch"_s,
               {{u"part"_s, u"part-6"_s}, {u"entities"_s, shapes}, {u"constraints"_s, QJsonArray()}, {u"attachment"_s, QJsonObject{{u"plane"_s, u"front"_s}}}}) &&
           run(project, u"add_extrude"_s,
               {{u"part"_s, u"part-6"_s}, {u"sketch"_s, u"sketch-6"_s}, {u"regions"_s, QJsonArray{u"arc-1+line-2+line-3+line-1"_s}}, {u"distance"_s, 1.5 * INCH},
                {u"operation"_s, u"new_body"_s}}) &&
           cutFrom(project, cabinet_table::stock(u"own-maple"_s, u"Maple 8/4"_s, u"board"_s, {1.5, 5, 96}), 6, 6) && project.waitForRebuild();
}

} // namespace bookshelf
