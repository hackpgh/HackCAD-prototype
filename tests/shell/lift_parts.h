// The top of a coffee table on lift-top mechanisms, for what shows whether their springs match it (R-MOT-015).
#pragma once

#include "driven_parts.h"

namespace lift_parts {

using driven_parts::shelf;
using driven_parts::shifted;

/** Kilograms in a pound. */
constexpr double LB = 0.45359237;
/** The panel has this volume for each mm of its thickness, in cubic metres; it is 600 x 400. */
constexpr double VOLUME = 0.6 * 0.4 * 0.001;
/** How thick it is at first. */
constexpr double THICK = 18;

/** The flat face that a library part or the end of a block has by this name. */
inline QByteArray face(const QByteArray &place, const QByteArray &step, const QByteArray &name) {
    return R"({"place":")" + place + R"(","on":"face","name":{"feature":")" + step + R"(","path":")" + step + "/" + name + R"("}})";
}

inline bool fasten(Project &project, const QByteArray &moving, const QByteArray &still) {
    return runCommand(project, "add_mate", R"({"type":"fastened","moving":)" + moving + R"(,"still":)" + still + "}");
}

/** What a part is said to weigh for its size, in kg per cubic metre; 0 takes that away. */
inline bool dense(Project &project, int part, double density) {
    return runCommand(project, "set_weight", R"({"part":"part-)" + QByteArray::number(part) + (density > 0 ? R"(","density":)" + QByteArray::number(density, 'g', 12) + "}" : R"(","clear":true})"));
}

/** How thick the panel is. */
inline bool thick(Project &project, double mm) { return runCommand(project, "edit_extrude", R"({"feature":"extrude-2","distance":)" + QByteArray::number(mm, 'g', 12) + "}"); }

/** The panel is cut from a sheet that nobody has chosen, so that nothing tells its weight. */
inline bool cut(Project &project) { return runCommand(project, "set_process", R"({"bodies":["extrude-2"],"process":"cut"})"); }

/** "Apron" (part-1: inst-1, inst-4) and "Lift panel" (part-2: inst-3), which weighs this much, on the mechanisms inst-2 and inst-5 for 14 to 22 lb;
    without `pair` there is only the first. */
inline bool table(Project &project, double pounds, bool pair = true) {
    const QByteArray top = "region(line-1,line-2,line-3,line-4)/end", bottom = "region(line-1,line-2,line-3,line-4)/start";
    const auto lifter = [&](const QByteArray &id, double along) { return driven_parts::shelfPart(project, shelf(QStringLiteral("lift-top-mechanism")), shifted(along, 0, 20)) && fasten(project, face(id, "library_part-1", "face-4"), face(along > 200 ? "inst-4" : "inst-1", "extrude-1", top)); };
    const auto apron = [&](double along) { return runCommand(project, "insert_instance", R"({"part":"part-1","at":)" + shifted(along, 0, 0) + "}"); };
    return addBlock(project, 1, R"("width":200,"depth":40,"distance":20)") && addBlock(project, 2, R"("width":600,"depth":400,"distance":18)") &&
           runCommand(project, "rename_part", R"({"part":"part-1","name":"Apron"})") && runCommand(project, "rename_part", R"({"part":"part-2","name":"Lift panel"})") &&
           runCommand(project, "set_units", R"({"units":"in_decimals"})") && (pounds <= 0 || dense(project, 2, pounds * LB / (VOLUME * THICK))) && apron(0) && lifter("inst-2", 100) &&
           runCommand(project, "insert_instance", R"({"part":"part-2","at":[1,0,0,0,0,1,0,-1,0,0,60,400]})") && // it lies on the plates of the mechanisms
           fasten(project, face("inst-3", "extrude-2", bottom), face("inst-2", "library_part-1", "face-6")) &&
           (!pair || (apron(250) && lifter("inst-5", 350) && fasten(project, face("inst-5", "library_part-1", "face-6"), face("inst-3", "extrude-2", bottom))));
}

} // namespace lift_parts
