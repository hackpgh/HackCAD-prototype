/**
 * @file
 * The axes that Revolve can turn about besides the lines of a sketch (R-FEAT-005 C1, SCR-MODEL-13.E2): the X, Y and Z lines of the
 * origin, and the x and y of the profile's sketch where they are not one of those.
 */
#pragma once

#include "drawing.h"
#include "sketch_canvas.h"

#include <QPointF>
#include <QString>

#include <optional>
#include <utility>
#include <vector>

class Viewport;

/** An axis that is not a line of a sketch, as drawn and picked in the 3D view. */
struct RevolveAxis {
    QString name;  ///< As the core takes it: "origin-x", "origin-y", "origin-z", "x" or "y".
    int colour = 0; ///< Of the axis widget: 0 X red, 1 Y green, 2 Z blue.
    render::Vec3 from, to;
};

/** The X, Y and Z lines of the origin from -half to +half; then the x and y of a sketch through its origin, unless they are one of those. */
std::vector<RevolveAxis> revolveAxes(double half, const SketchState *sketch);
/** How far from the origin the axes reach: as the origin planes about the bodies (render::origin_plane_half), or 10 % past every sketch. */
double axisHalf(const Viewport &viewport, const std::vector<SketchState> &sketches);
/** The axis nearest a point of the view within `reach` pixels where no face of the model lies in front of it. */
std::optional<RevolveAxis> axisAt(const Viewport &viewport, const std::vector<RevolveAxis> &axes, const QPointF &at, double reach);
/** Whether a name is one of an axis of the origin or of the sketch, rather than of a line. */
bool isRevolveAxis(const QString &name);
/** Two points of an axis of the origin or of the sketch in the sketch, when it lies in its plane; nothing when it does not. */
std::optional<std::pair<render::Vec2, render::Vec2>> axisInSketch(const SketchState &sketch, const QString &name);
/** An axis as the panel and the hint bar name it: "X", "Y", "Z", "Sketch x" and "Sketch y". */
QString axisWords(const QString &name);
