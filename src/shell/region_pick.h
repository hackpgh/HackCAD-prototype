/**
 * @file
 * Picking closed regions and curves of the sketches in the 3D view, for the tools of the Model tab that take them (Extrude, Revolve,
 * Sweep and Loft: R-FEAT-004 to R-FEAT-007).
 */
#pragma once

#include "drawing.h"
#include "scene.h"
#include "sketch_canvas.h"

#include <QPointF>
#include <QString>
#include <QStringList>

#include <optional>
#include <vector>

class Viewport;

/** A region of a sketch under the pointer. */
struct RegionHit {
    QString sketch, region;
    double along = 0; ///< How far from the eye.
};

/** A curve of a sketch near the pointer. */
struct CurveHit {
    QString sketch, curve;
    bool isConstruction = false;
    double away = 0; ///< In pixels from the pointer.
};

/** Whether a point of a sketch lies in a region: inside its outer outline and in none of its holes. */
bool isInRegion(const SketchState::Region &region, const render::Vec2 &point);
/** The area inside an outline, without its sign. */
double areaOfOutline(const std::vector<render::Vec2> &outline);
/** Adds the outlines of a region to a drawing, each closed. */
void addOutlines(render::Drawing &drawing, const SketchState::Region &region);

/** The nearest region under a point of the view; in one sketch the smallest, as one may lie in another one that does not count it as a hole. */
std::optional<RegionHit> regionAt(const Viewport &viewport, const std::vector<SketchState> &sketches, const QPointF &at);
/** The face of the model under a point of the view. */
std::optional<render::Hit> faceAt(const Viewport &viewport, const QPointF &at);
/**
 * The core's view `face_name` of a face, with its name as `face` and whether it is `flat`; empty when it has none.
 * @param why gets the reason then, when not null
 */
QJsonObject nameOfFace(const Project &project, const render::Item &face, QString *why = nullptr);
/** Which way a face of the model looks, away from its body, when it is flat; nothing for a curved one and one that is not there. */
std::optional<render::Vec3> flatNormal(const render::Scene &scene, const render::Item &face);
/** Whether a face of the model lies in front of a point of a sketch `along` mm from the eye, under a point of the view. */
bool isHiddenAt(const Viewport &viewport, const QPointF &at, double along);
/** The region under the pointer, when no face of the model lies in front of it. */
std::optional<RegionHit> visibleRegionAt(const Viewport &viewport, const std::vector<SketchState> &sketches, const QPointF &at);
/**
 * The line, arc, circle, ellipse or spline of a sketch nearest to a point of the view, within `reach` pixels; of `only` when it is
 * not empty.
 */
std::optional<CurveHit> curveAt(const Viewport &viewport, const std::vector<SketchState> &sketches, const QPointF &at, double reach,
                                const QString &only = {});
/**
 * The regions of a sketch that make a part when all are extruded: those inside an even number of the others' outer outlines, so that
 * a plate with holes is picked without the discs that fill them, and an island in a hole is picked again (#249).
 */
QStringList materialRegions(const SketchState &sketch);
/** The construction lines of a sketch: lines, not arcs or circles. */
QStringList constructionLines(const SketchState &sketch);
