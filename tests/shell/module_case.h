// Modules and a case around one, as the tests of the modules and their pictures use them.
#pragma once

#include "project.h"
#include "sketch_command.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointF>

namespace module_case {

using namespace Qt::StringLiterals;

inline bool run(Project &project, const QString &type, const QJsonObject &args) {
    return project.execute(commandText(type, args, {})) && project.waitForRebuild(120000);
}

/** The place of a module that is not turned. */
inline QJsonArray at(double x, double y, double z) { return {1, 0, 0, 0, 1, 0, 0, 0, 1, x, y, z}; }

/** Inserts a part of the built-in library, as the shelf does. */
inline bool insert(Project &project, const QString &part, double x, double y, double z = 0) {
    QFile file(u"" HACKCAD_DATA "/library/"_s + part + u".json"_s);
    return file.open(QIODevice::ReadOnly) && run(project, u"insert_part"_s, {{u"file"_s, QString::fromUtf8(file.readAll())}, {u"as"_s, u"part"_s}, {u"at"_s, at(x, y, z)}});
}

/** The four lines of a rectangle as a sketch takes them. */
inline QJsonArray rectangle(QPointF low, QPointF high) {
    const QList<QPointF> corners{low, {high.x(), low.y()}, high, {low.x(), high.y()}};
    QJsonArray lines;
    for (int i = 0; i < 4; ++i) {
        const auto from = corners[i], to = corners[(i + 1) % 4];
        lines << QJsonObject{{u"id"_s, u"line-%1"_s.arg(i + 1)}, {u"kind"_s, u"line"_s}, {u"start"_s, QJsonArray{from.x(), from.y()}}, {u"end"_s, QJsonArray{to.x(), to.y()}}};
    }
    return lines;
}

/** Cuts a rectangle on a plane out of the case; `number` counts the sketches. */
inline bool cutOut(Project &project, int number, const QJsonObject &plane, QPointF low, QPointF high, QJsonObject how) {
    how.insert(u"part"_s, u"part-1"_s);
    how.insert(u"sketch"_s, u"sketch-%1"_s.arg(number));
    how.insert(u"regions"_s, QJsonArray{u"line-1+line-2+line-3+line-4"_s});
    how.insert(u"operation"_s, u"cut"_s);
    how.insert(u"body"_s, u"extrude-1"_s);
    return run(project, u"add_sketch"_s, {{u"part"_s, u"part-1"_s}, {u"attachment"_s, plane}, {u"entities"_s, rectangle(low, high)}, {u"constraints"_s, QJsonArray()}}) &&
           run(project, u"add_extrude"_s, how);
}

/** An ESP32-C3 SuperMini in an open case, 3 mm from its walls, with a hole before its USB port. */
inline bool superMiniInCase(Project &project) {
    constexpr double USB_UP = 5.68; // over the lowest plastic
    return run(project, u"create_part"_s, {{u"name"_s, u"Case"_s}}) &&
           run(project, u"add_extrude"_s, {{u"part"_s, u"part-1"_s}, {u"width"_s, 40}, {u"depth"_s, 40}, {u"distance"_s, 25}}) &&
           cutOut(project, 1, {{u"plane"_s, u"top"_s}, {u"offset"_s, 3}}, {8, 3.84}, {32, 34.26}, {{u"distance"_s, 30}}) &&
           cutOut(project, 2, {{u"plane"_s, u"front"_s}, {u"offset"_s, 0}}, {15, 8 + USB_UP - 2.5}, {25, 8 + USB_UP + 2.5}, {{u"distance"_s, 60}, {u"direction"_s, u"symmetric"_s}}) &&
           insert(project, u"esp32-c3-supermini"_s, 20, 20, 8);
}

} // namespace module_case
