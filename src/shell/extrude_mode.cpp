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
    connect(m_panel, &ExtrudePanel::accepted, this, [this] { commit(); });
    connect(m_panel, &ExtrudePanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &ExtrudePanel::clearWanted, this, &ExtrudeMode::clear);
    connect(m_panel, &ExtrudePanel::distanceTyped, this, [this] {
        if (const auto distance = m_panel->distanceInMm())
            followSide(*distance); // as when the arrow is dragged
    });
    connect(m_panel, &ExtrudePanel::edited, this, [this] {
        m_card->close(); // typing answers no (R-FEAT-004 C3)
        preview();       // every keystroke renews the ghost (R-FEAT-009 C1)
        m_viewport.update();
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
    opens(QStringLiteral("extrude"), QStringLiteral("extrude"));
    join(host.modes);
}

ExtrudeMode::~ExtrudeMode() = default;

/** An extrude of regions opens again with them picked and its settings in the panel; a block or a push-pull does not yet. */
bool ExtrudeMode::load(const QJsonObject &step) {
    const auto settings = step[QLatin1String("settings")].toObject();
    if (!settings.contains(QLatin1String("sketch")) || !settings.contains(QLatin1String("regions")))
        return false;
    m_sketch = settings[QLatin1String("sketch")].toString();
    m_part = step[QLatin1String("part")].toString();
    m_body = settings[QLatin1String("body")].toString();
    m_regions.clear();
    for (const auto &region : settings[QLatin1String("regions")].toArray())
        m_regions << region.toString();
    m_asked = QSet<QString>(m_regions.cbegin(), m_regions.cend()); // no question about matching regions
    m_panel->load(settings, step[QLatin1String("formulas")].toObject());
    show();
    return true;
}

void ExtrudeMode::begin() {
    m_panel->reset();
    m_regions.clear();
    m_sketch.clear();
    m_part.clear();
    m_asked.clear();
    readSketches();
    pickSelectedSketch();
    m_panel->show();
    show();
    if (!m_regions.isEmpty() || std::ranges::any_of(m_selection.items(), isFace))
        m_panel->enter();
}

/** With a finished sketch selected, starts on the regions of the first one that has some, as a part (#249). */
void ExtrudeMode::pickSelectedSketch() {
    for (const auto &item : m_selection.items()) {
        if (item.kind != render::Kind::body)
            continue;
        const auto found = std::ranges::find(m_sketches, QString::fromStdString(item.body), &SketchState::id);
        if (found == m_sketches.end())
            continue;
        if (auto regions = materialRegions(*found); !regions.isEmpty()) {
            m_sketch = found->id;
            m_part = found->part;
            m_regions = std::move(regions);
            return;
        }
    }
}

void ExtrudeMode::forget() {
    m_card->close();
    m_body.clear();
    m_regions.clear();
    m_sketch.clear();
    m_sketches.clear();
    m_lit.reset();
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
    m_arrow.forget();
    m_dragged.reset();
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
    placeArrow();
    if (const auto distance = m_panel->distanceInMm())
        followSide(*distance); // preselected by the side the extrude goes to
    preview();
    announce();
}

/** Puts the arrow at the middle of the picked regions, on the normal of their sketch (E8); none on faces. */
void ExtrudeMode::placeArrow() {
    m_arrow.forget();
    m_onBody = false;
    const auto sketch = std::ranges::find(m_sketches, m_sketch, &SketchState::id);
    if (m_regions.isEmpty() || sketch == m_sketches.end())
        return;
    render::Vec2 sum{};
    std::size_t count = 0;
    for (const auto &region : sketch->regions)
        if (m_regions.contains(region.name))
            for (std::size_t i = 0; i < (region.isText ? region.outlines.size() : std::min<std::size_t>(1, region.outlines.size())); ++i) // all letters
                for (const auto &point : region.outlines[i]) {
                    sum = sum + point;
                    ++count;
                }
    if (count == 0)
        return;
    m_arrow.place(sketch->place.at(sum * (1.0 / double(count))), sketch->place.normal);
    m_onBody = sketch->attachment.contains(QLatin1String("face")); // on a face of a body, not on a plane
}

/** How far the end is that the arrow stands on: as dragged, else as in the field; 0 while there is no length. */
double ExtrudeMode::arrowDistance() const {
    if (m_dragged)
        return *m_dragged;
    const auto distance = m_panel->distanceInMm().value_or(0);
    return m_panel->goesOneSide() || distance >= 0 ? distance : -distance;
}

double ExtrudeMode::dragStep() const {
    return ExtrudeArrow::step(m_arrow.pixel(m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}),
                              m_project.units().id.startsWith(QLatin1String("in")));
}

std::optional<QPointF> ExtrudeMode::arrowTip() const {
    if (!isOn() || !m_arrow.isPlaced())
        return std::nullopt;
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto tip = m_arrow.tip(m_viewport.camera(), size, arrowDistance());
    return QPointF(tip.x, tip.y);
}

/** The arrow is dragged to a point of the view: the distance follows in steps of the zoom, and Join or Cut by its side (C4, C5). */
void ExtrudeMode::drag(const QPointF &at) {
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto along = m_arrow.distanceAt(at, m_viewport.camera(), size);
    if (!along)
        return;
    const double step = dragStep();
    const double wanted = *along - m_grab;
    double distance = std::round(wanted / step) * step;
    if (distance == 0) // an extrude goes some way: it stays on the side the pointer is
        distance = wanted < 0 ? -step : step;
    if (!m_panel->goesOneSide())
        distance = std::max(distance, step); // only one side goes the other way
    if (m_dragged && std::abs(distance - *m_dragged) < step / 2)
        return;
    m_dragged = distance;
    m_panel->setDistance(distance);
    followSide(distance);
    preview();
    m_viewport.update();
}

/** On a body, and unless it was chosen in the list, the operation is Join out of the body and Cut into it (E6, I3). */
void ExtrudeMode::followSide(double distance) {
    if (!m_onBody || m_panel->operationChosen())
        return;
    const auto operation = m_panel->operation();
    if (distance < 0 && (operation == QLatin1String("join") || operation == QLatin1String("new_body")))
        m_panel->setOperation(QStringLiteral("cut"));
    else if (distance > 0 && (operation == QLatin1String("cut") || operation == QLatin1String("new_body")))
        m_panel->setOperation(QStringLiteral("join"));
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
    drawGhost(view, colours);
    if (m_arrow.isPlaced() && m_panel->distanceInMm())
        m_arrow.draw(view, colours, {double(m_viewport.width()), double(m_viewport.height())}, m_viewport.devicePixelRatio(), arrowDistance(),
                     m_panel->shownDistance(), m_panel->operation() == QLatin1String("cut"));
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

bool ExtrudeMode::press(const QMouseEvent &event, bool) {
    if (!isOn())
        return false;
    m_card->close(); // a drag answers no too
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    if (event.button() != Qt::LeftButton || !m_panel->distanceInMm() || !m_arrow.isOn(event.position(), m_viewport.camera(), size, arrowDistance()))
        return false;
    const auto along = m_arrow.distanceAt(event.position(), m_viewport.camera(), size);
    if (!along)
        return false;
    m_dragged = arrowDistance();
    m_grab = *along - *m_dragged; // the arrow keeps the point that was grabbed under the pointer
    return true;
}

bool ExtrudeMode::move(const QMouseEvent &event) {
    if (!isOn() || !m_dragged)
        return false;
    drag(event.position());
    return true;
}

bool ExtrudeMode::release(const QMouseEvent &event) {
    if (!isOn() || !m_dragged)
        return false;
    drag(event.position());
    m_dragged.reset();
    m_panel->enter(); // typing replaces the dragged value (I2)
    return true;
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

bool ExtrudeMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> ExtrudeMode::command(QString *why) const {
    QJsonObject args = m_panel->arguments();
    if (!m_regions.isEmpty()) {
        args.insert(QStringLiteral("part"), m_part);
        args.insert(QStringLiteral("sketch"), m_sketch);
        args.insert(QStringLiteral("regions"), QJsonArray::fromStringList(m_regions));
        if (!m_body.isEmpty())
            args.insert(QStringLiteral("body"), m_body);
        return Command{.type = QStringLiteral("add_extrude"), .args = args};
    }
    QJsonArray faces;
    QString reason;
    for (const auto &item : m_selection.items())
        if (isFace(item)) {
            const auto name = faceName(item, &reason);
            if (!name) {
                if (why)
                    *why = reason;
                return std::nullopt;
            }
            faces.append(*name);
        }
    if (faces.isEmpty()) {
        if (why)
            *why = tr("Click a closed region or a flat face first");
        return std::nullopt;
    }
    if (const auto holds = m_panel->holds(); !holds.isEmpty() && faces.size() == 1) { // E7: a socket that holds a part
        QString part;
        for (const auto &item : m_selection.items())
            if (isFace(item))
                part = partOf(QString::fromStdString(item.body));
        args.insert(QStringLiteral("part"), part);
        args.insert(QStringLiteral("face"), faces.first());
        return Command{.type = QStringLiteral("add_socket"), .args = args};
    }
    args.insert(QStringLiteral("faces"), faces);
    return Command{.type = QStringLiteral("add_push_pull"), .args = args};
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
    return tr("Click more to add them · drag the arrow or type the distance · Enter adds the step · Esc cancels");
}

bool ExtrudeMode::hintIsNeeded() const { return isWaitingForPick(); }

void ExtrudeMode::projectStarted() {
    ModelOperationMode::projectStarted();
    m_asked.clear();
}
