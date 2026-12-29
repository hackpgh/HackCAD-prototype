#include "sketch_picks.h"

#include "interface_scale.h"
#include "region_pick.h"
#include "scene.h"
#include "sketch_command.h"
#include "theme.h"
#include "view_modes.h"

#include <QApplication>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineF>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPolygonF>
#include <QRectF>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

using render::Vec2;

namespace {

constexpr double DOT = 4.5; ///< The circle around a point that is lit, likewise.

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

} // namespace

SketchPicks::SketchPicks(Project &project, SketchPace &pace, Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_pace(pace), m_viewport(viewport) {
    viewport.addLayer(*this, Rank::SketchPicks);
}

void SketchPicks::setSketch(const std::optional<SketchState> &sketch) {
    m_sketch = sketch;
    m_region.reset();
    const auto isGone = [this](const QString &entity) { return !m_sketch || entityOf(m_sketch->entities, entity).isEmpty(); };
    if (m_lit && isGone(m_lit->entity))
        m_lit.reset();
    if (m_drag && isGone(m_drag->pick.entity)) {
        m_drag.reset();
        m_pace.release();
    }
    if (m_items.removeIf([&](const SketchItem &item) { return isGone(item.entity); }) > 0)
        emit changed();
}

void SketchPicks::setActive(bool active) {
    if (std::exchange(m_active, active) == active)
        return;
    m_lit.reset();
    m_region.reset();
    m_drag.reset();
    m_pace.release();
    m_viewport.update();
}

QSet<QString> SketchPicks::selected() const {
    QSet<QString> whole;
    for (const auto &item : m_items)
        if (item.at.isEmpty())
            whole << item.entity;
    return whole;
}

bool SketchPicks::selectAt(const QPointF &at) {
    const auto pick = m_active && m_sketch ? pickAt(at) : std::nullopt;
    if (pick && !m_items.contains(pick->item()))
        select(pick->item(), false);
    return pick.has_value();
}

std::optional<SketchItem> SketchPicks::itemAt(const QPointF &at) const {
    const auto pick = m_sketch ? pickAt(at) : std::nullopt;
    return pick ? std::optional(pick->item()) : std::nullopt;
}

void SketchPicks::selectAll(const QStringList &entities) {
    QList<SketchItem> items;
    for (const auto &entity : entities)
        items << SketchItem{entity, {}};
    if (std::exchange(m_items, items) == items)
        return;
    m_viewport.update();
    emit selectedAlone();
    emit changed();
}

bool SketchPicks::clear() {
    if (m_items.isEmpty())
        return false;
    m_items.clear();
    m_viewport.update();
    emit changed();
    return true;
}

bool SketchPicks::cancelDrag() {
    if (!m_drag)
        return false;
    const auto drag = *std::exchange(m_drag, {});
    if (drag.isStep) {
        m_project.undo();
        emit dropped();
    }
    m_pace.release(); // after the undo, which rebuilt the model
    return true;
}

SketchSight SketchPicks::sight() const {
    return {m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place};
}

/** The nearest point in reach, or else the nearest line or curve. */
std::optional<SketchPicks::Pick> SketchPicks::pickAt(const QPointF &at) const {
    const auto seen = sight();
    const double reach = scaled(REACH);
    std::optional<Pick> best;
    double nearest = reach;
    for (const auto &value : std::as_const(m_sketch->entities))
        for (const auto &spot : spotsOf(value.toObject()))
            if (const double away = QLineF(seen.seen(spot.place), at).length(); away < nearest) {
                nearest = away;
                best = Pick{spot.entity, spot};
            }
    const auto point = seen.under(at);
    if (best || !point)
        return best;
    nearest = reach * seen.pixel(*point);
    for (const auto &value : std::as_const(m_sketch->entities)) {
        const auto entity = value.toObject();
        if (const double away = distanceTo(outlineOf(entity), *point); away < nearest) {
            nearest = away;
            best = Pick{entity[QLatin1String("id")].toString(), {}};
        }
    }
    if (!best) // a text is one thing: any of its letters is a grip of it (R-SKT-042 C3)
        for (const auto &text : m_sketch->texts)
            if (const auto *letters = m_sketch->letters(text.line)) {
                const bool isIn = isInRegion(*letters, *point);
                for (auto outline : letters->outlines) {
                    outline.push_back(outline.front());
                    if (const double away = distanceTo(outline, *point); isIn || away < nearest) {
                        nearest = isIn ? 0 : away;
                        best = Pick{text.line, {}};
                    }
                }
            }
    return best;
}

void SketchPicks::hover(const std::optional<QPointF> &at) {
    const bool is = m_active && m_sketch && at && !(m_covers && m_covers(*at));
    const auto before = m_region;
    const bool wasLit = m_lit.has_value();
    m_lit = is ? pickAt(*at) : std::nullopt;
    m_region.reset();
    if (is && !m_lit)
        if (const auto point = sight().under(*at)) {
            const auto &regions = m_sketch->regions;
            const auto found = std::find_if(regions.begin(), regions.end(), [&](const SketchState::Region &region) { return isInRegion(region, *point); });
            if (found != regions.end())
                m_region = std::size_t(found - regions.begin());
        }
    if (wasLit || m_lit || before != m_region)
        m_viewport.update();
}

bool SketchPicks::move(const QMouseEvent &event) {
    if (!m_drag)
        return false;
    drag(event.position());
    return true;
}

bool SketchPicks::release(const QMouseEvent &event) {
    if (!m_drag)
        return false;
    m_pace.release(); // the model is rebuilt when the drag ends (R-HIST-016 C3)
    if (m_drag->isStep && isHeld()) {
        cancelDrag(); // nothing moved, so there is nothing to undo either
    } else if (const auto drag = *std::exchange(m_drag, {}); drag.group.isEmpty()) {
        select(drag.pick.item(), event.modifiers().testFlag(Qt::ShiftModifier));
    } else if (drag.isStep) {
        emit dropped();
    }
    hover(event.position());
    return true;
}

bool SketchPicks::click(const QPointF &) {
    if (!QGuiApplication::keyboardModifiers().testFlag(Qt::ShiftModifier))
        clear();
    return false;
}

bool SketchPicks::box(const render::Rectangle &area, bool crosses) {
    if (!m_active || !m_sketch)
        return false;
    const QRectF box({area.from.x, area.from.y}, QPointF{area.to.x, area.to.y});
    // What goes through a box, with both ends outside, crosses one of its diagonals.
    const QLineF diagonals[] = {{box.topLeft(), box.bottomRight()}, {box.bottomLeft(), box.topRight()}};
    const auto goesThrough = [&](const QPointF &from, const QPointF &to) {
        return std::any_of(std::begin(diagonals), std::end(diagonals),
                           [&](const QLineF &diagonal) { return diagonal.intersects(QLineF(from, to)) == QLineF::BoundedIntersection; });
    };
    const auto seen = sight();
    QStringList taken;
    for (const auto &value : std::as_const(m_sketch->entities)) {
        const auto entity = value.toObject();
        auto outline = outlineOf(entity);
        if (outline.empty()) // a point
            for (const auto &spot : spotsOf(entity))
                outline.push_back(spot.place);
        const auto id = entity[QLatin1String("id")].toString();
        if (const auto *letters = m_sketch->letters(id)) // what is seen of a text
            for (const auto &one : letters->outlines)
                outline.insert(outline.end(), one.begin(), one.end());
        QPolygonF line;
        for (const auto &point : outline)
            line << seen.seen(point);
        const auto isIn = [&](const QPointF &point) { return box.contains(point); };
        bool takes = !line.isEmpty() && std::all_of(line.begin(), line.end(), isIn);
        if (crosses && !takes)
            takes = std::any_of(line.begin(), line.end(), isIn) ||
                    std::adjacent_find(line.begin(), line.end(), goesThrough) != line.end();
        if (takes)
            taken << id;
    }
    if (taken.isEmpty())
        clear();
    else
        selectAll(taken);
    return true;
}

bool SketchPicks::press(const QMouseEvent &event, bool twice) {
    if (!m_active || !m_sketch)
        return false;
    const auto at = event.position();
    if (event.button() != Qt::LeftButton || event.modifiers().testFlag(Qt::AltModifier) || m_viewport.modes().isOn() || m_viewport.isOnCorner(at))
        return false;
    const auto pick = pickAt(at);
    if (!pick)
        return false;
    m_viewport.setFocus();
    const auto entity = entityOf(m_sketch->entities, pick->entity);
    const auto through = entity[QLatin1String("points")].toArray(); // of a spline
    if (twice && !through.isEmpty()) {
        addPoint(pick->entity, at);
        return true;
    }
    if (twice && m_sketch->text(pick->entity)) {
        emit textWanted(pick->entity);
        return true;
    }
    Drag drag{*pick, at, sight().under(at).value_or(Vec2{}), {}, {}, false};
    if (pick->spot) {
        drag.moved = {*pick->spot};
    } else if (!through.isEmpty()) { // a closed one names its first point twice
        for (const auto &id : through)
            if (const auto spots = spotsOf(entityOf(m_sketch->entities, id.toString()));
                !spots.empty() && std::none_of(drag.moved.begin(), drag.moved.end(), [&](const SketchSpot &one) { return one.entity == spots[0].entity; }))
                drag.moved.push_back(spots[0]);
    } else { // a line goes with both ends, and something round with its centre
        const auto spots = spotsOf(entity);
        std::copy_if(spots.begin(), spots.end(), std::back_inserter(drag.moved), [&](const SketchSpot &spot) {
            return spot.at == QLatin1String("center") || spots.back().at != QLatin1String("center");
        });
    }
    m_drag = std::move(drag);
    return true;
}

bool SketchPicks::hasSpline() const {
    const auto whole = selected();
    return m_sketch && std::any_of(m_sketch->entities.begin(), m_sketch->entities.end(), [&](const QJsonValue &value) {
        const auto points = value[QLatin1String("points")].toArray();
        return !points.isEmpty() && overlayOf(value.toObject()).isEmpty() && (whole.contains(value[QLatin1String("id")].toString()) ||
                                     std::any_of(points.begin(), points.end(), [&](const QJsonValue &id) { return whole.contains(id.toString()); }));
    });
}

bool SketchPicks::hasText() const {
    const auto whole = selected();
    return m_sketch && std::any_of(m_sketch->texts.begin(), m_sketch->texts.end(), [&](const SketchState::Text &text) { return whole.contains(text.line); });
}

void SketchPicks::addPoint(const QString &spline, const QPointF &at) {
    const auto point = sight().under(at);
    if (!point)
        return;
    const QJsonObject args{{QStringLiteral("feature"), m_sketch->id},
                           {QStringLiteral("tool"), QStringLiteral("add_point")},
                           {QStringLiteral("entities"), QJsonArray{spline}},
                           {QStringLiteral("points"), QJsonArray{writePoint(*point)}},
                           {QStringLiteral("reach"), scaled(REACH) * sight().pixel(*point)}};
    if (!m_project.execute(commandText(QStringLiteral("edit_sketch"), args, newId())))
        emit said(m_project.problem());
}

/** Takes the selected texts and points of splines away in one step, or none of them. */
void SketchPicks::removeSelected() {
    QSet<QString> all;
    for (const auto &value : std::as_const(m_sketch->entities))
        for (const auto &id : value[QLatin1String("points")].toArray())
            all << id.toString();
    QSet<QString> texts;
    for (const auto &text : m_sketch->texts)
        texts << text.line;
    all.unite(texts);
    const auto wanted = selected(); // which gets less with each of them
    if (wanted.size() != m_items.size() || !all.contains(wanted))
        return emit said(tr("Hold T and click what you want to remove"));
    const auto group = newId();
    bool isStep = false;
    for (const auto &id : wanted) {
        const bool isText = texts.contains(id);
        const auto args = isText ? QJsonObject{{QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("text"), id}}
                                 : QJsonObject{{QStringLiteral("feature"), m_sketch->id},
                                               {QStringLiteral("tool"), QStringLiteral("remove_point")},
                                               {QStringLiteral("entities"), QJsonArray{id}}};
        if (!m_project.execute(commandText(isText ? QStringLiteral("delete_sketch_text") : QStringLiteral("edit_sketch"), args, group))) {
            const auto why = m_project.problem();
            if (isStep)
                m_project.undo();
            return emit said(why);
        }
        isStep = true;
        if (!m_sketch)
            return;
    }
}

bool SketchPicks::key(QKeyEvent &event) {
    if (!m_active || !m_sketch || event.type() == QEvent::KeyRelease)
        return false;
    if ((event.key() != Qt::Key_Delete && event.key() != Qt::Key_Backspace) || event.modifiers() & ~Qt::KeypadModifier || m_items.isEmpty() || m_drag)
        return false;
    event.accept(); // instead of a shortcut for the model
    if (event.type() == QEvent::KeyPress && !event.isAutoRepeat())
        removeSelected();
    return true;
}

/** Moves what was pressed to the pointer, all in one step of undo. */
void SketchPicks::drag(const QPointF &at) {
    if (m_drag->group.isEmpty()) {
        if (QLineF(m_drag->pressed, at).length() < QApplication::startDragDistance())
            return;
        if (!overlayOf(entityOf(m_sketch->entities, m_drag->pick.entity)).isEmpty())
            return emit said(tr("A reference stays with the sketch that it shows. Right-click it to move the whole reference, or to copy it"));
        if (entityOf(m_sketch->entities, m_drag->pick.entity).contains(QLatin1String("source")))
            return emit said(tr("A projected shape follows its part and cannot be dragged. Right-click it to break the link"));
        if (entityOf(m_sketch->entities, m_drag->pick.entity).contains(QLatin1String("pattern")))
            return emit said(tr("A copy in a pattern follows its original. Drag the original, or right-click the copy to break its link"));
        m_drag->group = newId();
    }
    const auto to = sight().under(at);
    if (!to)
        return emit said(tr("The sketch is seen from the side. Turn the view to draw in it"));
    const auto moved = m_drag->moved;
    for (const auto &spot : moved) {
        if (!m_drag) // the sketch changed so that it is gone
            return;
        QJsonObject args{{QStringLiteral("feature"), m_sketch->id},
                         {QStringLiteral("entity"), spot.entity},
                         {QStringLiteral("to"), writePoint(spot.place + *to - m_drag->from)}};
        if (!spot.at.isEmpty())
            args.insert(QStringLiteral("at"), spot.at);
        const auto group = m_drag->group;
        if (!m_pace.move(commandText(QStringLiteral("drag_sketch"), args, group)))
            return emit said(tr("That move isn't possible with the rules you have"));
        if (m_drag)
            m_drag->isStep = true;
    }
    if (m_drag && QLineF(m_drag->pressed, at).length() >= QApplication::startDragDistance() && isHeld())
        emit said(tr("That move isn't possible with the rules you have"));
}

bool SketchPicks::isHeld() const {
    return std::all_of(m_drag->moved.begin(), m_drag->moved.end(), [this](const SketchSpot &was) {
        const auto spots = spotsOf(entityOf(m_sketch->entities, was.entity));
        return std::any_of(spots.begin(), spots.end(), [&](const SketchSpot &now) {
            return now.at == was.at && std::hypot(now.place.x - was.place.x, now.place.y - was.place.y) < 1e-6;
        });
    });
}

void SketchPicks::select(const SketchItem &item, bool add) {
    if (!add)
        m_items = {item};
    else if (m_items.removeAll(item) == 0)
        m_items << item;
    m_viewport.update();
    if (!add)
        emit selectedAlone();
    emit changed();
}

void SketchPicks::draw(render::View &view, const ViewColours &colours) {
    if (!m_sketch)
        return;
    const auto layer = [&](const render::Drawing &drawing, const QColor &line, double width) {
        if (auto body = drawing.body())
            view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour(line), .width = width, .over = true});
    };
    render::Drawing selected(m_sketch->place), lit(m_sketch->place);
    const auto circle = [&](render::Drawing &drawing, const Vec2 &at) {
        const double radius = scaled(DOT) * sight().pixel(at);
        drawing.arc(at, {radius, 0}, radius, 0, 2 * std::numbers::pi);
    };
    const auto add = [&](render::Drawing &drawing, const QJsonObject &entity) {
        if (entity[QLatin1String("kind")].toString() == QLatin1String("point"))
            circle(drawing, readPoint(entity[QLatin1String("position")]));
        else
            drawing.line(outlineOf(entity));
        if (const auto *letters = m_sketch->letters(entity[QLatin1String("id")].toString()))
            addOutlines(drawing, *letters);
    };
    const auto whole = this->selected();
    for (const auto &value : std::as_const(m_sketch->entities))
        if (const auto entity = value.toObject(); whole.contains(entity[QLatin1String("id")].toString()))
            add(selected, entity);
    for (const auto &item : std::as_const(m_items))
        if (!item.at.isEmpty())
            if (const auto place = placeOf(m_sketch->entities, item.entity, item.at))
                circle(selected, *place);
    if (m_lit && m_lit->spot)
        circle(lit, m_lit->spot->place);
    else if (m_lit)
        add(lit, entityOf(m_sketch->entities, m_lit->entity));
    layer(selected, colours.accent, 4);
    layer(lit, colours.hoverEdge, 3);
    if (m_lit)
        view.hovered.reset(); // what a click would take is lit, and nothing behind it
}
