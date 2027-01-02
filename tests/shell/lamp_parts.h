// The linkage of a lamp for what shows motion studies: a crank of 6 mm with a motor of 60 rpm, a coupler of 30 mm, a rocker whose length is the
// parameter rocker_l, and 28 mm between the two fixed joints. The same as in the tests of the core (tests/core/motion/study_work.h).
#pragma once

#include "linked_parts.h"

#include <cmath>

namespace lamp_parts {

inline QByteArray turned(double turn, double x, double y, double z = 0) {
    const auto number = [](double value) { return QByteArray::number(value, 'g', 17); };
    return "[" + number(std::cos(turn)) + "," + number(-std::sin(turn)) + ",0," + number(std::sin(turn)) + "," + number(std::cos(turn)) + ",0,0,0,1," + number(x) + "," +
           number(y) + "," + number(z) + "]";
}

inline bool join(Project &project, const QByteArray &moving, const QByteArray &still) {
    return runCommand(project, "add_mate", R"({"type":"revolute","moving":)" + moving + R"(,"still":)" + still + "}");
}

/** Ground, and over it Crank, Coupler and Rocker as inst-1 to inst-4. mate-1 turns the crank, mate-3 the rocker; the crank is drawn at `start` radians. */
inline bool linkage(Project &project, double rocker = 18, double start = 0) {
    constexpr double CRANK = 6, COUPLER = 30, GROUND = 28;
    const auto bar = [&project](int part, const char *name, double length) {
        const auto id = QByteArray::number(part);
        return addBlock(project, part, R"("width":)" + QByteArray::number(length) + R"(,"depth":2,"distance":2)") &&
               runCommand(project, "rename_part", R"({"part":"part-)" + id + R"(","name":")" + name + "\"}");
    };
    const auto put = [&project](int part, const QByteArray &at) {
        return runCommand(project, "insert_instance", R"({"part":"part-)" + QByteArray::number(part) + R"(","at":)" + at + "}");
    };
    const double x = CRANK * std::cos(start), y = CRANK * std::sin(start), apart = std::hypot(GROUND - x, y);
    const double along = (COUPLER * COUPLER - rocker * rocker + apart * apart) / (2 * apart), up = std::sqrt(COUPLER * COUPLER - along * along);
    const double meet = std::atan2(-y, GROUND - x) + std::atan2(up, along);
    const double over = x + COUPLER * std::cos(meet) - GROUND, high = y + COUPLER * std::sin(meet);
    using linked_parts::edge;
    return bar(1, "Ground", GROUND) && bar(2, "Crank", CRANK) && bar(3, "Coupler", COUPLER) && bar(4, "Rocker", rocker) &&
           runCommand(project, "add_parameter", R"({"name":"rocker_l","formula":")" + QByteArray::number(rocker) + R"( mm"})") &&
           runCommand(project, "edit_extrude", R"({"feature":"extrude-4","width":"rocker_l"})") && put(1, turned(0, 0, 0, -2)) && put(2, turned(start, 0, 0)) &&
           put(3, turned(meet, x, y)) && put(4, turned(std::atan2(high, over), GROUND, 0)) &&
           join(project, edge("inst-2", 2, "line-1", "line-4"), edge("inst-1", 1, "line-1", "line-4")) &&
           join(project, edge("inst-3", 3, "line-1", "line-4"), edge("inst-2", 2, "line-1", "line-2")) &&
           join(project, edge("inst-4", 4, "line-1", "line-4"), edge("inst-1", 1, "line-1", "line-2")) &&
           join(project, edge("inst-3", 3, "line-1", "line-2"), edge("inst-4", 4, "line-1", "line-2")) &&
           runCommand(project, "add_drive", R"({"mate":"mate-1","speed":60})");
}

inline bool setRocker(Project &project, const char *length) {
    return runCommand(project, "edit_parameter", R"({"parameter":"parameter-1","formula":")" + QByteArray(length) + "\"}");
}

} // namespace lamp_parts
