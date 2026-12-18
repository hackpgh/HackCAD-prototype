#include "shape_mode.h"

#include "interface_scale.h"
#include "project.h"
#include "rebuild_state.h"
#include "selection.h"
#include "shape_ghost.h"
#include "sketch_command.h"
#include "sketch_geometry.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QListWidget>
#include <QSet>

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr double CURVE_REACH = 6; ///< In pixels at 100 %: how near a curve the pointer must be to pick it.

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

QSet<QString> featureIds(const Project &project) {
    QSet<QString> ids;
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            ids.insert(feature.id);
    return ids;
}

/** An entity of a sketch by its ID; empty when there is none. */
QJsonObject entityOf(const SketchState &sketch, const QString &id) {
    for (const auto &value : sketch.entities)
        if (const auto entity = value.toObject(); entity[QLatin1String("id")].toString() == id)
            return entity;
    return {};
}

render::Vec2 pointOf(const QJsonValue &value) {
    const auto list = value.toArray();
    return {list.at(0).toDouble(), list.at(1).toDouble()};
}

/** A name of the core as people read it: "line-3" is "Line 3". */
QString wordsOf(QString id) {
    id.replace(u'-', u' ');
    if (!id.isEmpty())
        id[0] = id[0].toUpper();
    return id;
}

/** A profile of a loft as the list shows it: the name of its sketch, and which region of it when it has several. */
QString regionWords(const SketchState &sketch, const QString &region) {
    if (sketch.regions.size() < 2)
        return sketch.name;
    const auto found = std::ranges::find(sketch.regions, region, &SketchState::Region::name);
    return ShapeMode::tr("%1 · region %2").arg(sketch.name).arg(found - sketch.regions.begin() + 1);
}

const SketchState::Region *regionOf(const SketchState &sketch, const QString &name) {
    const auto found = std::ranges::find(sketch.regions, name, &SketchState::Region::name);
    return found == sketch.regions.end() ? nullptr : &*found;
}

} // namespace

ShapeMode::ShapeMode(Kind kind, const ModeHost &host)
    : m_kind(kind), m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_viewport(host.viewport),
      m_panel(new ShapePanel(kind, host.project, host.properties.parentWidget())), m_openProperties(host.openProperties) {
    setParent(&host.owner);
    QString tool;
    switch (kind) {
    case Kind::Revolve:
        tool = u"revolve"_s;
        break;
    case Kind::Sweep:
        tool = u"sweep"_s;
        break;
    case Kind::Loft:
        tool = u"loft"_s;
        break;
    }
    m_type = u"add_"_s + tool;
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1);
    m_panel->hide();
    m_tools.build(tool, [this] { start(); }, [this] { end(); }, this);
    m_viewport.addLayer(*this, Rank::ModelTool);
    m_viewport.keep(*this);
    connect(m_panel, &ShapePanel::accepted, this, &ShapeMode::commit);
    connect(m_panel, &ShapePanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &ShapePanel::clearWanted, this, &ShapeMode::clear);
    connect(m_panel, &ShapePanel::clearPathWanted, this, [this] {
        m_path.clear();
        m_pathSketch.clear();
        show();
    });
    connect(m_panel, &ShapePanel::edited, this, [this] {
        if (m_on)
            outline();
        announce();
    });
    host.onNarrowChanged([this] {
        m_opened = false;
        show();
    });
    connect(&m_project, &Project::bodiesChanged, this, &ShapeMode::rebuilt);
    connect(&m_project, &Project::featuresChanged, this, [this] {
        if (m_on)
            readSketches();
    });
    join(host.modes);
}

ShapeMode::~ShapeMode() = default;

void ShapeMode::start() {
    m_on = true;
    m_panel->reset();
    m_regions.clear();
    m_path.clear();
    m_sketch.clear();
    m_pathSketch.clear();
    m_part.clear();
    m_axis.clear();
    m_waiting.clear();
    readSketches();
    m_panel->nameParts(true);
    m_panel->show();
    show();
}

void ShapeMode::end() {
    m_on = false;
    if (m_opened)
        m_openProperties(false);
    m_opened = false;
    m_panel->hide();
    m_panel->nameParts(false);
    m_sketches.clear();
    m_regions.clear();
    m_path.clear();
    m_lit.reset();
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
    m_ghost.reset();
    m_viewport.update();
    announce();
}

void ShapeMode::clear() {
    m_regions.clear();
    m_sketch.clear();
    m_axis.clear();
    m_panel->list().clear();
    show();
}

void ShapeMode::readSketches() {
    m_sketches.clear();
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.type == QLatin1String("sketch"))
                if (auto sketch = readSketch(m_project, feature.id); sketch && !sketch->entities.isEmpty())
                    m_sketches.push_back(std::move(*sketch));
    if (!m_sketch.isEmpty() && !sketchOf(m_sketch)) {
        m_regions.clear(); // the sketch is gone, with what was picked in it
        m_axis.clear();
    }
    if (!m_pathSketch.isEmpty() && !sketchOf(m_pathSketch))
        m_path.clear();
    for (const auto &key : m_panel->profiles())
        if (!sketchOf(key.section(u'/', 0, 0)))
            m_panel->removeProfile(key);
    outline();
}

const SketchState *ShapeMode::sketchOf(const QString &id) const {
    const auto found = std::ranges::find(m_sketches, id, &SketchState::id);
    return found == m_sketches.end() ? nullptr : &*found;
}

ShapeMode::Pick ShapeMode::pickAt(const QPointF &at) const {
    Pick pick{.region = visibleRegionAt(m_viewport, m_sketches, at), .curve = std::nullopt};
    if (m_kind == Kind::Loft)
        return pick;
    const auto curve = curveAt(m_viewport, m_sketches, at, scaled(CURVE_REACH));
    if (!curve)
        return pick;
    if (m_kind == Kind::Revolve) {
        const auto *sketch = sketchOf(curve->sketch);
        const bool isLine = sketch && entityOf(*sketch, curve->curve)[QLatin1String("kind")].toString() == QLatin1String("line");
        const bool fits = m_sketch.isEmpty() || curve->sketch == m_sketch;
        if (isLine && fits && (curve->isConstruction || (!m_regions.isEmpty() && m_axis.isEmpty())))
            return {.region = std::nullopt, .curve = curve};
        return pick;
    }
    // A sweep: a curve wins unless it is the edge of the region under the pointer, while no profile is picked yet.
    if (!pick.region || pick.region->sketch != curve->sketch || !m_regions.isEmpty())
        return {.region = std::nullopt, .curve = curve};
    return pick;
}

void ShapeMode::hover(const std::optional<QPointF> &at) {
    if (!m_on)
        return;
    std::optional<QString> lit;
    if (at) {
        const auto pick = pickAt(*at);
        if (pick.curve)
            lit = pick.curve->sketch + u"/#"_s + pick.curve->curve;
        else if (pick.region)
            lit = pick.region->sketch + u'/' + pick.region->region;
    }
    if (lit == m_lit)
        return;
    m_lit = lit;
    outline();
}

bool ShapeMode::click(const QPointF &at) {
    if (!m_on)
        return false;
    const auto pick = pickAt(at);
    if (pick.curve)
        pickCurve(*pick.curve);
    else if (pick.region)
        pickRegion(*pick.region);
    return true;
}

void ShapeMode::pickRegion(const RegionHit &hit) {
    const auto *sketch = sketchOf(hit.sketch);
    if (!sketch)
        return;
    if (m_kind == Kind::Loft) {
        const auto key = hit.sketch + u'/' + hit.region;
        if (!m_panel->removeProfile(key))
            m_panel->addProfile(key, regionWords(*sketch, hit.region));
        if (m_part.isEmpty())
            m_part = sketch->part;
        show();
        return;
    }
    if (hit.sketch != m_sketch) {
        m_regions.clear();
        m_axis.clear();
        m_sketch = hit.sketch;
        m_part = sketch->part;
    }
    if (!m_regions.removeOne(hit.region))
        m_regions << hit.region;
    if (m_kind == Kind::Revolve && m_axis.isEmpty() && !m_regions.isEmpty())
        if (const auto lines = constructionLines(*sketch); lines.size() == 1)
            m_axis = lines.first(); // one construction line: that is the axis, and the ghost shows at once (R-FEAT-005 TC-4)
    show();
    m_panel->enter();
}

void ShapeMode::pickCurve(const CurveHit &hit) {
    if (m_kind == Kind::Revolve) {
        if (m_sketch.isEmpty()) {
            m_sketch = hit.sketch;
            if (const auto *sketch = sketchOf(hit.sketch))
                m_part = sketch->part;
        }
        m_axis = m_axis == hit.curve ? QString() : hit.curve;
        show();
        return;
    }
    if (hit.sketch != m_pathSketch) {
        m_path.clear();
        m_pathSketch = hit.sketch;
    }
    if (!m_path.removeOne(hit.curve))
        m_path << hit.curve;
    show();
    if (!m_path.isEmpty())
        m_panel->enter();
}

/** Says in the panel what is picked, opens the panel over a narrow window, and draws it. */
void ShapeMode::show() {
    if (!m_on)
        return;
    m_panel->showProfile(m_kind == Kind::Loft ? int(m_panel->profiles().size()) : int(m_regions.size()));
    m_panel->showAxis(m_axis.isEmpty() ? QString() : wordsOf(m_axis));
    m_panel->showPath(int(m_path.size()));
    const bool picked = !m_regions.isEmpty() || !m_path.isEmpty() || !m_panel->profiles().isEmpty();
    // In a narrow window the fields are behind the rail: they come over the view once something is picked.
    if (picked && m_openProperties(true)) {
        m_opened = true;
        m_panel->enter(); // as in Extrude: typing goes on into the first field
    }
    outline();
    announce();
}

/** The thin curves of all sketches, what is picked, what lies under the pointer, and the ghost. */
void ShapeMode::outline() {
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
    m_ghost.reset();
    m_wrong = false;
    if (!m_on)
        return;
    render::Drawing picked(render::Plane{}), ghost(render::Plane{});
    const auto put = [](render::Drawing &drawing, const SketchState &sketch, const std::vector<render::Vec2> &line) {
        std::vector<render::Vec3> points;
        for (const auto &point : line)
            points.push_back(sketch.place.at(point));
        drawing.line_in_space(points);
    };
    const auto putRegion = [&](render::Drawing &drawing, const SketchState &sketch, const SketchState::Region &region) {
        for (auto line : region.outlines) {
            line.push_back(line.front());
            put(drawing, sketch, line);
        }
    };
    for (const auto &sketch : m_sketches) {
        render::Drawing all(sketch.place), lit(sketch.place), fill(sketch.place);
        for (const auto &value : sketch.entities) {
            const auto entity = value.toObject();
            const auto id = entity[QLatin1String("id")].toString();
            const auto line = outlineOf(entity);
            all.line(line);
            const bool isPicked = (sketch.id == m_sketch && id == m_axis) || (sketch.id == m_pathSketch && m_path.contains(id));
            if (isPicked)
                put(picked, sketch, line);
            if (m_lit == sketch.id + u"/#"_s + id)
                lit.line(line);
        }
        for (const auto &region : sketch.regions) {
            const auto key = sketch.id + u'/' + region.name;
            const bool isPicked = m_kind == Kind::Loft ? m_panel->profiles().contains(key) : sketch.id == m_sketch && m_regions.contains(region.name);
            if (isPicked) {
                putRegion(picked, sketch, region);
                if (region.outlines.size() == 1)
                    fill.fill(region.outlines[0]);
            }
            if (m_lit == key)
                addOutlines(lit, region);
        }
        if (!all.empty())
            m_all.push_back(all.body());
        if (!fill.empty())
            m_all.push_back(fill.body()); // its surface shows the pick
        if (!lit.empty())
            m_hovered = lit.body();
    }
    // The ghost: the turned profile of a revolve, or the line a loft goes along.
    if (const auto *sketch = sketchOf(m_sketch); m_kind == Kind::Revolve && sketch && !m_regions.isEmpty() && !m_axis.isEmpty()) {
        const auto line = entityOf(*sketch, m_axis);
        const auto from = pointOf(line[QLatin1String("start")]), to = pointOf(line[QLatin1String("end")]);
        Outlines outlines;
        for (const auto &name : m_regions)
            if (const auto *region = regionOf(*sketch, name)) {
                m_wrong = m_wrong || crossesAxis(region->outlines, from, to);
                outlines.insert(outlines.end(), region->outlines.begin(), region->outlines.end());
            }
        // The angle is that of the panel: the ghost turns as it is typed.
        const double angle = m_panel->arguments(false)[QLatin1String("angle")].toDouble(360);
        for (const auto &points : revolveGhost(sketch->place, outlines, from, to, angle))
            ghost.line_in_space(points);
    }
    if (m_kind == Kind::Loft && m_panel->profiles().size() >= 2) {
        std::vector<render::Vec3> middles;
        for (const auto &key : m_panel->profiles())
            if (const auto *sketch = sketchOf(key.section(u'/', 0, 0)))
                if (const auto *region = regionOf(*sketch, key.section(u'/', 1)); region && !region->outlines.empty())
                    middles.push_back(middleOf(sketch->place, region->outlines[0]));
        m_wrong = foldsBack(middles);
        ghost.line_in_space(middles);
    }
    if (!picked.empty())
        m_picked = picked.body();
    if (!ghost.empty())
        m_ghost = ghost.body();
    const QString crosses = tr("The profile crosses the axis");
    if (m_kind == Kind::Revolve && m_wrong)
        m_panel->refuse(crosses);
    else if (m_panel->problem() == crosses)
        m_panel->refuse({});
    m_viewport.update();
}

void ShapeMode::draw(render::View &view, const ViewColours &colours) {
    if (!m_on)
        return;
    if (m_lit)
        view.hovered.reset(); // what the tool would pick is lit, not the face under it
    for (const auto &all : m_all)
        view.layers.push_back({.body = all, .fill = colour(colours.accentFace, 0.35F), .line = colour(colours.planeEdge, 1), .width = 1, .over = true});
    if (m_hovered)
        view.layers.push_back({.body = m_hovered, .fill = {}, .line = colour(colours.hoverEdge, 1), .width = 3, .over = true});
    if (m_picked)
        view.layers.push_back({.body = m_picked, .fill = {}, .line = colour(colours.accent, 1), .width = 2, .over = true});
    if (m_ghost)
        view.layers.push_back({.body = m_ghost, .fill = {}, .line = colour(m_wrong ? colours.sketchConflict : colours.accent, 0.8F), .width = 1.5F, .over = true});
}

/** What the tool still needs, in the words of the hint bar (S1); empty when it can add the step. */
QString ShapeMode::missing() const {
    switch (m_kind) {
    case Kind::Revolve:
        if (m_regions.isEmpty())
            return tr("Click a closed region to turn");
        if (m_axis.isEmpty())
            return tr("Now click the axis");
        return {};
    case Kind::Sweep:
        if (m_path.isEmpty())
            return m_regions.isEmpty() ? tr("Click a closed region, or click the path for a round profile") : tr("Now click the path");
        return {};
    case Kind::Loft:
        if (m_panel->profiles().isEmpty())
            return tr("Click a closed region: the first profile");
        if (m_panel->profiles().size() == 1)
            return tr("Now click the next profile");
        return {};
    }
    return {};
}

std::optional<QString> ShapeMode::hint() const {
    if (!m_on)
        return {};
    if (const auto what = missing(); !what.isEmpty())
        return what;
    if (m_wrong)
        return m_kind == Kind::Revolve ? tr("The profile crosses the axis")
                                       : tr("The profiles are out of order · Alt+Up and Alt+Down in the list move them");
    if (m_kind == Kind::Revolve)
        return tr("Enter adds the step · Esc cancels");
    return tr("Click more to add them · Enter adds the step · Esc cancels");
}

bool ShapeMode::hintIsNeeded() const { return m_on && (!missing().isEmpty() || m_wrong); }

/** Adds the step: Enter or OK. */
void ShapeMode::commit() {
    if (!m_on || !m_waiting.isEmpty() || !m_panel->read())
        return;
    if (const auto what = missing(); !what.isEmpty()) {
        m_panel->refuse(what);
        return;
    }
    QJsonObject args = m_panel->arguments(m_kind == Kind::Sweep && m_regions.isEmpty());
    if (m_kind == Kind::Loft) {
        QJsonArray profiles;
        for (const auto &key : m_panel->profiles())
            profiles.append(QJsonObject{{u"sketch"_s, key.section(u'/', 0, 0)}, {u"region"_s, key.section(u'/', 1)}});
        args.insert(u"profiles"_s, profiles);
    } else if (!m_regions.isEmpty()) {
        args.insert(u"sketch"_s, m_sketch);
        args.insert(u"regions"_s, QJsonArray::fromStringList(m_regions));
    }
    if (m_kind == Kind::Revolve)
        args.insert(u"axis"_s, m_axis);
    if (m_kind == Kind::Sweep) {
        args.insert(u"path"_s, QJsonObject{{u"sketch"_s, m_pathSketch}, {u"curves"_s, QJsonArray::fromStringList(m_path)}});
        if (m_part.isEmpty())
            if (const auto *sketch = sketchOf(m_pathSketch))
                m_part = sketch->part;
    }
    args.insert(u"part"_s, m_part);
    const auto before = featureIds(m_project);
    if (!m_project.execute(commandText(m_type, args, {}))) {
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

/** After a rebuild: the step that was added is taken back when it could not be built, and kept otherwise. */
void ShapeMode::rebuilt() {
    if (m_waiting.isEmpty() || m_project.rebuild().isRunning)
        return;
    const auto step = std::exchange(m_waiting, {});
    const auto state = readRebuildState(m_project.query(u"rebuild"_s).value_or(QByteArray()));
    const auto found = std::ranges::find(state.toFix, step, &StepToFix::id);
    if (found != state.toFix.end() && found->failed) {
        const auto reason = (found->reason + u' ' + found->advice).trimmed();
        m_project.undo();
        m_panel->refuse(reason.isEmpty() ? tr("This step cannot be built.") : reason);
        return;
    }
    QString name = step;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == step)
                name = feature.name;
    m_said = tr("%1 added").arg(name);
    QAccessibleAnnouncementEvent event(&m_viewport, m_said);
    QAccessible::updateAccessibility(&event);
    m_tools.endActive();
    m_selection.set({render::Item{.body = step.toStdString(), .kind = render::Kind::body, .number = 0}});
}

std::optional<QString> ShapeMode::properties() const {
    if (!m_on)
        return {};
    return QString();
}

void ShapeMode::projectStarted() {
    if (m_on)
        m_tools.endActive();
}

void ShapeMode::workspaceLeft() {
    if (m_on)
        m_tools.endActive();
}
