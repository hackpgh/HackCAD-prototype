#include "sketch_axes.h"

#include "theme.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace {

constexpr double WIDTH = 1.5;      ///< Of a line, in units of the desktop at 100 %.
constexpr double OPACITY = 0.7;
constexpr double SAME = 1e-6;      ///< Millimetres between things that are in the same place.
constexpr double PARALLEL = 1e-9;  ///< The sine of the angle between directions that are the same.
constexpr std::array<render::Vec3, 3> PROJECT{render::Vec3{1, 0, 0}, render::Vec3{0, 1, 0}, render::Vec3{0, 0, 1}};

/** Whether a line lies on the line of the project's origin in a direction. */
bool liesOn(const SketchAxis &axis, const render::Vec3 &direction) {
    return length(cross(axis.along, direction)) <= PARALLEL && length(cross(axis.through, direction)) <= SAME;
}

} // namespace

std::vector<SketchAxis> axesOf(const render::Plane &place) {
    std::vector<SketchAxis> axes{{SketchAxis::Kind::x, 0, place.origin, place.x}, {SketchAxis::Kind::y, 1, place.origin, place.y()}};
    const bool hasOrigin = std::abs(dot(place.origin, place.normal)) <= SAME;
    for (std::size_t i = 0; i < PROJECT.size(); ++i) {
        if (!hasOrigin || std::abs(dot(PROJECT[i], place.normal)) > PARALLEL)
            continue; // it crosses the plane, or is beside it
        if (liesOn(axes[0], PROJECT[i]))
            axes[0].colour = i;
        else if (liesOn(axes[1], PROJECT[i]))
            axes[1].colour = i;
        else
            axes.push_back({SketchAxis::Kind::project, i, {}, PROJECT[i]});
    }
    return axes;
}

void SketchAxes::draw(render::View &view, const ViewColours &colours, const render::Plane &place) {
    if (m_place != place || m_camera != view.camera || m_size != view.size) {
        m_place = place;
        m_camera = view.camera;
        m_size = view.size;
        std::array<render::Drawing, 3> lines{render::Drawing(place), render::Drawing(place), render::Drawing(place)};
        for (const auto &axis : axesOf(place))
            if (const auto part = render::part_in_view(view.camera, view.size, {axis.through, axis.along}))
                lines[axis.colour].line_in_space({part->from, part->to});
        for (std::size_t i = 0; i < lines.size(); ++i)
            m_lines[i] = lines[i].body();
    }
    for (std::size_t i = 0; i < m_lines.size(); ++i) {
        if (!m_lines[i])
            continue;
        const auto &colour = colours.axes[i].strong;
        view.layers.push_back({.body = m_lines[i],
                               .fill = {},
                               .line = {colour.redF(), colour.greenF(), colour.blueF(), static_cast<float>(OPACITY)},
                               .width = WIDTH,
                               .over = true}); // over the region fills
    }
}
