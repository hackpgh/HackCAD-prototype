/**
 * @file
 * What the tools that pick edges in the 3D view share: the edge under a click and the edges the core names for one (SCR-MODEL-06,
 * SCR-MODEL-12).
 */
#pragma once

#include "edges_panel.h"

#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QString>

#include <cstdint>
#include <functional>
#include <optional>

class Project;
class Viewport;

namespace edge_pick {

/** The edge a click landed on: the body it belongs to and its number there. */
struct Hit {
    QString body;
    std::uint32_t number = 0;
};

/**
 * The edge of a body under a point of the view, within the reach of the pointer at the interface scale; nothing when the click landed
 * on a face or on nothing.
 */
std::optional<Hit> edgeAt(const Viewport &viewport, const QPointF &at);

/**
 * A click while a tool that picks edges is on: the faces are not picked, so the click is always taken; `then` is called with the edge
 * under it when there is one. On a mesh, which has no edges and is always a reference, `refuse` is called with the reason
 * (R-XCH-008 C5). Returns true.
 */
bool takeClick(const Viewport &viewport, const QPointF &at, const std::function<void(const Hit &)> &then,
               const std::function<void(const QString &)> &refuse);

/**
 * Asks a view of the core for edges (`edge_pick`, `inside_edges`); nothing when it has none, and `problem` then says why, as the core
 * words it or as the query failed.
 */
std::optional<QList<PickedEdge>> ask(Project &project, const QString &view, const QJsonObject &args, QString *problem);

} // namespace edge_pick
