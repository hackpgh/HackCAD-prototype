/**
 * @file
 * Bodies as they lie on the bed, and the overhangs that need supports, as the view and the cards draw them (SCR-PRINT-01.E5, S3,
 * SCR-PRINT-02.E1, I2).
 */
#pragma once

#include "scene.h"

#include <QColor>
#include <QImage>
#include <QJsonArray>
#include <QJsonValue>
#include <QSize>

#include <array>
#include <memory>
#include <optional>

namespace print_meshes {

/** How a body lies on the bed, as the core writes it: three rows of a turn, then the shift, so that a point p lies at turn·p + shift. */
using Placement = std::array<double, 12>;

/** The placement in a value of the core; nothing when it is not twelve numbers. */
std::optional<Placement> placementOf(const QJsonValue &value);
/** Where a point of the body lies on the bed. */
render::Vec3 placed(const Placement &at, const render::Vec3 &point);
/** The body as it lies on the bed, with its faces and edges. */
std::shared_ptr<const render::Body> placedBody(const render::Body &body, const Placement &at);
/**
 * Triangles and lines given as x, y, z of each point, three points a triangle and two a line: a surface of one face, moved by `lift` off
 * the body it lies on, so that it is seen over it.
 */
std::shared_ptr<const render::Body> surfaceOf(const QJsonArray &triangles, const QJsonArray &lines, const render::Vec3 &lift);
/** The body as it stands on the bed, seen from the front: its outline filled with a colour over a line for the bed, fitted into a size. */
QImage standingPicture(const render::Body &body, const Placement &at, QSize size, const QColor &colour, const QColor &bed);

} // namespace print_meshes
