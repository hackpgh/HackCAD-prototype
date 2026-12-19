#include "ground_grid.h"

#include "project.h"
#include "settings.h"
#include "sketch_canvas.h"
#include "sketch_part.h"
#include "theme.h"
#include "viewport.h"

#include <QAction>
#include <QColor>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <optional>

namespace {

render::Colour colour(const QColor &c, double strength) { return {c.redF(), c.greenF(), c.blueF(), static_cast<float>(strength)}; }

constexpr double AXIS_STRENGTH = 0.5; // of the lines through the origin (C2)
const render::Plane GROUND;           // the Top plane, z = 0

} // namespace

GroundGrid::GroundGrid(const ModeHost &host)
    : QObject(&host.viewport), m_project(host.project), m_settings(host.settings), m_view(host.viewport),
      m_sketch(host.modes.find<SketchPart>()), m_show(new QAction(tr("Show grid"), this)) {
    m_show->setObjectName(QStringLiteral("SCR-SHELL-06.E13"));
    m_show->setCheckable(true);
    m_show->setChecked(m_settings.showsGrid());
    m_show->setToolTip(tr("A grid on the ground plane in the 3D view"));
    connect(m_show, &QAction::triggered, &m_settings, &Settings::setShowsGrid);
    connect(&m_settings, &Settings::gridChanged, this, [this] {
        m_show->setChecked(m_settings.showsGrid());
        m_view.update();
    });
    connect(&m_project, &Project::unitsChanged, &m_view, qOverload<>(&QWidget::update));
    m_view.addLayer(*this, Rank::Ground);
    m_view.keep(*this);
    join(host.modes);
}

double GroundGrid::strength(const render::Camera &camera) {
    const double degrees = std::asin(std::min(1.0, std::abs(camera.back().z))) * 180 / std::numbers::pi;
    return std::clamp((degrees - NONE) / (FULL - NONE), 0.0, 1.0);
}

QList<ModeMenuItem> GroundGrid::menuItems() const { return {{QStringLiteral("viewMenu"), m_show}}; }

void GroundGrid::draw(render::View &view, const ViewColours &colours) {
    const double strength = m_settings.showsGrid() && !(m_sketch && m_sketch->isOpen()) ? GroundGrid::strength(view.camera) : 0;
    const render::Vec2 middle{view.size.width / 2, view.size.height / 2};
    const auto ray = view.camera.ray(middle, view.size);
    const auto seen = strength > 0 ? render::meet(ray, GROUND) : std::nullopt;
    if (!seen || dot(*seen - ray.from, ray.direction) <= 0) // looking away from the plane
        return tell({});

    const auto span = render::grid_span(view.camera, view.size, GROUND, *seen, APART * view.scale, gridSteps(m_project), 0.75);
    if (span != m_span || !m_bands.front().lines)
        build(span);
    const auto units = m_project.units().id;
    if (units != m_units || m_stepText.isEmpty()) {
        m_units = units;
        m_stepText = (units == QLatin1String("mm") ? tr("%1 mm") : tr("%1 in")).arg(m_project.show(span.step).text);
    }
    const auto add = [&](const std::shared_ptr<const render::Body> &body, const QColor &c, double part) {
        if (body)
            view.layers.push_back({.body = body, .fill = {}, .line = colour(c, part * strength), .width = 1, .over = false});
    };
    for (std::size_t i = 0; i < BANDS.size(); ++i)
        add(m_bands[i].lines, colours.grid, FADE[i]);
    add(m_bands.front().along_x, colours.axes[0].strong, AXIS_STRENGTH);
    add(m_bands.front().along_y, colours.axes[1].strong, AXIS_STRENGTH);
    add(m_axesOutside.along_x, colours.axes[0].strong, AXIS_STRENGTH / 2);
    add(m_axesOutside.along_y, colours.axes[1].strong, AXIS_STRENGTH / 2);
    tell(m_stepText);
}

void GroundGrid::build(const render::GridSpan &span) {
    m_span = span;
    m_stepText.clear();
    const double half = span.step * span.lines;
    double inner = 0;
    for (std::size_t i = 0; i < BANDS.size(); ++i) {
        m_bands[i] = render::grid_band(GROUND, span.step, span.around, inner, BANDS[i] * half);
        inner = BANDS[i] * half;
    }
    m_axesOutside = render::grid_band(GROUND, span.step, span.around, BANDS.front() * half, half);
}

void GroundGrid::tell(const QString &step) {
    if (step == m_drawn)
        return;
    m_drawn = step;
    QMetaObject::invokeMethod(
        this,
        [this] {
            if (m_said != m_drawn) {
                m_said = m_drawn;
                announce();
            }
        },
        Qt::QueuedConnection);
}
