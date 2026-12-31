// A carriage for a pair of gears, for what shows how gears are made, changed and driven.
#pragma once

#include "model.h"
#include "project.h"

#include <QByteArray>

namespace geared_parts {

// The upper side of the block of part-1.
inline const QByteArray TOP = R"({"place":"inst-1","on":"face","name":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})";

// "Carriage" (part-1, 200 x 160 x 6) as inst-1, with its corner at 0,0.
inline bool carriage(Project &project) {
    addBlock(project, 1, R"("width":200,"depth":160,"distance":6)");
    return runCommand(project, "rename_part", R"({"part":"part-1","name":"Carriage"})") && runCommand(project, "insert_instance", R"({"part":"part-1"})");
}

// Two bores of 8 mm in the carriage, for shafts that are 40 mm apart: at 60,80 and at 100,80.
inline bool bores(Project &project) {
    return runCommand(project, "add_hole",
                      R"({"part":"part-1","face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},)"
                      R"("kind":"simple","size":"custom","diameter":8,"through":true,"positions":[{"x":60,"y":80},{"x":100,"y":80}]})");
}

// The large gear in the middle of the carriage, and the pinion to its right: link-1, with the gears inst-2 and inst-3.
inline bool pair(Project &project, const QByteArray &more = {}) {
    return runCommand(project, "add_gear_pair", R"({"host":)" + TOP + R"(,"at":[80,80,6])" + more + "}");
}

} // namespace geared_parts
