/**
 * @file
 * The turned parts of a project (R-WOOD-013).
 */
#pragma once

#include <QJsonObject>
#include <QStringList>

class Project;
class QString;

namespace turned_parts {

/** Whether a part of the project is turned. */
bool any(const Project &project);
/** The bodies that are turned, in the order of the parts. */
QStringList bodies(const Project &project);
/** The turning profile that a step `turning` takes. */
QString sketchOf(const Project &project, const QString &step);
/** The core's view `turning` of a profile. @param more what else it is asked, such as `square` */
QJsonObject read(const Project &project, const QString &sketch, QJsonObject more = {});

} // namespace turned_parts
