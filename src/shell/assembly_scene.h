/**
 * @file
 * The assembly as the 3D view draws it: every instance from the one mesh of its source (R-ASM-003 C1, C4).
 */
#pragma once

#include "assembly_list.h"

#include "scene.h"

#include <QHash>
#include <QSet>
#include <QString>

#include <memory>
#include <optional>
#include <set>
#include <string>

/** Builds the scene of the assembly. A body in it is called after the instance and the body of its source: "inst-4/inst-2:extrude-1". */
namespace assembly_scene {

/** What is drawn in another way than as it stands. */
struct Look {
    /** Folded sub-assemblies, by path, that are drawn with lighter meshes. */
    QSet<QString> simplified;
    /** The meshes whose lighter ones were made already; those of others are drawn in full. */
    std::set<std::shared_ptr<const render::Body>> ready;
    /** What is being dragged, by path, and how far, in the project. */
    QSet<QString> dragged;
    render::Vec3 by;
    /** Instances that stand elsewhere for now, by ID, each in its parent: what a drag or a joint that is tried moves (R-ASM-005 C8). */
    QHash<QString, render::Placement> moved;
};

/** How far the outer size of a simplified sub-assembly may be from its own, as a share of it (R-ASM-003 C4). */
inline constexpr double SIZE_SHARE = 0.01;

/** The scene of what is seen, from the meshes of the project's bodies. */
render::Scene build(const AssemblyList &list, const render::Scene &bodies, const Look &look);
/** What a body is called in the scene. */
std::string idOf(const QString &path, const QString &body);
/** The instance that a body of the scene belongs to. */
QString pathOf(const std::string &id);
/** The body of the project that a body of the scene shows. */
std::string bodyOf(const std::string &id);
/** The box around what stands at one of these paths or in it, or around everything for no paths; nothing when nothing of it is seen. */
std::optional<render::Bounds> boundsOf(const render::Scene &scene, const QStringList &paths);

} // namespace assembly_scene
