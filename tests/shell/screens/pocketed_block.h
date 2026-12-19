// A block with pockets for the screens of the history: rectangles in sketches, and pockets cut from the top down. Used by
// model_split.cpp (SCR-MODEL-03) and model_edit.cpp (SCR-MODEL-04).
#pragma once

#include "left_behind.h"
#include "project.h"
#include "screen_states.h"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace pocketed {

using Qt::StringLiterals::operator""_s;

inline QByteArray number(double value) { return QByteArray::number(value, 'g', 17); }

inline QByteArray rectangle(double x, double y, double w, double h) {
    const auto corner = [](double cx, double cy) { return "[" + number(cx) + "," + number(cy) + "]"; };
    const QByteArray corners[] = {corner(x, y), corner(x + w, y), corner(x + w, y + h), corner(x, y + h)};
    QByteArray all;
    for (int i = 0; i < 4; ++i)
        all += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(i + 1) + R"(","kind":"line","start":)" + corners[i] +
               R"(,"end":)" + corners[(i + 1) % 4] + "}";
    return all;
}

inline bool sketch(Project &project, const QByteArray &entities) {
    return runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + entities + R"(],"constraints":[]})");
}

// A pocket from the top of the block down.
inline bool cut(Project &project, const QByteArray &sketch, double depth) {
    const auto text = project.query(u"sketch"_s, R"({"sketch":")" + sketch + "\"}");
    const auto regions = QJsonDocument::fromJson(text.value_or(QByteArray())).object()[u"regions"_s].toArray();
    return !regions.isEmpty() &&
           runCommand(project, "add_extrude", R"({"part":"part-1","sketch":")" + sketch + R"(","regions":[")" +
                                                  regions[0][u"name"_s].toString().toUtf8() +
                                                  R"("],"operation":"cut","reverse":true,"offset":-20,"distance":)" + number(depth) + "}");
}

} // namespace pocketed
