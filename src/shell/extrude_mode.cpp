#include "extrude_mode.h"

#include "project.h"
#include "rebuild_state.h"
#include "selection.h"
#include "sketch_command.h"
#include "sketch_geometry.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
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

constexpr double IN_FRONT = 0.01; ///< In mm: a region this close in front of a face lies on it, and wins.

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

/** The area inside an outline, without its sign. */
double areaOf(const std::vector<render::Vec2> &outline) {
    double twice = 0;
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const auto &a = outline[i], &b = outline[(i + 1) % outline.size()];
        twice += a.x * b.y - b.x * a.y;
    }
    return std::abs(twice) / 2;
}

/** Whether a point of a sketch lies in a region: inside its outer outline and in none of its holes. */
bool isIn(const SketchState::Region &region, const render::Vec2 &point) {
    if (region.outlines.empty() || !isInside(region.outlines[0], point))
        return false;
    return std::none_of(region.outlines.begin() + 1, region.outlines.end(), [&](const auto &hole) { return isInside(hole, point); });
}

/** The IDs of the features of a project. */
QSet<QString> featureIds(const Project &project) {
    QSet<QString> ids;
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            ids.insert(feature.id);
    return ids;
}

bool isFace(const render::Item &item) { return item.kind == render::Kind::face; }

/** Adds the outlines of a region to a drawing, each closed. */
void addOutlines(render::Drawing &drawing, const SketchState::Region &region) {
    for (auto line : region.outlines) {
        line.push_back(line.front());
        drawing.line(line);
    }
}

} // namespace

ExtrudeMode::ExtrudeMode(const ModeHost &host)
    : m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_viewport(host.viewport),
      m_panel(new ExtrudePanel(host.project, host.properties.parentWidget())), m_card(new MatchingCard(host.viewport, host.viewport.drawsIntoWindow())),
      m_openProperties(host.openProperties) {
    setParent(&host.owner);
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1);
    m_panel->hide();
    m_tools.build(QStringLiteral("extrude"), [this] { start(); }, [this] { end(); }, this);
    m_viewport.addLayer(*this, Rank::ModelTool);
    m_viewport.keep(*this);
    connect(m_panel, &ExtrudePanel::accepted, this, &ExtrudeMode::commit);
    // The panels over the view close when the window becomes narrow or wide: the fields come back over the view if they are in use.
    host.onNarrowChanged([this] {
        m_opened = false;
        show();
    });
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
    connect(&m_project, &Project::bodiesChanged, this, &ExtrudeMode::rebuilt);
    connect(&m_project, &Project::featuresChanged, this, [this] {
        if (m_on)
            readSketches();
    });
    connect(&m_selection, &Selection::changed, this, [this] {
        if (m_on && m_regions.isEmpty())
            show();
    });
    join(host.modes);
}

ExtrudeMode::~ExtrudeMode() = default;

bool ExtrudeMode::isOn() const { return m_on; }

void ExtrudeMode::start() {
    m_on = true;
    m_panel->reset();
    m_regions.clear();
    m_sketch.clear();
    m_part.clear();
    m_asked.clear();
    m_waiting.clear();
    readSketches();
    m_panel->show();
    show();
    if (std::ranges::any_of(m_selection.items(), isFace))
        m_panel->enter();
}

void ExtrudeMode::end() {
    m_on = false;
    if (m_opened)
        m_openProperties(false);
    m_opened = false;
    m_panel->hide();
    m_card->close();
    m_regions.clear();
    m_sketch.clear();
    m_sketches.clear();
    m_lit.reset();
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
    m_viewport.update();
    announce();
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
    if (!m_on)
        return;
    if (!m_regions.isEmpty()) {
        m_panel->showPicked(ExtrudePanel::Kind::Regions, int(m_regions.size()));
    } else {
        const auto faces = std::ranges::count_if(m_selection.items(), isFace);
        m_panel->showPicked(faces ? ExtrudePanel::Kind::Faces : ExtrudePanel::Kind::Regions, int(faces));
    }
    // In a narrow window the fields are behind the rail: they come over the view once something is picked.
    if ((!m_regions.isEmpty() || std::ranges::any_of(m_selection.items(), isFace)) && m_openProperties(true)) {
        m_opened = true;
        m_panel->enter(); // the panel put the focus on its first control: typing goes on into the distance
    }
    outline();
    announce();
}

/** The thin outlines of all regions, the picked ones, and the one under the pointer; each in the plane of its sketch. */
void ExtrudeMode::outline() {
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
    if (!m_on)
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
    if (!m_on)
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

std::optional<ExtrudeMode::RegionHit> ExtrudeMode::regionAt(const QPointF &at) const {
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto ray = m_viewport.camera().ray({at.x(), at.y()}, size);
    std::optional<RegionHit> best;
    double bestArea = 0;
    for (const auto &sketch : m_sketches) {
        const auto point = render::meet(ray, sketch.place);
        if (!point)
            continue;
        const double along = render::dot(*point - ray.from, ray.direction);
        if (along < 0)
            continue;
        const auto in = sketch.place.from(*point);
        for (const auto &region : sketch.regions) {
            if (!isIn(region, in))
                continue;
            const double area = areaOf(region.outlines[0]);
            // The nearest sketch; in one sketch the smallest region, as one may lie in another one that does not count it as a hole.
            if (!best || along < best->along - IN_FRONT || (std::abs(along - best->along) <= IN_FRONT && area < bestArea)) {
                best = RegionHit{.sketch = sketch.id, .region = region.name, .along = along};
                bestArea = area;
            }
        }
    }
    return best;
}

std::optional<render::Hit> ExtrudeMode::faceAt(const QPointF &at) const {
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    auto hit = m_viewport.scene().pick(m_viewport.camera(), size, {at.x(), at.y()}, 0);
    if (!hit || !isFace(hit->item))
        return {};
    return hit;
}

/** The region under the pointer, when no face of the model lies in front of it. */
std::optional<ExtrudeMode::RegionHit> ExtrudeMode::visibleRegionAt(const QPointF &at) const {
    auto region = regionAt(at);
    if (!region)
        return {};
    if (const auto face = faceAt(at)) {
        const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
        const auto ray = m_viewport.camera().ray({at.x(), at.y()}, size);
        if (region->along > render::dot(face->point - ray.from, ray.direction) + IN_FRONT)
            return {};
    }
    return region;
}

void ExtrudeMode::hover(const std::optional<QPointF> &at) {
    if (!m_on)
        return;
    const auto lit = at && !m_panel->wantsFace() ? visibleRegionAt(*at) : std::nullopt;
    const auto key = [](const std::optional<RegionHit> &hit) { return hit ? hit->sketch + u'/' + hit->region : QString(); };
    if (key(lit) == key(m_lit))
        return;
    m_lit = lit;
    outline();
}

bool ExtrudeMode::press(const QMouseEvent &, bool) {
    if (m_on)
        m_card->close(); // a drag answers no too
    return false;
}

bool ExtrudeMode::click(const QPointF &at) {
    if (!m_on)
        return false;
    if (m_panel->wantsFace()) {
        if (const auto face = faceAt(at)) {
            QString why;
            if (const auto name = faceName(face->item, &why))
                m_panel->setToFace(*name);
            else
                m_panel->refuse(why);
        }
        return true;
    }
    if (const auto region = visibleRegionAt(at))
        pickRegion(*region, at);
    else if (const auto face = faceAt(at))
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
    if (!m_on || !m_waiting.isEmpty() || !m_panel->read())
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
    const auto before = featureIds(m_project);
    if (!m_project.execute(commandText(type, args, {}))) {
        m_panel->refuse(m_project.problem());
        return;
    }
    m_panel->refuse({});
    for (const auto &id : featureIds(m_project))
        if (!before.contains(id))
            m_waiting = id;
    if (!m_project.rebuild().isRunning)
        rebuilt();
}

/** After a rebuild: the step that was added is taken back when it could not be built (S3, S6), and kept otherwise. */
void ExtrudeMode::rebuilt() {
    if (m_waiting.isEmpty() || m_project.rebuild().isRunning)
        return;
    const auto step = std::exchange(m_waiting, {});
    const auto state = readRebuildState(m_project.query(QStringLiteral("rebuild")).value_or(QByteArray()));
    const auto found = std::ranges::find(state.toFix, step, &StepToFix::id);
    if (found != state.toFix.end() && found->failed) {
        const auto reason = (found->reason + u' ' + found->advice).trimmed();
        m_project.undo();
        m_panel->refuse(reason.isEmpty() ? tr("This step cannot be built.") : reason);
        m_panel->enter();
        return;
    }
    finish(step);
}

void ExtrudeMode::finish(const QString &step) {
    QString name = step;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == step)
                name = feature.name;
    m_said = tr("%1 added, %2").arg(name, m_panel->shownDistance());
    QAccessibleAnnouncementEvent event(&m_viewport, m_said);
    QAccessible::updateAccessibility(&event);
    m_tools.endActive();
    m_selection.set({render::Item{.body = step.toStdString(), .kind = render::Kind::body, .number = 0}});
}

bool ExtrudeMode::isWaitingForPick() const {
    return m_on && (m_panel->wantsFace() || (m_regions.isEmpty() && std::ranges::none_of(m_selection.items(), isFace)));
}

std::optional<QString> ExtrudeMode::hint() const {
    if (!m_on)
        return {};
    if (m_panel->wantsFace())
        return tr("Click the face where it ends");
    if (isWaitingForPick())
        return tr("Click a closed region or a flat face");
    return tr("Click more to add them · Enter adds the step · Esc cancels");
}

bool ExtrudeMode::hintIsNeeded() const { return isWaitingForPick(); }

std::optional<QString> ExtrudeMode::properties() const {
    if (!m_on)
        return {};
    return QString();
}

void ExtrudeMode::projectStarted() {
    if (m_on)
        m_tools.endActive();
    m_asked.clear();
}

void ExtrudeMode::workspaceLeft() {
    if (m_on)
        m_tools.endActive();
}
