/**
 * @file
 * The ghost of woodwork before it is made: the wood that a part gains by a joint and what is cut out of both (SCR-WOOD-03 I2), and the
 * boards of a cabinet, its drawers or a panel (DLG-WOOD-01, SCR-WOOD-05).
 */
#pragma once

#include "scene.h"

#include <QJsonArray>

#include <memory>
#include <vector>

class QColor;

namespace render {
class Drawing;
struct View;
}

/** The shapes of a ghost, for layers of the view; null for one that has nothing. */
struct JointGhost {
    std::shared_ptr<const render::Body> added, removed;        ///< Their faces.
    std::shared_ptr<const render::Body> addedEdges, removedEdges; ///< Their edges: whole lines, and dashes for what is cut out.
    render::Vec3 at;                                           ///< The middle of the first piece, where its sizes are written.
};

/** Makes the ghost of the `pieces` that the view `joint_preview` gives: straight boxes and round bars. */
JointGhost jointGhost(const QJsonArray &pieces);
/** Makes the ghost of straight boards, each with its `low` and its `high` corner. */
JointGhost boardGhost(const QJsonArray &boards);
/** A straight board between two corners, as jointGhost() takes a piece. */
QJsonObject boardPiece(const render::Vec3 &low, const render::Vec3 &high);
/** A point as the views of the core give it: three numbers. */
render::Vec3 vectorIn(const QJsonValue &value);
/** Points as the views of the core give them, as a line that ends where it began. */
std::vector<render::Vec3> closedLine(const QJsonValue &corners);
/** Puts lines into the picture, seen through the parts; nothing for a drawing without lines. */
void addLines(render::View &view, const render::Drawing &lines, const QColor &colour, float width);
/** Makes the ghost of a surface from the corners of its triangles, three for each. */
JointGhost surfaceGhost(const std::vector<render::Vec3> &corners);
/** Puts a ghost into the picture; it is seen through the parts, as most of it lies inside them. */
void addGhost(render::View &view, const JointGhost &ghost, const QColor &tint);
