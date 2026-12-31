// A rail along x with a motor and an idler at its ends and a carriage beside it, for what shows belt drives and motors at rail ends.
#pragma once

#include "linked_parts.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace driven_parts {

/** The middle of the belt is as high as this. */
constexpr double LEVEL = 96.5;

/** A part of the library as commands take it. */
inline QJsonObject shelf(const QString &id, const QString &size = {}, const QJsonObject &settings = {}) {
    QFile file(QStringLiteral(HACKCAD_DATA "/library/%1.json").arg(id));
    QJsonObject part{{QStringLiteral("file"), file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString()}};
    if (!size.isEmpty())
        part.insert(QStringLiteral("size"), size);
    if (!settings.isEmpty())
        part.insert(QStringLiteral("settings"), settings);
    return part;
}

inline bool shelfPart(Project &project, const QJsonObject &part, const QByteArray &at) {
    return runCommand(project, "insert_instance", R"({"library":)" + QJsonDocument(part).toJson(QJsonDocument::Compact) + R"(,"at":)" + at + "}");
}

inline QByteArray shifted(double x, double y, double z) {
    return "[1,0,0,0,1,0,0,0,1," + QByteArray::number(x) + "," + QByteArray::number(y) + "," + QByteArray::number(z) + "]";
}

/** The rail (inst-1), 600 mm along x with its top at 120, and a motor (inst-2) that stands apart from it. The table and
    the carriage are drawn and not placed yet: they are the first two parts. */
inline bool rail(Project &project) {
    addBlock(project, 1, R"("width":600,"depth":40,"distance":10)");
    addBlock(project, 2, R"("width":40,"depth":40,"distance":10)");
    return shelfPart(project, shelf(QStringLiteral("v-slot-2040"), QStringLiteral("2040"), {{QStringLiteral("length"), QStringLiteral("600 mm")}}),
                     "[0,0,1,1,0,0,0,1,0,0,0,100]") &&
           shelfPart(project, shelf(QStringLiteral("stepper-motor-nema-17")), shifted(-100, 250, 80));
}

/** An idler this far from the motor's pulley, and a carriage that slides along x over the front run: inst-3, inst-5. */
inline bool carriage(Project &project, double apart) {
    return runCommand(project, "rename_part", R"({"part":"part-1","name":"Table"})") && runCommand(project, "rename_part", R"({"part":"part-2","name":"Carriage"})") &&
           shelfPart(project, shelf(QStringLiteral("gt2-idler"), QStringLiteral("20 teeth")), shifted(apart - 32, 64, LEVEL - 4.5)) &&
           linked_parts::put(project, 1, 0, -200, 0) && linked_parts::put(project, 2, 20, 34, LEVEL + 6.5) &&
           runCommand(project, "add_mate",
                      R"({"type":"slider","moving":)" + linked_parts::edge("inst-5", 2, "line-1", "end") + R"(,"still":)" + linked_parts::edge("inst-4", 1, "line-1", "end") + "}");
}

/** The motor at the start of the rail, with a pulley of 20 teeth: inst-6. */
inline bool motor(Project &project) {
    const QJsonObject wish{{QStringLiteral("motor"), QStringLiteral("inst-2")}, {QStringLiteral("rail"), QStringLiteral("inst-1")},
                           {QStringLiteral("end"), QStringLiteral("start")},    {QStringLiteral("side"), QStringLiteral("back")},
                           {QStringLiteral("out"), 32},                         {QStringLiteral("beside"), 64},
                           {QStringLiteral("pulley"), shelf(QStringLiteral("gt2-pulley"), QStringLiteral("20 teeth"))}};
    return runCommand(project, "snap_motor", QJsonDocument(wish).toJson(QJsonDocument::Compact));
}

/** All of it, with the pulleys this far apart, and the idler this much too high. */
inline bool driven(Project &project, double apart, double higher = 0) {
    return rail(project) && carriage(project, apart) && motor(project) &&
           (higher == 0 || runCommand(project, "move_instances", R"({"instances":["inst-3"],"by":)" + shifted(0, 0, higher) + "}"));
}

/** The belt of driven(), with a clamp on the carriage: link-1. */
inline bool belt(Project &project) {
    const QJsonObject wish{{QStringLiteral("pulley"), QStringLiteral("inst-6")},
                           {QStringLiteral("idlers"), QJsonArray{QStringLiteral("inst-3")}},
                           {QStringLiteral("clamp"), QStringLiteral("inst-5")},
                           {QStringLiteral("clamp_part"), shelf(QStringLiteral("gt2-belt-clamp"))}};
    return runCommand(project, "add_belt_drive", QJsonDocument(wish).toJson(QJsonDocument::Compact));
}

} // namespace driven_parts
