#include "inlay_mode.h"

#include "drawing.h"
#include "drawing_drop.h"
#include "drawing_fields.h"
#include "library_rail.h"
#include "preview_ghost.h"
#include "project.h"
#include "selection.h"
#include "sketch_geometry.h"
#include "stock_library.h"
#include "theme.h"
#include "tool_register.h"
#include "view_rings.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QJsonArray>

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

constexpr double SAME_PLACE = 1e-4; ///< In mm: ends that are this close are one.

/** The ends of lines and arcs that no other one meets. */
std::vector<render::Vec3> looseEndsOf(const SketchState &sketch) {
    std::vector<render::Vec2> ends;
    for (const auto &value : sketch.entities) {
        const auto entity = value.toObject();
        const auto points = entity["construction"_L1].toBool() ? std::vector<render::Vec2>() : outlineOf(entity);
        if (points.size() > 1 && render::length(points.front() - points.back()) > SAME_PLACE)
            ends.insert(ends.end(), {points.front(), points.back()});
    }
    std::vector<render::Vec3> loose;
    for (const auto &end : ends)
        if (std::ranges::count_if(ends, [&](const render::Vec2 &other) { return render::length(end - other) <= SAME_PLACE; }) == 1)
            loose.push_back(sketch.place.at(end));
    return loose;
}

/** Lines through points that the core gave. */
void addLines(render::Drawing &drawing, const QJsonArray &lines) {
    for (const auto &line : lines) {
        std::vector<render::Vec3> points;
        for (const auto &point : line.toArray())
            points.push_back(readVector(point.toArray()));
        if (points.size() > 1)
            drawing.line_in_space(points);
    }
}

} // namespace

InlayMode::InlayMode(const ModeHost &host)
    : ModelOperationMode(host),
      m_panel(new InlayPanel(host.project, host.library.stocks(), [&library = host.library] { library.openShelf(u"sheet_goods"_s); },
                             host.properties.parentWidget())) {
    setUp(u"inlay"_s, *m_panel, host);
    opens(u"inlay"_s, u"inlay"_s);
    connect(m_panel, &InlayPanel::accepted, this, [this] { commit(); });
    connect(m_panel, &InlayPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &InlayPanel::clearWanted, this, [this] {
        pickShape({}, {});
        show();
    });
    connect(m_panel, &InlayPanel::edited, this, [this] { show(); });
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (!isOn() || !ghost().isCurrent())
            return;
        m_panel->warn(ghost().isFailed() ? QString() : ghost().check());
        m_panel->setAcceptable(!ghost().blocks());
        m_panel->showBit(ghost().marks()["bit"_L1].toDouble());
        m_viewport.update();
    });
    const auto stocks = [this] {
        if (isOn())
            m_panel->offerStocks();
    };
    connect(&m_project, &Project::changed, this, stocks);
    connect(&host.library.stocks(), &StockLibrary::read, this, stocks);
    m_panel->drawing().setAsk([this, &settings = host.settings] { return askForDrawing(m_project, settings, m_viewport); });
    new DrawingDrop(m_viewport, [this] { return isOn(); }, [this](const QString &path, const QPointF &at) { bringIn(path, at); }, this);
    join(host.modes);
}

InlayMode::~InlayMode() = default;

void InlayMode::begin() {
    m_panel->reset();
    m_face = {};
    m_shown.reset();
    pickShape({}, {});
    m_panel->nameParts(true);
    m_panel->show();
    readSketches();
    for (const auto &item : m_selection.items()) {
        if (item.kind == render::Kind::face && m_face.isEmpty())
            pickFace(item);
        const auto sketch = std::ranges::find(m_sketches, QString::fromStdString(item.body), &SketchState::id);
        if (item.kind == render::Kind::body && sketch != m_sketches.end()) {
            const auto regions = materialRegions(*sketch);
            pickShape(sketch->id, regions.value(0));
        }
    }
    show();
}

void InlayMode::forget() {
    m_panel->nameParts(false);
    m_panel->drawing().reset();
    m_sketches.clear();
    m_shown.reset();
    m_lit.reset();
    m_ends.clear();
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
}

bool InlayMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject();
    m_panel->load(settings, step["formulas"_L1].toObject());
    readSketches();
    pickShape(settings["sketch"_L1].toString(), settings["regions"_L1].toArray().first().toString());
    m_face = settings["face"_L1].toObject();
    show();
    return true;
}

void InlayMode::readSketches() {
    m_sketches.clear();
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.type == "sketch"_L1)
                if (auto sketch = readSketch(m_project, feature.id))
                    m_sketches.push_back(std::move(*sketch));
    pickShape(m_sketch, m_region);
}

/** The shape goes into the face that its sketch lies on, unless another one was clicked. */
void InlayMode::pickShape(const QString &sketch, const QString &region) {
    m_sketch = sketch;
    m_region = region;
    m_ends.clear();
    const auto found = std::ranges::find(m_sketches, sketch, &SketchState::id);
    if (found != m_sketches.end()) {
        if (std::ranges::none_of(found->regions, [&](const SketchState::Region &one) { return one.name == region; }))
            m_region = materialRegions(*found).value(0);
        if (m_region.isEmpty())
            m_ends = looseEndsOf(*found);
        if (!m_shown && !found->lostFace)
            m_face = found->attachment["face"_L1].toObject();
    }
    m_panel->showShape(found == m_sketches.end() ? QString() : found->name);
    outline();
}

/** False, with the reason in the panel, when the shape cannot go into this face. */
bool InlayMode::pickFace(const render::Item &face) {
    QString why;
    const auto name = faceName(face, &why);
    refuse(name ? QString() : why);
    if (!name)
        return false;
    m_face = *name;
    m_shown = face;
    return true;
}

bool InlayMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    const bool drawing = m_panel->isFromDrawing();
    if (const auto shape = drawing ? std::nullopt : visibleRegionAt(m_viewport, m_sketches, at)) {
        pickShape(shape->sketch, shape->region);
    } else if (const auto curve = drawing ? std::nullopt : curveAt(m_viewport, m_sketches, at, 8)) {
        pickShape(curve->sketch, {});
    } else if (const auto face = faceAt(m_viewport, at)) {
        if (!pickFace(face->item))
            return true;
    }
    show();
    return true;
}

void InlayMode::bringIn(const QString &path, const QPointF &at) {
    if (const auto face = faceAt(m_viewport, at))
        pickFace(face->item);
    m_panel->setFromDrawing(true);
    m_panel->drawing().read(path);
    show();
}

void InlayMode::hover(const std::optional<QPointF> &at) {
    if (!isOn())
        return;
    auto lit = at && !m_panel->isFromDrawing() ? visibleRegionAt(m_viewport, m_sketches, *at) : std::nullopt;
    if (lit.has_value() == m_lit.has_value() && (!lit || (lit->sketch == m_lit->sketch && lit->region == m_lit->region)))
        return;
    m_lit = std::move(lit);
    outline();
}

void InlayMode::show() {
    if (!isOn())
        return;
    const bool open = !m_panel->isFromDrawing() && !m_ends.empty();
    refuse(open ? tr("The shape is not closed") : m_panel->isFromDrawing() ? m_panel->drawing().problem() : QString());
    const bool ready = command(nullptr).has_value();
    m_panel->setAcceptable(ready);
    if (!ready)
        m_panel->showBit(0);
    outline();
    present(!m_sketch.isEmpty() || !m_face.isEmpty(), [] {});
}

/** The outlines of all closed shapes, the picked one and the one under the pointer. */
void InlayMode::outline() {
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
    if (!isOn() || m_panel->isFromDrawing())
        return;
    for (const auto &sketch : m_sketches) {
        render::Drawing all(sketch.place), picked(sketch.place), lit(sketch.place);
        for (const auto &region : sketch.regions) {
            addOutlines(all, region);
            if (sketch.id == m_sketch && region.name == m_region)
                addOutlines(picked, region);
            if (m_lit && m_lit->sketch == sketch.id && m_lit->region == region.name)
                addOutlines(lit, region);
        }
        if (sketch.id == m_sketch && m_region.isEmpty()) // open: its lines as they are
            for (const auto &entity : sketch.entities)
                if (const auto points = outlineOf(entity.toObject()); points.size() > 1 && !entity["construction"_L1].toBool())
                    picked.line(points);
        if (!all.empty())
            m_all.push_back(all.body());
        if (!picked.empty())
            m_picked = picked.body();
        if (!lit.empty())
            m_hovered = lit.body();
    }
    m_viewport.update();
}

// trace: R-WOOD-015.C5
void InlayMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn())
        return;
    if (m_lit)
        view.hovered.reset(); // the shape is lit, not the face under it
    view.selected.clear();
    if (m_shown)
        view.selected.push_back(*m_shown);
    for (const auto &all : m_all)
        addMarks(view, all, colours.planeEdge, 1);
    addMarks(view, m_hovered, colours.hoverEdge, 3);
    addMarks(view, m_picked, colours.accent, 2);
    drawGhost(view, colours);
    const auto marks = ghost().marks();
    render::Drawing insert(render::Plane{}), rounded(render::Plane{});
    addLines(insert, marks["insert"_L1].toArray());
    addLines(rounded, marks["missed"_L1].toArray());
    for (const auto &corner : marks["corners"_L1].toArray())
        addRing(rounded, m_viewport, readVector(corner.toArray()), 9);
    for (const auto &end : m_ends)
        addRing(rounded, m_viewport, end, 9);
    addMarks(view, insert, colours.accent, 2);
    addMarks(view, rounded, colours.ghostCheck, 3);
}

void InlayMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString InlayMode::saying(const QString &name) const { return tr("%1 added, the pocket and the insert").arg(name); }

bool InlayMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> InlayMode::command(QString *why) const {
    QString missing;
    if (!m_panel->isFromDrawing() && m_region.isEmpty())
        missing = m_sketch.isEmpty() ? tr("Click a closed shape") : tr("The shape is not closed");
    if (missing.isEmpty())
        missing = m_panel->missing();
    if (missing.isEmpty() && m_face.isEmpty())
        missing = tr("Click the face it goes on");
    if (lacks(missing, why))
        return std::nullopt;
    auto args = m_panel->arguments();
    if (!m_panel->isFromDrawing()) {
        args.insert("sketch"_L1, m_sketch);
        args.insert("regions"_L1, QJsonArray{m_region});
    }
    args.insert("face"_L1, m_face);
    return Command{.type = u"add_inlay"_s, .args = args};
}

std::optional<QString> InlayMode::hint() const {
    if (!isOn())
        return {};
    QString why;
    if (command(&why))
        return tr("OK makes the pocket and the insert in one step");
    if (m_panel->isFromDrawing() || !m_sketch.isEmpty())
        return why;
    return tr("Click a closed shape of a sketch, or drop an SVG or DXF file on a face");
}

bool InlayMode::hintIsNeeded() const { return isOn() && !command(nullptr); }

/** What stands in the way is a message, which stays in full (R-TYPE-014 C4). */
bool InlayMode::hintFades() const { return isOn() && (command(nullptr) || (!m_panel->isFromDrawing() && m_sketch.isEmpty())); }

std::optional<bool> InlayMode::hasOwnPick(const QString &what) const {
    return what == "shape"_L1 ? std::optional(m_panel->isFromDrawing() || !m_sketch.isEmpty()) : std::nullopt;
}
