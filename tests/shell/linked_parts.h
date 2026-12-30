// A frame with wheels that turn on its corners and carriages that slide along its edges, for what shows links and motors.
#pragma once

#include "model.h"
#include "project.h"

#include <QByteArray>

namespace linked_parts {

// The upright edge of a block between two neighbouring sides, or with "end" the upper one along a side.
inline QByteArray edge(const char *place, int part, const char *one, const char *other) {
    const auto step = "extrude-" + QByteArray::number(part);
    const auto name = [&](const QByteArray &side) { return step + (side == "end" ? "/region(line-1,line-2,line-3,line-4)/end" : "/" + side + "/side"); };
    return R"({"place":")" + QByteArray(place) + R"(","on":"edge","name":{"feature":")" + step + R"(","path":")" + name(one) + "+" + name(other) + R"("}})";
}

// "Frame" (part-1, 300 x 200 x 10) and "Wheel" (part-2, 20 x 20 x 20).
inline bool parts(Project &project) {
    addBlock(project, 1, R"("width":300,"depth":200,"distance":10)");
    addBlock(project, 2, R"("width":20,"depth":20,"distance":20)");
    return runCommand(project, "rename_part", R"({"part":"part-1","name":"Frame"})") && runCommand(project, "rename_part", R"({"part":"part-2","name":"Wheel"})");
}

inline bool put(Project &project, int part, double x, double y, double z) {
    return runCommand(project, "insert_instance",
                      R"({"part":"part-)" + QByteArray::number(part) + R"(","at":[1,0,0,0,1,0,0,0,1,)" + QByteArray::number(x) + "," + QByteArray::number(y) + "," +
                          QByteArray::number(z) + "]}");
}

// Frame (inst-1); mate-1 and mate-2 turn inst-2 and inst-3 on its front corners; mate-3 slides inst-4 along its front edge, to 60 mm at most.
inline bool joined(Project &project) {
    return parts(project) && put(project, 1, 0, 0, 0) && put(project, 2, 0, 0, 20) && put(project, 2, 300, 0, 20) && put(project, 2, 60, 0, 20) &&
           runCommand(project, "add_mate",
                      R"({"type":"revolute","moving":)" + edge("inst-2", 2, "line-1", "line-4") + R"(,"still":)" + edge("inst-1", 1, "line-1", "line-4") + "}") &&
           runCommand(project, "add_mate",
                      R"({"type":"revolute","moving":)" + edge("inst-3", 2, "line-1", "line-4") + R"(,"still":)" + edge("inst-1", 1, "line-1", "line-2") + "}") &&
           runCommand(project, "add_mate",
                      R"({"type":"slider","moving":)" + edge("inst-4", 2, "line-1", "end") + R"(,"still":)" + edge("inst-1", 1, "line-1", "end") +
                          R"(,"limits":{"travel":{"lowest":null,"highest":60}}})");
}

} // namespace linked_parts
