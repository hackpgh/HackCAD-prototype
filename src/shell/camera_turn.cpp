#include "camera_turn.h"

#include <QGuiApplication>
#include <QStyleHints>
#include <QWidget>

#include <functional>
#include <optional>
#include <utility>

#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
#include <QAccessibilityHints>
#endif

namespace {

constexpr int TURN = 200; // milliseconds that a jump to a view takes; with the last picture less than 300

} // namespace

bool CameraTurn::systemWantsNoMotion() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
    return QGuiApplication::styleHints()->accessibility()->motionPreference() == Qt::MotionPreference::ReducedMotion;
#else
    return false; // Qt does not know
#endif
}

CameraTurn::CameraTurn(render::Camera &camera, QWidget &view, std::function<bool()> wantsNoMotion)
    : QObject(&view), m_camera(camera), m_view(view), m_wantsNoMotion(std::move(wantsNoMotion)) {
    m_steps.setDuration(TURN);
    m_steps.setStartValue(0.0);
    m_steps.setEndValue(1.0);
    m_steps.setEasingCurve(QEasingCurve::InOutQuad);
    connect(&m_steps, &QVariantAnimation::valueChanged, this, [this](const QVariant &part) {
        m_camera = render::between(m_from, m_to, part.toDouble(), m_around);
        emit moved();
    });
}

void CameraTurn::goTo(const render::Camera &camera, const std::optional<render::Vec3> &around) {
    m_steps.stop();
    if (m_wantsNoMotion() || !m_view.isVisible()) {
        m_camera = camera;
        emit moved();
        return;
    }
    m_from = m_camera;
    m_to = camera;
    m_around = around;
    m_steps.start();
}

void CameraTurn::orbit(const render::Vec3 &pivot, double azimuth, double elevation) {
    if (isRighting())
        return m_to.orbit(pivot, azimuth, elevation);
    m_steps.stop();
    auto to = m_camera;
    to.make_upright(pivot);
    to.orbit(pivot, azimuth, elevation);
    if (!m_camera.is_upright())
        return goTo(to, pivot);
    m_camera = to;
    emit moved();
}

void CameraTurn::stop() {
    const bool arrives = isRighting();
    m_steps.stop();
    if (!arrives)
        return;
    m_camera = m_to;
    emit moved();
}
