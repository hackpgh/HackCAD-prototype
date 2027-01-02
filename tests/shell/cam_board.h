// A small circuit board as a drawing program saves it, one SVG file for each layer, and bits for it in the space, for the tests of its
// job. Nobody has these bits: their sizes and speeds are made up.
#pragma once

#include "cam_bits.h"

#include <QFile>
#include <QHash>
#include <QString>

namespace cam_board {

using namespace Qt::StringLiterals;

inline QJsonObject bit(const QString &id, const QString &name, const QString &type, double diameter) {
    const QJsonObject inBoard{{u"chipLoad"_s, 0.01}, {u"depthPerPass"_s, 0.5}, {u"speed"_s, 10000}};
    return {{u"id"_s, id}, {u"name"_s, name}, {u"type"_s, type}, {u"unit"_s, u"mm"_s}, {u"diameter"_s, diameter}, {u"cuttingLength"_s, 12}, {u"reach"_s, 20},
            {u"shank"_s, 3.175}, {u"flutes"_s, 2}, {u"drawer"_s, u"P1"_s}, {u"cutting"_s, QJsonObject{{u"circuit_board"_s, inBoard}}}};
}

inline QJsonObject pointed(const QString &id, const QString &name, double angle, double tip) {
    auto made = bit(id, name, u"v_bit"_s, 3.175);
    made["angle"_L1] = angle;
    made["tipWidth"_L1] = tip;
    return made;
}

/** The bits of a space where boards are milled: a fine and a coarse V-bit, two drills and a small end mill. */
inline bool fill(const QString &space) {
    return cam_bits::write(space, pointed(u"fine"_s, u"30° V-bit, fine tip"_s, 30, 0.1)) && cam_bits::write(space, pointed(u"coarse"_s, u"60° V-bit"_s, 60, 0.2)) &&
           cam_bits::write(space, bit(u"drill-1"_s, u"1 mm drill"_s, u"drill"_s, 1)) && cam_bits::write(space, bit(u"drill-09"_s, u"0.9 mm drill"_s, u"drill"_s, 0.9)) &&
           cam_bits::write(space, bit(u"mill"_s, u"1/16 in flat"_s, u"flat"_s, 1.5875)) && cam_bits::write(space, bit(u"pins"_s, u"1/4 in drill"_s, u"drill"_s, 6.35));
}

/** An SVG drawing of 40 × 30 mm. @param unit `mm`, or nothing for a file that does not say it */
inline QString svg(const QString &inside, const QString &unit = u"mm"_s) {
    return u"<svg xmlns='http://www.w3.org/2000/svg' width='40%1' height='30%1' viewBox='0 0 40 30'>%2</svg>"_s.arg(unit, inside);
}

/**
 * Writes the files of the board into this folder and says where each one is. Six pads in two rows and a trace over the top; the first
 * two pads are 0.25 mm apart, which only the fine bit gets through, the next two only 0.1 mm, which none of the bits does. Beside them `open` has an outline that is not closed, `rings` has holes drawn with a wide
 * line, and `closed` has pads that are drawn as closed lines only.
 */
inline QHash<QString, QString> files(const QString &folder, const QString &unit = u"mm"_s) {
    const auto pad = [](double x, double y) { return u"<circle cx='%1' cy='%2' r='1.25' fill='#c83434'/>"_s.arg(x).arg(y); };
    const auto hole = [](double x, double y, double size, double line = 0.1) { return u"<circle cx='%1' cy='%2' r='%3' fill='none' stroke='#000' stroke-width='%4'/>"_s.arg(x).arg(y).arg(size / 2).arg(line); };
    const auto top = pad(8, 20) + pad(10.75, 20) + pad(22, 20) + pad(24.6, 20) + pad(8, 8) + pad(32, 8) + u"<path d='M8 8L32 8' fill='none' stroke='#c83434' stroke-width='0.8'/>"_s;
    const auto bottom = pad(8, 20) + pad(32, 8);
    const auto holes = hole(8, 20, 1) + hole(10.75, 20, 1) + hole(22, 20, 1) + hole(24.6, 20, 1) + hole(8, 8, 0.9) + hole(32, 8, 0.9);
    const auto rings = hole(8, 20, 1, 0.3) + hole(32, 8, 1, 0.3);
    QString closed;
    for (const auto &[x, y] : {std::pair{8, 20}, {22, 20}, {8, 8}, {32, 8}})
        closed += u"<rect x='%1' y='%2' width='2' height='2' fill='none' stroke='#000' stroke-width='0.15'/>"_s.arg(x - 1).arg(y - 1);
    const auto outline = u"<path d='M0 0L40 0L40 30L0 30Z' fill='none' stroke='#000' stroke-width='0.1'/>"_s;
    const auto open = u"<path d='M0 0L40 0L40 30L0 30L0 0.5' fill='none' stroke='#000' stroke-width='0.1'/>"_s;
    QHash<QString, QString> paths;
    for (const auto &[layer, drawn] : {std::pair{u"top"_s, top}, {u"bottom"_s, bottom}, {u"holes"_s, holes}, {u"outline"_s, outline}, {u"open"_s, open}, {u"rings"_s, rings}, {u"closed"_s, closed}}) {
        QFile file(folder + u"/%1.svg"_s.arg(layer));
        if (!file.open(QIODevice::WriteOnly) || file.write(svg(drawn, unit).toLatin1()) <= 0)
            return {};
        paths.insert(layer, file.fileName());
    }
    return paths;
}

} // namespace cam_board
