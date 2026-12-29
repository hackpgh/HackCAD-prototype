#include "sketch_pattern.h"

#include "project.h"
#include "sketch_command.h"
#include "sketch_geometry.h"
#include "sketch_glyphs.h"
#include "theme.h"
#include "viewport.h"

#include <QAction>
#include <QApplication>
#include <QJsonArray>
#include <QJsonValue>
#include <QLineF>
#include <QMenu>
#include <QMouseEvent>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

/** The pattern that a shape is a copy in; empty for any other shape. */
QString patternIdOf(const QJsonObject &entity) { return entity["pattern"_L1]["id"_L1].toString(); }

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

bool holds(const QJsonValue &ids, const QString &id) {
    const auto all = ids.toArray();
    return std::any_of(all.begin(), all.end(), [&](const QJsonValue &one) { return one.toString() == id; });
}

} // namespace

SketchPattern::SketchPattern(Project &project, SketchPicks &picks, Viewport &viewport, QObject *parent)
    : SketchToolObject(parent), m_project(project), m_picks(picks), m_viewport(viewport) {
    viewport.addLayer(*this, Rank::SketchTools);
}

void SketchPattern::setSketch(const std::optional<SketchState> &sketch) {
    m_sketch = sketch;
    m_lit.reset(); // until the pointer moves
    if (!m_sketch) {
        end();
        return;
    }
    const auto count = m_chosen.size();
    m_chosen.removeIf([this](const QString &id) { return entityOf(m_sketch->entities, id).isEmpty(); });
    const bool isGone = isPicking() && std::none_of(m_sketch->patterns.begin(), m_sketch->patterns.end(), [this](const QJsonValue &one) { return one["id"_L1].toString() == m_pattern; });
    if (isGone)
        end();
    else if (m_chosen.size() != count)
        emit changed();
}

void SketchPattern::use(const QString &tool, const SketchSelected &selected) {
    if (!m_tool.isEmpty() && m_tool == tool) {
        end();
        return;
    }
    end();
    if (!m_sketch || !has(tool))
        return;
    m_tool = tool;
    m_chosen = selected.shapes;
    m_viewport.modes().set(ViewMode::Select);
    m_viewport.setFocus();
    emit changed();
    if (!m_chosen.isEmpty())
        create();
}

/** Switches off what is on; false when nothing was. */
bool SketchPattern::end() {
    if (m_tool.isEmpty())
        return false;
    m_tool.clear();
    m_chosen.clear();
    m_pattern.clear();
    m_with = {};
    m_lit.reset();
    m_pressed.reset();
    m_viewport.update();
    emit changed();
    return true;
}

bool SketchPattern::escape() {
    if (!hasBegun())
        return end();
    m_chosen.clear();
    m_viewport.update();
    emit changed();
    return true;
}

bool SketchPattern::enter() {
    if (m_tool != TOOL)
        return false;
    if (m_chosen.isEmpty())
        emit said(tr("Click the shapes to repeat first"));
    else
        create();
    return true;
}

QString SketchPattern::hint() const {
    if (m_tool == CENTRE)
        return tr("Click the point that the copies go around: an end, a corner or the centre of a circle · Esc keeps the one it has");
    if (isPicking())
        return tr("Click the line whose direction the copies follow · Esc keeps the direction it has");
    return m_chosen.isEmpty() ? tr("Click the shapes to repeat, then press Enter")
                              : tr("%n shapes to repeat · Click adds or removes one · Enter makes the copies", nullptr, int(m_chosen.size()));
}

bool SketchPattern::send(const QString &command, QJsonObject args, const QString &group) {
    if (!m_sketch)
        return false;
    args.insert(u"feature"_s, m_sketch->id);
    return m_project.execute(commandText(command, args, group));
}

/** Three in a row with room between them, which the panel then changes; the originals are selected, so that it opens. */
void SketchPattern::create() {
    const auto originals = m_chosen;
    if (!send(u"add_sketch_pattern"_s, {{u"entities"_s, QJsonArray::fromStringList(originals)}}, newId())) {
        emit said(m_project.problem());
        return;
    }
    end();
    m_picks.selectAll(originals);
    emit said(tr("3 in a row · Set the count, the spacing or a circle under Properties"));
}

QJsonObject SketchPattern::patternOf(const QStringList &shapes) const {
    if (!m_sketch || shapes.isEmpty())
        return {};
    for (const auto &value : m_sketch->patterns)
        if (std::all_of(shapes.begin(), shapes.end(), [&](const QString &id) { return holds(value["originals"_L1], id) || holds(value["copies"_L1], id); }))
            return value.toObject();
    return {};
}

QString SketchPattern::change(const QString &pattern, QJsonObject args) {
    args.insert(u"pattern"_s, pattern);
    return send(u"change_sketch_pattern"_s, args, newId()) ? QString() : m_project.problem();
}

void SketchPattern::pick(QLatin1StringView what, const QString &pattern, const QJsonObject &with) {
    if (!m_sketch)
        return;
    m_tool = what;
    m_pattern = pattern;
    m_with = with;
    m_viewport.modes().set(ViewMode::Select);
    m_viewport.setFocus();
    emit changed();
}

void SketchPattern::breakAll(const QString &pattern) {
    if (!send(u"break_pattern_link"_s, {{u"pattern"_s, pattern}}, newId()))
        emit said(m_project.problem());
}

void SketchPattern::remove(const QString &pattern) {
    if (!send(u"delete_sketch_pattern"_s, {{u"pattern"_s, pattern}}, newId()))
        emit said(m_project.problem());
}

/** Every copy that something is selected of, all in one step of undo. */
void SketchPattern::breakSelected() {
    if (!m_sketch)
        return;
    const auto group = newId();
    QStringList selected;
    for (const auto &item : m_picks.items())
        selected << item.entity;
    for (const auto &id : std::as_const(selected))
        if (!patternIdOf(entityOf(m_sketch->entities, id)).isEmpty() && !send(u"break_pattern_link"_s, {{u"entity"_s, id}}, group)) { // the first of a place takes the others along
            emit said(m_project.problem());
            return;
        }
}

void SketchPattern::addTo(QMenu &menu) {
    if (!m_sketch)
        return;
    QStringList patterns;
    QStringList places;
    for (const auto &item : m_picks.items()) {
        const auto entity = entityOf(m_sketch->entities, item.entity);
        const auto pattern = patternIdOf(entity);
        if (pattern.isEmpty())
            continue;
        const auto at = entity["pattern"_L1]["place"_L1].toArray();
        const auto place = u"%1 %2 %3"_s.arg(pattern).arg(at[0].toInt()).arg(at[1].toInt());
        if (!patterns.contains(pattern))
            patterns << pattern;
        if (!places.contains(place))
            places << place;
    }
    if (patterns.isEmpty())
        return;
    menu.addSeparator();
    const auto name = places.size() == 1 ? tr("Break link to the pattern") : tr("Break %n links to the pattern", nullptr, int(places.size()));
    menu.addAction(name, this, &SketchPattern::breakSelected)->setObjectName(u"breakPatternLink"_s);
    if (patterns.size() == 1)
        menu.addAction(tr("Select the originals"), this, [this, pattern = patterns.first()] {
            if (!m_sketch)
                return;
            for (const auto &value : std::as_const(m_sketch->patterns))
                if (value["id"_L1].toString() == pattern)
                    return m_picks.selectAll(value["originals"_L1].toVariant().toStringList());
        })->setObjectName(u"selectOriginals"_s);
}

void SketchPattern::hover(const std::optional<QPointF> &at) {
    if (m_tool.isEmpty() || !isShown())
        return;
    const auto now = at ? m_picks.itemAt(*at) : std::nullopt;
    if (now == m_lit)
        return;
    m_lit = now;
    m_viewport.update();
}

bool SketchPattern::press(const QMouseEvent &event, bool) {
    const auto at = event.position();
    if (m_tool.isEmpty() || !isShown() || event.button() != Qt::LeftButton || event.modifiers().testFlag(Qt::AltModifier) || m_viewport.modes().isOn() ||
        m_viewport.isOnCorner(at))
        return false;
    m_viewport.setFocus();
    m_pressed = at;
    return true;
}

bool SketchPattern::release(const QMouseEvent &event) {
    const auto pressed = std::exchange(m_pressed, {});
    if (!pressed || !m_sketch || QLineF(*pressed, event.position()).length() >= QApplication::startDragDistance())
        return true;
    if (const auto item = m_picks.itemAt(event.position()))
        take(*item);
    else
        emit said(hint());
    return true;
}

void SketchPattern::take(const SketchItem &item) {
    if (m_tool == TOOL) {
        if (!m_chosen.removeOne(item.entity))
            m_chosen << item.entity;
        m_viewport.update();
        emit changed();
        return;
    }
    auto args = m_with;
    if (m_tool == CENTRE) {
        const bool isPoint = !item.at.isEmpty() || entityOf(m_sketch->entities, item.entity)["kind"_L1].toString() == "point"_L1;
        if (!isPoint) {
            emit said(hint());
            return;
        }
        QJsonObject centre{{u"entity"_s, item.entity}};
        if (!item.at.isEmpty())
            centre.insert(u"at"_s, item.at);
        args.insert(u"centre"_s, centre);
    } else {
        args.insert(m_tool == FIRST_LINE ? u"line"_s : u"line2"_s, item.entity);
    }
    if (const auto why = change(m_pattern, args); why.isEmpty())
        end();
    else
        emit said(why); // and waits for another click
}

void SketchPattern::draw(render::View &view, const ViewColours &colours) {
    if (!m_sketch || !isShown())
        return;
    const SketchSight sight(m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place);
    if (!m_tool.isEmpty()) {
        render::Drawing chosen(m_sketch->place), lit(m_sketch->place);
        const auto add = [&](render::Drawing &drawing, const QString &id, const QString &at) {
            const auto entity = entityOf(m_sketch->entities, id);
            const bool isPoint = !at.isEmpty() || entity["kind"_L1].toString() == "point"_L1;
            if (const auto place = isPoint ? placeOf(m_sketch->entities, id, at) : std::nullopt) {
                const double radius = 5 * sight.pixel(*place);
                drawing.arc(*place, {radius, 0}, radius, 0, 2 * std::numbers::pi);
            } else {
                drawing.line(outlineOf(entity));
            }
        };
        for (const auto &id : std::as_const(m_chosen))
            add(chosen, id, {});
        if (m_lit)
            add(lit, m_lit->entity, m_tool == CENTRE ? m_lit->at : QString());
        if (auto body = chosen.body())
            view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour(colours.accent), .width = 3.5, .over = true});
        if (auto body = lit.body())
            view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour(colours.hoverEdge), .width = 3.5, .over = true});
    }
    std::vector<SketchSign> signs; // C7
    for (const auto &value : std::as_const(m_sketch->patterns)) {
        const auto fields = value["fields"_L1].toObject();
        const bool isWrong = std::any_of(fields.begin(), fields.end(), [](const QJsonValue &one) { return !one["problem"_L1].toString().isEmpty(); });
        signs.push_back({.rule = {}, .at = sight.seen(readPoint(value["at"_L1])), .text = value["label"_L1].toString(), .tone = isWrong ? SketchSign::Tone::wrong : SketchSign::Tone::plain});
    }
    placeSigns(view, signs, std::vector<bool>(signs.size(), false), m_viewport.devicePixelRatio());
}
