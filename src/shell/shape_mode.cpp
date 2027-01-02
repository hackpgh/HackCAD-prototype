#include "shape_mode.h"

#include "interface_scale.h"
#include "project.h"
#include "selection.h"
#include "shape_ghost.h"
#include "sketch_geometry.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QListWidget>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_L1;
using Qt::StringLiterals::operator""_s;

constexpr double CURVE_REACH = 6; ///< In pixels at 100 %: how near a curve the pointer must be to pick it.

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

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
    : ModelOperationMode(host), m_kind(kind), m_panel(new ShapePanel(kind, host.project, host.properties.parentWidget())) {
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
    setUp(tool, *m_panel, host);
    opens(tool, tool); // R-HIST-013
    connect(m_panel, &ShapePanel::accepted, this, [this] { commit(); });
    connect(m_panel, &ShapePanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &ShapePanel::clearWanted, this, &ShapeMode::clear);
    connect(m_panel, &ShapePanel::clearPathWanted, this, [this] {
        m_path.clear();
        m_pathSketch.clear();
        show();
    });
    connect(m_panel, &ShapePanel::edited, this, [this] {
        if (isOn())
            outline();
        preview(); // R-FEAT-009 C1
        announce();
    });
    join(host.modes);
}

ShapeMode::~ShapeMode() = default;

void ShapeMode::begin() {
    m_panel->reset();
    m_regions.clear();
    m_path.clear();
    m_sketch.clear();
    m_pathSketch.clear();
    m_part.clear();
    m_axis.clear();
    m_note.clear();
    readSketches();
    m_panel->nameParts(true);
    m_panel->show();
    show();
}

/** The step opened again: its regions, axis, path or profiles are what is picked (R-HIST-013). */
bool ShapeMode::load(const QJsonObject &step) {
    const auto settings = step[QLatin1String("settings")].toObject();
    const auto texts = [](const QJsonValue &list) {
        QStringList all;
        for (const auto &one : list.toArray())
            all << one.toString();
        return all;
    };
    m_panel->load(m_project, settings, step[QLatin1String("formulas")].toObject());
    m_part = step[QLatin1String("part")].toString();
    m_sketch = settings[QLatin1String("sketch")].toString();
    m_regions = texts(settings[QLatin1String("regions")]);
    m_axis = settings[QLatin1String("axis")].toString();
    m_pathSketch = settings[QLatin1String("path")][QLatin1String("sketch")].toString();
    m_path = texts(settings[QLatin1String("path")][QLatin1String("curves")]);
    for (const auto &value : settings[QLatin1String("profiles")].toArray()) {
        const auto sketch = value[QLatin1String("sketch")].toString(), region = value[QLatin1String("region")].toString();
        const auto *state = sketchOf(sketch);
        m_panel->addProfile(sketch + u'/' + region, state ? regionWords(*state, region) : region);
    }
    show();
    return true;
}

void ShapeMode::forget() {
    m_panel->nameParts(false);
    m_sketches.clear();
    m_regions.clear();
    m_path.clear();
    m_lit.reset();
    m_note.clear();
    m_axes.clear();
    m_axisLines.clear();
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
    m_ghost.reset();
}

void ShapeMode::clear() {
    m_regions.clear();
    m_sketch.clear();
    m_axis.clear();
    m_note.clear();
    m_panel->list().clear();
    show();
}

void ShapeMode::readSketches() {
    m_sketches.clear();
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.type == QLatin1String("sketch"))
                if (auto sketch = readSketch(m_project, feature.id); sketch) {
                    QJsonArray own; // a reference in a sketch is no axis and no path
                    for (const auto &entity : std::as_const(sketch->entities))
                        if (overlayOf(entity.toObject()).isEmpty())
                            own.append(entity);
                    sketch->entities = own;
                    if (!sketch->entities.isEmpty())
                        m_sketches.push_back(std::move(*sketch));
                }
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
    Pick pick{.region = visibleRegionAt(m_viewport, m_sketches, at), .curve = std::nullopt, .axis = std::nullopt};
    if (m_kind == Kind::Loft)
        return pick;
    const auto curve = curveAt(m_viewport, m_sketches, at, scaled(CURVE_REACH));
    if (m_kind == Kind::Revolve) {
        if (curve) {
            const auto *sketch = sketchOf(curve->sketch);
            const bool isLine = sketch && entityOf(*sketch, curve->curve)[QLatin1String("kind")].toString() == QLatin1String("line");
            const bool fits = m_sketch.isEmpty() || curve->sketch == m_sketch;
            if (isLine && fits && (curve->isConstruction || (!m_regions.isEmpty() && m_axis.isEmpty())))
                return {.region = std::nullopt, .curve = curve, .axis = std::nullopt};
        }
        // The lines of the origin and the axes of the profile's sketch, once there is a profile (R-FEAT-005 C5: first the profile).
        if (!m_regions.isEmpty())
            if (auto axis = axisAt(m_viewport, m_axes, at, scaled(CURVE_REACH)))
                return {.region = std::nullopt, .curve = std::nullopt, .axis = std::move(axis)};
        return pick;
    }
    if (!curve)
        return pick;
    // A sweep: a curve wins unless it is the edge of the region under the pointer, while no profile is picked yet.
    if (!pick.region || pick.region->sketch != curve->sketch || !m_regions.isEmpty())
        return {.region = std::nullopt, .curve = curve, .axis = std::nullopt};
    return pick;
}

void ShapeMode::hover(const std::optional<QPointF> &at) {
    if (!isOn())
        return;
    std::optional<QString> lit;
    if (at) {
        const auto pick = pickAt(*at);
        if (pick.axis)
            lit = u"axis:"_s + pick.axis->name;
        else if (pick.curve)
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
    if (!isOn())
        return false;
    const auto pick = pickAt(at);
    m_note.clear();
    if (pick.axis) {
        pickAxis(*pick.axis);
    } else if (pick.curve) {
        pickCurve(*pick.curve);
    } else if (pick.region) {
        pickRegion(*pick.region);
    } else if (m_kind == Kind::Revolve && !m_regions.isEmpty() && m_axis.isEmpty()) {
        m_note = tr("That is not an axis. Click a line of the sketch, its x or y, or the X, Y or Z line of the origin");
        show();
    }
    return true;
}

/** An axis of the origin or of the sketch: taken when it lies in the plane of the profile, else the hint bar says why not (C3). */
void ShapeMode::pickAxis(const RevolveAxis &axis) {
    const auto *sketch = sketchOf(m_sketch);
    if (!sketch)
        return;
    if (!axisInSketch(*sketch, axis.name)) {
        m_note = tr("%1 does not lie in the plane of %2. Click an axis in it").arg(axisWords(axis.name), sketch->name);
        show();
        return;
    }
    m_axis = m_axis == axis.name ? QString() : axis.name;
    show();
}

/** The two points of the axis in the profile's sketch; nothing when it has none, or it does not lie in its plane. */
std::optional<std::pair<render::Vec2, render::Vec2>> ShapeMode::axisEnds(const SketchState &sketch) const {
    if (isRevolveAxis(m_axis))
        return axisInSketch(sketch, m_axis);
    const auto line = entityOf(sketch, m_axis);
    if (line.isEmpty())
        return std::nullopt;
    return std::pair{pointOf(line[QLatin1String("start")]), pointOf(line[QLatin1String("end")])};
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
    if (!isOn())
        return;
    m_panel->showProfile(m_kind == Kind::Loft ? int(m_panel->profiles().size()) : int(m_regions.size()));
    m_panel->showAxis(m_axis.isEmpty() ? QString() : isRevolveAxis(m_axis) ? axisWords(m_axis) : wordsOf(m_axis));
    m_panel->showPath(int(m_path.size()));
    const bool picked = !m_regions.isEmpty() || !m_path.isEmpty() || !m_panel->profiles().isEmpty();
    if (openOver(picked))
        m_panel->enter(); // as in Extrude: typing goes on into the first field
    outline();
    preview();
    announce();
}

/** What is drawn on the way to the layers: the picked curves, the ghost, and the axis under the pointer. */
struct ShapeMode::Lines {
    render::Drawing picked{render::Plane{}}, ghost{render::Plane{}}, litAxis{render::Plane{}};
};

namespace {

void putLine(render::Drawing &drawing, const SketchState &sketch, const std::vector<render::Vec2> &line) {
    std::vector<render::Vec3> points;
    for (const auto &point : line)
        points.push_back(sketch.place.at(point));
    drawing.line_in_space(points);
}

void putRegion(render::Drawing &drawing, const SketchState &sketch, const SketchState::Region &region) {
    for (auto line : region.outlines) {
        line.push_back(line.front());
        putLine(drawing, sketch, line);
    }
}

} // namespace

/** The axes that Revolve offers, one layer for each colour: X with the sketch's x, Y with its y, and Z. */
void ShapeMode::outlineAxes(Lines &lines) {
    m_axes = revolveAxes(axisHalf(m_viewport, m_sketches), sketchOf(m_sketch));
    std::array<render::Drawing, 3> byColour{render::Drawing(render::Plane{}), render::Drawing(render::Plane{}), render::Drawing(render::Plane{})};
    for (const auto &axis : m_axes) {
        byColour.at(std::size_t(axis.colour)).line_in_space({axis.from, axis.to});
        if (m_lit == u"axis:"_s + axis.name)
            lines.litAxis.line_in_space({axis.from, axis.to});
        if (axis.name == m_axis)
            lines.picked.line_in_space({axis.from, axis.to});
    }
    for (std::size_t i = 0; i < byColour.size(); ++i)
        if (!byColour[i].empty())
            m_axisLines.emplace_back(byColour[i].body(), int(i));
}

/** The thin curves of all sketches, with what is picked and what lies under the pointer. */
void ShapeMode::outlineSketches(Lines &lines) {
    for (const auto &sketch : m_sketches) {
        render::Drawing all(sketch.place), lit(sketch.place), fill(sketch.place);
        for (const auto &value : sketch.entities) {
            const auto entity = value.toObject();
            const auto id = entity[QLatin1String("id")].toString();
            const auto line = outlineOf(entity);
            all.line(line);
            const bool isPicked = (sketch.id == m_sketch && id == m_axis) || (sketch.id == m_pathSketch && m_path.contains(id));
            if (isPicked)
                putLine(lines.picked, sketch, line);
            if (m_lit == sketch.id + u"/#"_s + id)
                lit.line(line);
        }
        for (const auto &region : sketch.regions) {
            const auto key = sketch.id + u'/' + region.name;
            const bool isPicked = m_kind == Kind::Loft ? m_panel->profiles().contains(key) : sketch.id == m_sketch && m_regions.contains(region.name);
            if (isPicked) {
                putRegion(lines.picked, sketch, region);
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
    if (!lines.litAxis.empty())
        m_hovered = lines.litAxis.body();
}

/** The ghost: the turned profile of a revolve, or the line a loft goes along. */
void ShapeMode::outlineGhost(Lines &lines) {
    const auto *profile = sketchOf(m_sketch);
    const auto ends = m_kind == Kind::Revolve && profile && !m_regions.isEmpty() && !m_axis.isEmpty() ? axisEnds(*profile) : std::nullopt;
    if (ends) {
        const auto &[from, to] = *ends;
        Outlines outlines;
        for (const auto &name : m_regions)
            if (const auto *region = regionOf(*profile, name)) {
                m_wrong = m_wrong || crossesAxis(region->outlines, from, to);
                outlines.insert(outlines.end(), region->outlines.begin(), region->outlines.end());
            }
        // The angle is that of the panel: the ghost turns as it is typed.
        const double angle = m_panel->arguments(false)[QLatin1String("angle")].toDouble(360);
        for (const auto &points : revolveGhost(profile->place, outlines, from, to, angle))
            lines.ghost.line_in_space(points);
    }
    if (m_kind == Kind::Loft && m_panel->profiles().size() >= 2) {
        std::vector<render::Vec3> middles;
        for (const auto &key : m_panel->profiles())
            if (const auto *sketch = sketchOf(key.section(u'/', 0, 0)))
                if (const auto *region = regionOf(*sketch, key.section(u'/', 1)); region && !region->outlines.empty())
                    middles.push_back(middleOf(sketch->place, region->outlines[0]));
        m_wrong = foldsBack(middles);
        lines.ghost.line_in_space(middles);
    }
}

void ShapeMode::outline() {
    m_all.clear();
    m_picked.reset();
    m_hovered.reset();
    m_ghost.reset();
    m_axisLines.clear();
    m_wrong = false;
    if (!isOn())
        return;
    Lines lines;
    if (m_kind == Kind::Revolve)
        outlineAxes(lines);
    outlineSketches(lines);
    outlineGhost(lines);
    if (!lines.picked.empty())
        m_picked = lines.picked.body();
    if (!lines.ghost.empty())
        m_ghost = lines.ghost.body();
    const QString crosses = tr("The profile crosses the axis");
    if (m_kind == Kind::Revolve && m_wrong)
        m_panel->refuse(crosses);
    else if (m_panel->problem() == crosses)
        m_panel->refuse({});
    m_viewport.update();
}

void ShapeMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn())
        return;
    if (m_lit)
        view.hovered.reset(); // what the tool would pick is lit, not the face under it
    for (const auto &[line, axis] : m_axisLines)
        view.layers.push_back({.body = line, .fill = {}, .line = colour(colours.axes.at(std::size_t(axis)).strong, 0.8F), .width = 1.5, .over = false});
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
    if (!isOn())
        return {};
    if (!m_note.isEmpty())
        return m_note;
    if (const auto what = missing(); !what.isEmpty())
        return what;
    if (m_wrong)
        return m_kind == Kind::Revolve ? tr("The profile crosses the axis")
                                       : tr("The profiles are out of order · Alt+Up and Alt+Down in the list move them");
    if (m_kind == Kind::Revolve)
        return tr("Enter adds the step · Esc cancels");
    return tr("Click more to add them · Enter adds the step · Esc cancels");
}

bool ShapeMode::hintIsNeeded() const { return isOn() && (!missing().isEmpty() || m_wrong || !m_note.isEmpty()); }

/** What stands in the way is a message, which stays in full (R-TYPE-014 C4). */
bool ShapeMode::hintFades() const { return isOn() && m_note.isEmpty() && !m_wrong; }

std::optional<bool> ShapeMode::hasOwnPick(const QString &what) const {
    if (what == "profile"_L1)
        return !m_regions.isEmpty();
    if (what == "axis"_L1)
        return !m_axis.isEmpty();
    if (what == "path"_L1)
        return !m_path.isEmpty();
    return what == "next"_L1 ? std::optional(m_panel->profiles().size() > 1) : std::nullopt;
}

/** Adds the step: Enter or OK. */
bool ShapeMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> ShapeMode::command(QString *why) const {
    if (const auto what = missing(); !what.isEmpty()) {
        if (why)
            *why = what;
        return std::nullopt;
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
    auto part = m_part;
    if (m_kind == Kind::Sweep) {
        args.insert(u"path"_s, QJsonObject{{u"sketch"_s, m_pathSketch}, {u"curves"_s, QJsonArray::fromStringList(m_path)}});
        if (part.isEmpty())
            if (const auto *sketch = sketchOf(m_pathSketch))
                part = sketch->part;
    }
    args.insert(u"part"_s, part);
    return Command{.type = m_type, .args = args};
}

void ShapeMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString ShapeMode::saying(const QString &name) const { return tr("%1 added").arg(name); }
