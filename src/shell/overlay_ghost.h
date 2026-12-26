/**
 * @file
 * Shapes that are not in the open sketch yet, or are being moved in it: how the view draws them, and where the pointer puts them.
 */
#pragma once

#include "sketch_canvas.h"
#include "viewport.h"

#include <QJsonArray>
#include <QPointF>
#include <QString>

#include <functional>

/** Draws shapes as the open sketch would show them, at the points that `to` gives: as its own lines, or dashed as a reference. */
void drawGhost(render::View &view, const ViewColours &colours, const SketchState &sketch, const QJsonArray &entities, bool isReference,
               const std::function<render::Vec2(const render::Vec2 &)> &to);

/** Where a held point goes: onto the sketch's origin or a point of its shapes that is near the pointer, but for those of one reference; else under
 *  the pointer, or `otherwise` where the pointer does not meet the plane. */
render::Vec2 ghostPlace(const Viewport &viewport, const SketchState &sketch, const QPointF &pointer, const render::Vec2 &otherwise,
                        const QString &except = {});
