#include "placement_marks.h"

#include "assembly_scene.h"
#include "assembly_work.h"
#include "ghosts.h"
#include "render_image.h"
#include "theme.h"
#include "viewport.h"
#include "way_arrows.h"

#include <QHash>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

using render::Vec3;

namespace {

/** Longer than an arrow ever is, so that its lines stay whole. */
constexpr double WHOLE = 1e6;
/** Of more parts only so many get the tag and arrows: the others would cover each other. */
constexpr int TAGS = 40, ARROWS = 100;

/** An opaque colour as the renderer takes it. */
render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), 1}; }

/** Where a part stands, taken together from its bodies. */
struct Unit {
    const PlacementList::State *state = nullptr;
    std::optional<render::Bounds> box;
};

void widen(std::optional<render::Bounds> &box, const render::Bounds &by) {
    if (!box) {
        box = by;
        return;
    }
    box->low = {std::min(box->low.x, by.low.x), std::min(box->low.y, by.low.y), std::min(box->low.z, by.low.z)};
    box->high = {std::max(box->high.x, by.high.x), std::max(box->high.y, by.high.y), std::max(box->high.z, by.high.z)};
}

/** Some direction across another one. */
Vec3 across(const Vec3 &way) { return render::normalized(render::cross(std::abs(way.z) < 0.9 ? Vec3{0, 0, 1} : Vec3{0, 1, 0}, way)); }

} // namespace

PlacementMarks::PlacementMarks(AssemblyWork &work, Viewport &viewport, QObject *parent) : QObject(parent), m_work(work), m_view(viewport) {
    viewport.addLayer(*this, Rank::Assembly);
    connect(&work, &AssemblyWork::stateChanged, this, [this] { m_view.update(); });
}

void PlacementMarks::setLeftOut(bool isLeftOut) {
    if (std::exchange(m_isLeftOut, isLeftOut) != isLeftOut)
        m_view.update();
}

void PlacementMarks::draw(render::View &view, const ViewColours &colours) {
    if (m_isLeftOut || !m_work.showsFirmness())
        return;
    QHash<QString, Unit> units;
    for (const auto &state : m_work.placements().states)
        if (state.firmness != PlacementList::Firmness::Placed)
            units.insert(AssemblyList::join(m_work.open(), state.instance), {.state = &state, .box = {}});
    for (const auto &[id, placed] : m_work.scene().bodies()) { // where they are drawn now, also while one is dragged
        const auto found = units.find(AssemblyList::unitIn(assembly_scene::pathOf(id), m_work.open()));
        if (found == units.end())
            continue;
        widen(found->box, render::box_of(placed));
        if (found->state->firmness == PlacementList::Firmness::Free)
            view.in_front.insert(id); // faint, with dashed edges
    }

    const auto frame = m_work.list().placementOf(m_work.open());
    const render::Size size{double(m_view.width()), double(m_view.height())};
    render::Lines arrows;
    int tags = 0, arrowed = 0;
    for (const auto &state : m_work.placements().states) { // in their order, so that the same ones are marked each time
        const auto unit = units.constFind(AssemblyList::join(m_work.open(), state.instance));
        if (unit == units.constEnd() || !unit->box)
            continue;
        if (state.firmness == PlacementList::Firmness::Free) {
            if (tags++ < TAGS)
                tag(view, *unit->box);
            continue;
        }
        if (arrowed++ >= ARROWS)
            continue;
        const auto middle = (unit->box->low + unit->box->high) * 0.5;
        for (const auto &way : state.ways) {
            const auto along = render::normalized(frame.turned(way.way));
            const auto beside = across(along);
            render::Placement at;
            at.shift = middle;
            if (way.turns) { // about its axis, at the height of the part
                const auto through = frame.point(way.through);
                at.shift = through + along * render::dot(middle - through, along);
            }
            const way_arrows::Scale scale{.pixel = view.camera.pixel(at.shift, size)};
            if (way.turns)
                way_arrows::addTurn(arrows, at, beside, render::cross(along, beside), scale);
            else
                way_arrows::addSlide(arrows, at, along, beside, scale);
        }
    }
    if (auto body = render::dashes(arrows, WHOLE, 1))
        view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour(colours.accent), .width = 2, .over = true});
}

/** The word "free" above a part. */
void PlacementMarks::tag(render::View &view, const render::Bounds &box) {
    const double ratio = m_view.devicePixelRatio();
    if (!m_tag || m_tagRatio != ratio) {
        m_tag = renderImage(valuePicture(tr("free", "the tag of a part that nothing positions"), false, ratio));
        m_tagRatio = ratio;
    }
    const auto seen = view.camera.project({(box.low.x + box.high.x) / 2, (box.low.y + box.high.y) / 2, box.high.z}, view.size);
    view.labels.push_back({{seen.at.x * ratio - m_tag->width / 2.0, seen.at.y * ratio - m_tag->height - 4 * ratio}, m_tag});
}
