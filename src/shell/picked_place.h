/**
 * @file
 * A place on a placed part, as a click in the view picks it for a joint or a gear.
 */
#pragma once

#include "scene.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <optional>

class AssemblyWork;
class Project;
class Viewport;

/** What was clicked, or why it cannot be taken. */
struct PickedPlace {
    render::Item item;  ///< It in the view.
    render::Vec3 point; ///< Where, in the project.
    QString path;       ///< The instance that it is on.
    QJsonObject pick;   ///< As the commands of joints take it; empty when it cannot be taken.
    QString words;      ///< "Rail · edge".
    QString sort;       ///< `line`, `plane` or `point`.
    QString problem;

    /** What is at a point of the view and in the open sub-assembly, without asking the core for more. */
    static std::optional<render::Item> under(const Viewport &view, const AssemblyWork &work, const QPointF &at);
    /** Picks it; nothing when nothing of the open sub-assembly is there. */
    static std::optional<PickedPlace> at(const Viewport &view, const AssemblyWork &work, const Project &project, const QPointF &at);
};
