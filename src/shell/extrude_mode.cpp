#include "extrude_mode.h"

#include "project.h"
#include "region_pick.h"
#include "selection.h"
#include "sketch_geometry.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMouseEvent>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace {

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

bool isFace(const render::Item &item) { return item.kind == render::Kind::face; }

} // namespace

ExtrudeMode::ExtrudeMode(const ModeHost &host)
    : ModelOperationMode(host), m_panel(new ExtrudePanel(host.project, host.properties.parentWidget())),
      m_card(new MatchingCard(host.viewport, host.viewport.drawsIntoWindow())) {
    setUp(QStringLiteral("extrude"), *m_panel, host);
    connect(m_panel, &ExtrudePanel::accepted, this, &ExtrudeMode::commit);
    connect(m_panel, &ExtrudePanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &ExtrudePanel::clearWanted, this, &ExtrudeMode::clear);
    connect(m_panel, &ExtrudePanel::edited, this, [this] {
        m_card->close(); // typing answers no (R-FEAT-004 C3)
        announce();
    });
    connect(m_card, &MatchingCard::accepted, this, [this](const QStringList &regions) {
        for (const auto &region : regions)
            if (!m_regions.contains(region))
                m_regions << region;
        show();
    });
    connect(&m_selection, &Selection::changed, this, [this] {
        if (isOn() && m_regions.isEmpty())
            show();
    });
    join(host.modes);
}

ExtrudeMode::~ExtrudeMode() = default;

void ExtrudeMode::begin() {
    m_panel->reset();
    m_regions.clear();
    m_sketch.clear();
    m_part.clear();
    m_asked.clear();
    readSketches();
    m_panel->show();
    show();
    if (std::ranges::any_of(m_selection.items(), isFace))
        m_panel->enter();
}

void ExtrudeMode::forget() {
    m_card->close();
    m_regions.clear();
    m_sketch.clear();
    m_sketches.clear();
    m_lit.reset();
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
}

void ExtrudeMode::readSketches() {
    m_sketches.clear();
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.type == QLatin1String("sketch"))
                if (auto sketch = readSketch(m_project, feature.id); sketch && !sketch->regions.empty())
                    m_sketches.push_back(std::move(*sketch));
    if (!m_sketch.isEmpty() && std::ranges::none_of(m_sketches, [&](const SketchState &one) { return one.id == m_sketch; }))
        m_regions.clear(); // the sketch is gone, with what was picked in it
    outline();
}

/** Says in the panel what is picked, and draws it. */
void ExtrudeMode::show() {
    if (!isOn())
        return;
    if (!m_regions.isEmpty()) {
        m_panel->showPicked(ExtrudePanel::Kind::Regions, int(m_regions.size()));
    } else {
        const auto faces = std::ranges::count_if(m_selection.items(), isFace);
        m_panel->showPicked(faces ? ExtrudePanel::Kind::Faces : ExtrudePanel::Kind::Regions, int(faces));
    }
    if (openOver(!m_regions.isEmpty() || std::ranges::any_of(m_selection.items(), isFace)))
        m_panel->enter(); // the panel put the focus on its first control: typing goes on into the distance
    outline();
    announce();
}

/** The thin outlines of all regions, the picked ones, and the one under the pointer; each in the plane of its sketch. */
void ExtrudeMode::outline() {
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
    if (!isOn())
        return;
    for (const auto &sketch : m_sketches) {
        render::Drawing all(sketch.place), picked(sketch.place), lit(sketch.place);
        for (const auto &region : sketch.regions) {
            addOutlines(all, region);
            if (sketch.id == m_sketch && m_regions.contains(region.name)) {
                addOutlines(picked, region);
                if (region.outlines.size() == 1) // Drawing::fill() makes no holes; a region with some is only outlined
                    picked.fill(region.outlines[0]);
            }
            if (m_lit && m_lit->sketch == sketch.id && m_lit->region == region.name)
                addOutlines(lit, region);
        }
        if (!all.empty())
            m_all.push_back(all.body());
        if (!picked.empty())
            m_picked = picked.body(); // the picked regions are all of one sketch
        if (!lit.empty())
            m_hovered = lit.body();
    }
    m_viewport.update();
}

void ExtrudeMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn())
        return;
    if (m_lit)
        view.hovered.reset(); // the region is lit, not the face under it
    for (const auto &all : m_all)
        view.layers.push_back({.body = all, .fill = {}, .line = colour(colours.planeEdge, 1), .width = 1, .over = true});
    if (m_hovered)
        view.layers.push_back({.body = m_hovered, .fill = {}, .line = colour(colours.hoverEdge, 1), .width = 3, .over = true});
    if (m_picked)
        view.layers.push_back({.body = m_picked, .fill = colour(colours.accentFace, 0.5F), .line = colour(colours.accent, 1), .width = 2, .over = true});
}

void ExtrudeMode::hover(const std::optional<QPointF> &at) {
    if (!isOn())
        return;
    const auto lit = at && !m_panel->wantsFace() ? visibleRegionAt(m_viewport, m_sketches, *at) : std::nullopt;
    const auto key = [](const std::optional<RegionHit> &hit) { return hit ? hit->sketch + u'/' + hit->region : QString(); };
    if (key(lit) == key(m_lit))
        return;
    m_lit = lit;
    outline();
}

bool ExtrudeMode::press(const QMouseEvent &, bool) {
    if (isOn())
        m_card->close(); // a drag answers no too
    return false;
}

bool ExtrudeMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    if (m_panel->wantsFace()) {
        if (const auto face = faceAt(m_viewport, at)) {
            QString why;
            if (const auto name = faceName(face->item, &why))
                m_panel->setToFace(*name);
            else
                m_panel->refuse(why);
        }
        return true;
    }
    if (const auto region = visibleRegionAt(m_viewport, m_sketches, at))
        pickRegion(*region, at);
    else if (const auto face = faceAt(m_viewport, at))
        pickFace(*face);
    return true;
}

void ExtrudeMode::pickRegion(const RegionHit &hit, const QPointF &at) {
    m_card->close();
    if (hit.sketch != m_sketch) {
        m_regions.clear();
        m_sketch = hit.sketch;
        const auto found = std::ranges::find(m_sketches, hit.sketch, &SketchState::id);
        m_part = found == m_sketches.end() ? QString() : found->part;
    }
    if (std::ranges::any_of(m_selection.items(), isFace))
        m_selection.clear();
    if (m_regions.removeOne(hit.region)) {
        show();
        return;
    }
    m_regions << hit.region;
    show();
    m_panel->enter();
    ask(hit.region, at);
}

void ExtrudeMode::pickFace(const render::Hit &hit) {
    m_card->close();
    m_regions.clear();
    m_sketch.clear();
    auto items = m_selection.items();
    std::erase_if(items, [&](const render::Item &item) { return !isFace(item) || item.body != hit.item.body; });
    if (const auto found = std::ranges::find(items, hit.item); found != items.end())
        items.erase(found);
    else
        items.push_back(hit.item);
    m_selection.set(items);
    show();
    if (!items.empty())
        m_panel->enter();
}

/** Asks whether the regions of the same shape are picked too, once for each region (R-FEAT-004). */
void ExtrudeMode::ask(const QString &region, const QPointF &at) {
    const auto key = m_sketch + u'/' + region;
    if (m_asked.contains(key))
        return;
    m_asked.insert(key);
    const QJsonObject args{{QStringLiteral("sketch"), m_sketch}, {QStringLiteral("region"), region}};
    const auto text = m_project.query(QStringLiteral("matching_regions"), QJsonDocument(args).toJson());
    QStringList others;
    for (const auto &one : QJsonDocument::fromJson(text.value_or(QByteArray())).object()[QLatin1String("regions")].toArray())
        if (const auto name = one.toString(); name != region && !m_regions.contains(name))
            others << name;
    if (!others.isEmpty())
        m_card->ask(others, at.toPoint());
}

void ExtrudeMode::clear() {
    m_card->close();
    m_regions.clear();
    m_sketch.clear();
    if (std::ranges::any_of(m_selection.items(), isFace))
        m_selection.clear();
    show();
}

std::optional<QJsonObject> ExtrudeMode::faceName(const render::Item &face, QString *why) const {
    const QJsonObject args{{QStringLiteral("body"), QString::fromStdString(face.body)}, {QStringLiteral("face"), double(face.number)}};
    const auto text = m_project.query(QStringLiteral("face_name"), QJsonDocument(args).toJson(), why);
    if (!text)
        return {};
    const auto answer = QJsonDocument::fromJson(*text).object();
    if (!answer[QLatin1String("flat")].toBool()) {
        *why = tr("This face is not flat. Click a flat one");
        return {};
    }
    return answer[QLatin1String("face")].toObject();
}

/** Adds the step: Enter or OK (I4). */
void ExtrudeMode::commit() {
    if (!mayAdd() || !m_panel->read())
        return;
    QJsonObject args = m_panel->arguments();
    QString type;
    if (!m_regions.isEmpty()) {
        type = QStringLiteral("add_extrude");
        args.insert(QStringLiteral("part"), m_part);
        args.insert(QStringLiteral("sketch"), m_sketch);
        args.insert(QStringLiteral("regions"), QJsonArray::fromStringList(m_regions));
    } else {
        QJsonArray faces;
        for (const auto &item : m_selection.items())
            if (isFace(item)) {
                QString why;
                const auto name = faceName(item, &why);
                if (!name) {
                    m_panel->refuse(why);
                    return;
                }
                faces.append(*name);
            }
        if (faces.isEmpty()) {
            m_panel->refuse(tr("Click a closed region or a flat face first"));
            return;
        }
        type = QStringLiteral("add_push_pull");
        args.insert(QStringLiteral("faces"), faces);
    }
    add(type, args);
}

void ExtrudeMode::refuse(const QString &reason) { m_panel->refuse(reason); }

/** The step could not be built (S3, S6): its reason stands under the distance, which takes the keys again. */
void ExtrudeMode::notBuilt(const QString &reason) {
    m_panel->refuse(reason);
    m_panel->enter();
}

QString ExtrudeMode::saying(const QString &name) const { return tr("%1 added, %2").arg(name, m_panel->shownDistance()); }

bool ExtrudeMode::isWaitingForPick() const {
    return isOn() && (m_panel->wantsFace() || (m_regions.isEmpty() && std::ranges::none_of(m_selection.items(), isFace)));
}

std::optional<QString> ExtrudeMode::hint() const {
    if (!isOn())
        return {};
    if (m_panel->wantsFace())
        return tr("Click the face where it ends");
    if (isWaitingForPick())
        return tr("Click a closed region or a flat face");
    return tr("Click more to add them · Enter adds the step · Esc cancels");
}

bool ExtrudeMode::hintIsNeeded() const { return isWaitingForPick(); }

void ExtrudeMode::projectStarted() {
    ModelOperationMode::projectStarted();
    m_asked.clear();
}
