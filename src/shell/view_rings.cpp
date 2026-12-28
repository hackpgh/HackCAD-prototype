#include "view_rings.h"

#include "interface_scale.h"
#include "renderer.h"
#include "viewport.h"

#include <QColor>

#include <cmath>
#include <memory>
#include <numbers>
#include <utility>
#include <vector>

void addRing(render::Drawing &drawing, const Viewport &viewport, const render::Vec3 &at, double radius) {
    constexpr int CORNERS = 24;
    const render::Size size{double(viewport.width()), double(viewport.height())};
    const auto &camera = viewport.camera();
    const auto towards = camera.ray(camera.project(at, size).at, size).direction;
    const auto across = render::normalized(render::cross(towards, std::abs(towards.z) < 0.9 ? render::Vec3{0, 0, 1} : render::Vec3{1, 0, 0}));
    const auto upwards = render::cross(across, towards);
    const double millimetres = camera.pixel(at, size) * scaled(radius);
    std::vector<render::Vec3> points;
    for (int corner = 0; corner <= CORNERS; ++corner) {
        const double angle = 2 * std::numbers::pi * corner / CORNERS;
        points.push_back(at + across * (millimetres * std::cos(angle)) + upwards * (millimetres * std::sin(angle)));
    }
    drawing.line_in_space(points);
}

void addMarks(render::View &view, const std::shared_ptr<const render::Body> &marks, const QColor &colour, double width) {
    if (marks)
        view.layers.push_back(
            {.body = marks, .fill = {}, .line = {colour.redF(), colour.greenF(), colour.blueF(), 1}, .width = float(width), .over = true});
}

void addMarks(render::View &view, render::Drawing &marks, const QColor &colour, double width) {
    if (!marks.empty())
        addMarks(view, marks.body(), colour, width);
}
