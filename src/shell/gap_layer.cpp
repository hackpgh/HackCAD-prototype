#include "gap_layer.h"

#include "ghosts.h"
#include "theme.h"
#include "viewport.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace {

constexpr double WHOLE = 1e9;            ///< In mm: a dash that no ring is longer than.
constexpr double RING = 0.8, LARGE = 1.6; ///< Radius of the ring around a gap, and of that around the chosen one, in mm.
constexpr double SEEN = 25;              ///< How much of the board is in the view beside the chosen gap, in mm.
constexpr int SIDES = 24;

void addRing(render::Lines &lines, const render::Vec3 &middle, double radius) {
    const auto at = [&](int side) {
        const double angle = 2 * std::numbers::pi * side / SIDES;
        return render::Vec3{middle.x + radius * std::cos(angle), middle.y + radius * std::sin(angle), middle.z};
    };
    for (int side = 0; side < SIDES; ++side)
        lines.push_back({at(side), at(side + 1)});
}

} // namespace

GapLayer::GapLayer(Viewport &viewport, QObject *parent) : QObject(parent), m_viewport(viewport) {
    m_viewport.addLayer(*this, Rank::Toolpaths);
    m_viewport.keep(*this);
}

void GapLayer::show(const QList<CopperGap> &gaps, int chosen) {
    render::Lines rings, large;
    for (int i = 0; i < gaps.size(); ++i)
        if (i == chosen)
            addRing(large, gaps[i].at, LARGE);
        else
            addRing(rings, gaps[i].at, RING);
    m_rings = rings.empty() ? nullptr : render::dashes(rings, WHOLE, 0);
    m_chosen = large.empty() ? nullptr : render::dashes(large, WHOLE, 0);
    m_viewport.update();
}

void GapLayer::lookAt(const CopperGap &gap) {
    auto camera = m_viewport.camera();
    camera.centre = gap.at;
    camera.height = std::min(camera.height, SEEN);
    m_viewport.setCamera(camera);
}

void GapLayer::draw(render::View &view, const ViewColours &colours) {
    const auto &tint = colours.ghostCheck;
    for (const auto &[body, width] : {std::pair{m_rings, 1.5}, {m_chosen, 3.0}})
        if (body)
            view.layers.push_back({.body = body, .fill = {}, .line = {tint.redF(), tint.greenF(), tint.blueF(), 1}, .width = width, .over = true});
}
