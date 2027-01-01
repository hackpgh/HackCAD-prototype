// The game controller board under a flat shell, as the tests of the tool Cutout and their pictures use it.
#pragma once

#include "module_case.h"

namespace control_case {

using namespace Qt::StringLiterals;

const QString SHELL = u"extrude-1"_s;

/** A plate of a part of its own, which becomes part-1 with the body extrude-1 in an empty project. */
inline bool plate(Project &project, QPointF low, QPointF high, double height, double thick) {
    return module_case::run(project, u"create_part"_s, {{u"name"_s, u"Front shell"_s}}) &&
           module_case::run(project, u"add_sketch"_s, {{u"part"_s, u"part-1"_s}, {u"attachment"_s, QJsonObject{{u"plane"_s, u"top"_s}, {u"offset"_s, height}}}, {u"entities"_s, module_case::rectangle(low, high)}, {u"constraints"_s, QJsonArray()}}) &&
           module_case::run(project, u"add_extrude"_s, {{u"part"_s, u"part-1"_s}, {u"sketch"_s, u"sketch-1"_s}, {u"regions"_s, QJsonArray{u"line-1+line-2+line-3+line-4"_s}}, {u"distance"_s, thick}});
}

/** The controller, 220 x 88 x 1.6 mm with its lower face on 0, and a plate 2 mm thick 8 mm above it. */
inline bool controller(Project &project) {
    return plate(project, {-115, -49}, {115, 49}, 9.6, 2) && module_case::run(project, u"insert_board_template"_s, {{u"template"_s, u"game-controller"_s}});
}

} // namespace control_case
