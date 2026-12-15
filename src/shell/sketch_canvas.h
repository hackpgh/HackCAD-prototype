/**
 * @file
 * What the 3D view shows of a sketch, and where it is seen from.
 */
#pragma once

#include "drawing.h"
#include "project.h"
#include "renderer.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

#include <memory>
#include <optional>
#include <vector>

struct ViewColours;

/** A sketch as the view `sketch` of the core gives it. */
struct SketchState {
    QString id, name, part;
    bool lostFace = false; ///< Then the place is the last one that is known.
    render::Plane place;
    double width = 0, height = 0; ///< Of the face, along x and across; 0 on a plane.
    QJsonArray entities;
    QJsonObject attachment; ///< Empty for the Top plane.
};

/** Reads a sketch; nothing when there is none with this ID. */
std::optional<SketchState> readSketch(const Project &project, const QString &id);
/** A plane as the core writes it. */
render::Plane readPlane(const QJsonObject &plane);
/** Three numbers as the core writes them. */
render::Vec3 readVector(const QJsonArray &numbers);
/** The steps of a grid for the units of a project. */
render::GridSteps gridSteps(const Project &project);

/**
 * A camera that looks straight at a plane and shows a rectangle around its origin, all shapes on it and one more point. It is upright; from above
 * or below it stands so that a direction of the sketch is level, as near to the front view as that goes.
 */
render::Camera straightOn(const SketchState &sketch, const render::Camera &now, const render::Size &view,
                          const std::optional<render::Vec3> &also = {});

/** Adds the grid, the origin and the shapes of a sketch to the view, SCR-SKETCH-01.E3, and a plane that is on offer. */
class SketchCanvas {
public:
    /** Shows a sketch, or none. */
    void show(std::optional<SketchState> sketch);
    /** Shows a piece of a plane around a point of it, or none. */
    void offer(std::optional<render::Plane> plane);
    /** Adds them to a picture. */
    void draw(render::View &view, const ViewColours &colours, render::GridSteps steps);

private:
    void drawGrid(render::View &view, const ViewColours &colours, render::GridSteps steps);

    std::optional<SketchState> m_sketch;
    std::optional<render::Plane> m_offer;
    std::shared_ptr<const render::Body> m_grid, m_origin, m_shapes, m_offered;
    double m_step = 0, m_originPixel = 0, m_offerPixel = 0;
    render::Vec2 m_middle;
    int m_lines = 0;
};
