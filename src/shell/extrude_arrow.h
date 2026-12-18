/**
 * @file
 * The arrow and the floating value of Extrude in the 3D view (SCR-MODEL-05 E8): where they are, how a drag along the arrow reads, and
 * how they are drawn. Knows nothing of the panel or the project.
 */
#pragma once

#include "camera.h"
#include "renderer.h"
#include "vec.h"

#include <QPointF>
#include <QString>

#include <memory>
#include <optional>

struct ViewColours;

/**
 * A small arrow that stands on the end of the extrude, at the middle of the picked regions, and points the way it goes, with the
 * distance beside its tip. Dragging it moves the end along the normal of the sketch.
 */
class ExtrudeArrow {
public:
    /** The arrow of regions whose middle is `base`, in a sketch with this normal, of length 1. */
    void place(const render::Vec3 &base, const render::Vec3 &normal);
    /** Takes the arrow away. */
    void forget() { m_placed = false; }
    /** Whether it is placed. */
    bool isPlaced() const { return m_placed; }

    /** Whether a point of the view is on the arrow of an extrude this long, in pixels as the camera sees them. */
    bool isOn(const QPointF &at, const render::Camera &camera, const render::Size &size, double distance) const;
    /** How long the extrude is whose end is nearest to the line under a point of the view; nothing while one looks along the arrow. */
    std::optional<double> distanceAt(const QPointF &at, const render::Camera &camera, const render::Size &size) const;
    /** Where the tip of the arrow of an extrude this long is in the view. */
    render::Vec2 tip(const render::Camera &camera, const render::Size &size, double distance) const {
        return camera.project(seen(camera, size, distance).tip, size).at;
    }
    /** How many millimetres one pixel covers where the arrow stands. */
    double pixel(const render::Camera &camera, const render::Size &size) const { return camera.pixel(m_base, size); }

    /**
     * The step of a drag at a zoom where a pixel covers `pixel` millimetres (R-FEAT-009 C4): 0.1, 0.5, 1 or 5 mm, or 1/32, 1/16, 1/8 or
     * 1/4 in, the smallest one that is a few pixels long.
     */
    static double step(double pixel, bool inches);

    /**
     * Adds the arrow of an extrude this long to the picture, with the value beside its tip; a cut shows its icon there (S2).
     * @param ratio the device pixels of one pixel of the view
     */
    void draw(render::View &view, const ViewColours &colours, const render::Size &size, double ratio, double distance,
              const QString &value, bool cuts);

private:
    struct Seen {
        render::Vec3 foot, tip;
    };
    Seen seen(const render::Camera &camera, const render::Size &size, double distance) const;

    bool m_placed = false;
    render::Vec3 m_base, m_normal{0, 0, 1};
    QString m_text;     ///< Of the picture of the value that is kept.
    bool m_cuts = false;
    double m_ratio = 0;
    std::shared_ptr<const render::Image> m_value;
};
