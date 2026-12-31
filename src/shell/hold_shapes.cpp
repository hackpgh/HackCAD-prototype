#include "hold_shapes.h"

#include "cam_job.h"
#include "render_image.h"
#include "theme.h"

#include <QColor>
#include <QJsonArray>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace {

constexpr double WHOLE_LINE = 1e6; ///< The edges are lines without gaps.

render::Colour colourOf(const QColor &tint, float alpha) { return {tint.redF(), tint.greenF(), tint.blueF(), alpha}; }

} // namespace

SimulatedBox SimulatedBox::from(const QJsonValue &read) { return {vectorOf(read["low"_L1]), vectorOf(read["high"_L1])}; }

QList<SimulatedBox> SimulatedBox::listFrom(const QJsonValue &read) {
    QList<SimulatedBox> all;
    for (const auto &one : read.toArray())
        all << from(one);
    return all;
}

void HoldShapes::set(const QList<SimulatedBox> &holds) {
    m_shapes.clear();
    for (const auto &[low, high] : holds) {
        std::array<render::Vec3, 8> corners;
        std::ranges::copy(cornersOf({.low = low, .high = high}), corners.begin());
        m_shapes.push_back(boxShape(corners, WHOLE_LINE, 0));
    }
}

void HoldShapes::draw(render::View &view, const ViewColours &colours) const {
    for (const auto &shape : m_shapes) {
        view.layers.push_back({.body = shape.sides, .fill = colourOf(colours.accent, 0.35F), .line = {}, .width = 1, .over = false});
        view.layers.push_back({.body = shape.edges, .fill = {}, .line = colourOf(colours.accent, 1), .width = 1.5, .over = false});
    }
}
