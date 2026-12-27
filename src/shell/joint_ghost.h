/**
 * @file
 * The ghost of a joint before it is made (SCR-WOOD-03 I2): the wood that a part gains and what is cut out of both.
 */
#pragma once

#include "scene.h"

#include <QJsonArray>

#include <memory>

/** The shapes of a ghost, for layers of the view; null for one that has nothing. */
struct JointGhost {
    std::shared_ptr<const render::Body> added, removed;        ///< Their faces.
    std::shared_ptr<const render::Body> addedEdges, removedEdges; ///< Their edges: whole lines, and dashes for what is cut out.
    render::Vec3 at;                                           ///< The middle of the first piece, where its sizes are written.
};

/** Makes the ghost of the `pieces` that the view `joint_preview` gives: straight boxes and round bars. */
JointGhost jointGhost(const QJsonArray &pieces);
