#include "turning_picture.h"

#include "sketch_canvas.h"
#include "sketch_geometry.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

// In units of the desktop at 100 %.
constexpr double LONG = 18, GAP = 4, DOT = 3; ///< The dashes and dots of the centre line.
constexpr double PAST = 14;                   ///< How far the centre line goes past both ends of the blank.
constexpr double DASH = 5;                    ///< Of the other half.
constexpr double CIRCLE = 10;                 ///< The radius around a loose end.

constexpr float FAINT = 0.5F; ///< How much of the other half is seen.

/** Dashes and dots from one point up or down to another one with the same x. */
void dashDot(render::Drawing &drawing, const render::Vec2 &from, double to, double pixel) {
    const double way = to < from.y ? -1 : 1, all = std::abs(to - from.y);
    bool isDot = false;
    for (double done = 0; done < all; isDot = !isDot) {
        const double end = std::min(all, done + (isDot ? DOT : LONG) * pixel);
        drawing.line({{from.x, from.y + way * done}, {from.x, from.y + way * end}});
        done = end + GAP * pixel;
    }
}

} // namespace

bool TurningPicture::isFor(const SketchState &sketch) { return sketch.attachment.contains("blank"_L1); }

bool TurningPicture::isCentreLine(const QJsonObject &entity) { return entity["id"_L1] == "line-1"_L1; }

void TurningPicture::reset() {
    m_centre.reset();
    m_ghost.reset();
    m_wrong.reset();
    m_pixel = m_wrongPixel = 0;
}

void TurningPicture::setFaults(const QJsonArray &faults) {
    m_faults = faults;
    m_wrong.reset();
    m_wrongPixel = 0;
}

// trace: R-WOOD-013.C3
void TurningPicture::drawUnder(render::View &view, const SketchState &sketch, const render::Colour &line, double pixel) {
    if (pixel != m_pixel) { // dashes are as long at every zoom
        m_pixel = pixel;
        render::Drawing centre(sketch.place), ghost(sketch.place);
        for (const auto &value : sketch.entities) {
            const auto entity = value.toObject();
            auto outline = outlineOf(entity);
            if (outline.size() < 2)
                continue;
            if (isCentreLine(entity)) {
                const double top = std::max(outline.front().y, outline.back().y), foot = std::min(outline.front().y, outline.back().y);
                dashDot(centre, {outline.front().x, top + PAST * pixel}, foot - PAST * pixel, pixel);
            } else if (!entity["construction"_L1].toBool()) {
                for (auto &point : outline)
                    point.x = -point.x;
                ghost.dashed(outline, DASH * pixel);
            }
        }
        m_centre = centre.empty() ? nullptr : centre.body();
        m_ghost = ghost.empty() ? nullptr : ghost.body();
    }
    const auto add = [&](const std::shared_ptr<const render::Body> &body, float alpha, double width) {
        auto ink = line;
        ink.alpha *= alpha;
        if (body)
            view.layers.push_back({.body = body, .fill = {}, .line = ink, .width = width, .over = true});
    };
    add(m_ghost, FAINT, 1.5);
    add(m_centre, 1, 1.5);
}

// trace: R-WOOD-013.C6
void TurningPicture::drawFaults(render::View &view, const SketchState &sketch, const render::Colour &line, double pixel) {
    if (m_faults.isEmpty())
        return;
    if (pixel != m_wrongPixel) {
        m_wrongPixel = pixel;
        render::Drawing marks(sketch.place);
        for (const auto &fault : std::as_const(m_faults)) {
            for (const auto &value : fault["entities"_L1].toArray())
                if (const auto entity = entityOf(sketch.entities, value.toString()); !entity.isEmpty() && !isCentreLine(entity))
                    marks.line(outlineOf(entity));
            for (const auto &at : fault["at"_L1].toArray())
                marks.arc(readPoint(at), {CIRCLE * pixel, 0}, CIRCLE * pixel, 0, 2 * std::numbers::pi);
        }
        m_wrong = marks.empty() ? nullptr : marks.body();
    }
    if (m_wrong)
        view.layers.push_back({.body = m_wrong, .fill = {}, .line = line, .width = 3, .over = true});
}
