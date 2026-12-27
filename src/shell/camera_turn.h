/**
 * @file
 * The turns of the 3D view from one place to another.
 */
#pragma once

#include "camera.h"

#include <QObject>
#include <QVariantAnimation>

#include <functional>
#include <optional>
#include <utility>

/**
 * Moves a camera to other views in steps, or at once when the system asks for less motion. It also sees to it that only the axis
 * widget leaves the model tilted: what else orbits first turns it upright (R-VIEW-014 C7).
 */
class CameraTurn : public QObject {
    Q_OBJECT
public:
    /**
     * Moves a camera, which must live longer, while the widget that shows it is visible. Tests can say themselves whether less
     * motion is wanted (R-APP-026 C6).
     */
    CameraTurn(render::Camera &camera, QWidget &view, std::function<bool()> wantsNoMotion = systemWantsNoMotion);

    /** Whether the system asks for less motion. */
    static bool systemWantsNoMotion();
    /** Asks this instead whether less motion is wanted; for tests. */
    void setWantsNoMotion(std::function<bool()> wants) { m_wantsNoMotion = std::move(wants); }
    /** Whether less motion is wanted. */
    bool wantsNoMotion() const { return m_wantsNoMotion(); }

    /** Whether the camera is on its way. */
    bool isRunning() const { return m_steps.state() == QAbstractAnimation::Running; }
    /** Where the camera is going, or is. */
    const render::Camera &target() const { return isRunning() ? m_to : m_camera; }

    /** Goes to another view. With a point to go `around`, that point moves straight on the screen. */
    void goTo(const render::Camera &camera, const std::optional<render::Vec3> &around = {});
    /** Orbits about a point. A tilted model turns upright meanwhile, in steps, and the orbit goes on during them. */
    void orbit(const render::Vec3 &pivot, double azimuth, double elevation);
    /** Stays where the camera is; on the way from a tilt to an upright view it arrives instead, so that no tilt is left. */
    void stop();

signals:
    /** The camera is elsewhere. */
    void moved();

private:
    bool isRighting() const { return isRunning() && m_to.is_upright() && !m_camera.is_upright(); }

    render::Camera &m_camera;
    QWidget &m_view;
    render::Camera m_from, m_to;
    std::function<bool()> m_wantsNoMotion;
    std::optional<render::Vec3> m_around;
    QVariantAnimation m_steps;
};
