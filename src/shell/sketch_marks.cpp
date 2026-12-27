#include "sketch_marks.h"

#include "drawing.h"
#include "interface_scale.h"
#include "mark_room.h"
#include "sketch_geometry.h"
#include "theme.h"
#include "view_modes.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QRegularExpression>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

using render::Vec2;

namespace {

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

Vec2 between(const Vec2 &a, const Vec2 &b) { return (a + b) * 0.5; }

/** Halfway along a shape. */
Vec2 middleOf(const QJsonObject &entity) {
    if (entity.contains(QLatin1String("position")))
        return readPoint(entity[QLatin1String("position")]);
    const auto line = outlineOf(entity);
    if (line.empty())
        return {};
    return line.size() == 2 ? between(line[0], line[1]) : line[line.size() / 2];
}

/** Where two shapes touch or are nearest to each other. */
Vec2 meetingOf(const QJsonObject &a, const QJsonObject &b) {
    auto points = outlineOf(a), other = outlineOf(b);
    if (points.size() < other.size())
        std::swap(points, other);
    if (points.empty() || other.empty())
        return middleOf(b);
    return *std::min_element(points.begin(), points.end(), [&](const Vec2 &p, const Vec2 &q) { return distanceTo(other, p) < distanceTo(other, q); });
}

constexpr double TIED = 4;         ///< How wide the shapes that the rule under the pointer ties are drawn, in units of the desktop at 100 %,
constexpr double TIED_HALO = 12;   ///< the halo under them,
constexpr double TIED_POINT = 9;   ///< across the dots at the points that it ties,
constexpr double TIED_RING = 1.5;  ///< and the ring around each dot, in the colour of the background (R-SKT-050 C1, C2).

/** The points that a rule ties: those it names, and the ends of the shapes that it ties as a whole (R-SKT-050 C2). */
std::vector<Vec2> pointsOf(const SketchRow &row, const QJsonArray &entities) {
    std::vector<Vec2> all;
    for (const auto &item : row.items) {
        if (!item.at.isEmpty()) {
            if (const auto at = placeOf(entities, item.entity, item.at))
                all.push_back(*at);
            continue;
        }
        for (const auto &spot : spotsOf(entityOf(entities, item.entity)))
            if (spot.at != QLatin1String("center"))
                all.push_back(spot.place);
    }
    return all;
}

} // namespace

QString withoutUnit(const QString &size) {
    static const QRegularExpression unit(QStringLiteral(" [a-z]+(?=\\)?$)"));
    return QString(size).remove(unit);
}

QString sizeText(const SketchRow &row, const QString &now) {
    constexpr qsizetype MOST = 28; // letters of a formula; resting on it shows all
    if (!row.driving || row.formula.isEmpty() || isNumber(row.formula))
        return now; // in brackets already when it is only measured
    const auto formula = row.formula.size() > MOST ? row.formula.first(MOST - 1).trimmed() + QChar(0x2026) : row.formula;
    return formula + QStringLiteral(" = ") + row.size;
}

SketchMarks::SketchMarks(SketchRules &rules, Viewport &viewport, QObject *parent) : QObject(parent), m_rules(rules), m_viewport(viewport) {
    viewport.addLayer(*this, Rank::SketchMarks);
}

void SketchMarks::setSketch(const std::optional<SketchState> &sketch) {
    if (!sketch || !m_sketch || sketch->id != m_sketch->id)
        m_room.clear(); // what was out in another sketch says nothing here
    m_sketch = sketch;
    if (!m_sketch && std::exchange(m_hidden, 0) != m_told)
        emit hiddenChanged(m_told = 0);
}

void SketchMarks::setActive(bool active) {
    if (std::exchange(m_active, active) == active)
        return;
    m_pressed.clear();
    m_hovered.clear();
    m_rules.light({});
}

void SketchMarks::setFilter(MarkFilter filter) {
    if (std::exchange(m_filter, filter) != filter)
        m_viewport.update();
}

void SketchMarks::setStyle(DimensionStyle style) {
    if (std::exchange(m_style, style) != style)
        m_viewport.update();
}

QStringList SketchMarks::labels(DimensionStyle style) {
    const auto style0 = std::exchange(m_style, style);
    const auto filter = std::exchange(m_filter, MarkFilter::All);
    layOut();
    QStringList out;
    for (const auto &mark : std::as_const(m_marks))
        if (mark.isSize || mark.sign.rule == QLatin1String("group"))
            out << mark.sign.text;
        else if (mark.sign.rule == QLatin1String("equal"))
            out << QStringLiteral("= ") + mark.sign.text;
    m_style = style0;
    m_filter = filter;
    layOut();
    return out;
}

void SketchMarks::findGroups() {
    m_groups.clear();
    const auto &rows = m_rules.rows();
    const auto isRound = [](const SketchRow &row) {
        return row.driving && row.items.size() == 1 && (row.type == QLatin1String("radius") || row.type == QLatin1String("diameter"));
    };
    for (const auto &set : rows) {
        if (set.type == QLatin1String("corners") && !set.letter.isEmpty() && !set.items.isEmpty()) { // its size is its first rule
            QStringList arcs;
            for (const auto &item : set.items)
                if (!arcs.contains(item.entity) && entityOf(m_sketch->entities, item.entity)[QLatin1String("kind")].toString() == QLatin1String("arc"))
                    arcs << item.entity;
            const auto &member = set.items[0].entity;
            arcs.removeAll(member);
            if (!arcs.isEmpty())
                m_groups.push_back({.size = set.id(), .equal = set.id(), .member = member, .letter = set.letter, .count = int(arcs.size()) + 1, .others = arcs});
            continue;
        }
        if (set.type != QLatin1String("equal") || set.letter.isEmpty())
            continue;
        const auto size = std::find_if(rows.begin(), rows.end(), [&](const SketchRow &row) {
            return isRound(row) && std::any_of(set.items.begin(), set.items.end(), [&](const SketchItem &item) { return item.entity == row.items[0].entity; });
        });
        if (size != rows.end())
            m_groups.push_back({.size = size->id(), .equal = set.id(), .member = size->items[0].entity, .letter = set.letter, .count = int(set.items.size())});
    }
}

const SketchMarks::Group *SketchMarks::groupOf(const QString &row) const {
    const auto found = std::find_if(m_groups.begin(), m_groups.end(), [&](const Group &group) { return group.size == row || group.equal == row; });
    return found == m_groups.end() ? nullptr : &*found;
}

std::vector<Vec2> SketchMarks::placesOf(const SketchRow &row) const {
    const auto &items = row.items;
    if (items.isEmpty())
        return {Vec2{}}; // the whole sketch
    const auto shape = [&](const SketchItem &item) { return entityOf(m_sketch->entities, item.entity); };
    const auto placeOfItem = [&](const SketchItem &item) {
        const auto point = item.at.isEmpty() ? std::nullopt : placeOf(m_sketch->entities, item.entity, item.at);
        return point ? *point : middleOf(shape(item));
    };
    if (row.type == QLatin1String("equal")) { // which says with its letter what belongs together
        std::vector<Vec2> all;
        for (const auto &item : items)
            all.push_back(placeOfItem(item));
        return all;
    }
    if (items.size() == 1)
        return {placeOfItem(items[0])};
    if (row.type == QLatin1String("tangent"))
        return {meetingOf(shape(items[0]), shape(items[1]))};
    if (row.type == QLatin1String("turning_diameter")) // at the outline, not halfway to the centre line
        return {placeOfItem(items[0])};
    if (row.isDimension() && items.size() == 2 && !(items[0].at.isEmpty() && items[1].at.isEmpty()))
        return {between(placeOfItem(items[0]), placeOfItem(items[1]))};
    if (row.type == QLatin1String("concentric"))
        return {placeOf(m_sketch->entities, items[1].entity, QStringLiteral("center")).value_or(placeOfItem(items[1]))};
    for (const auto &item : items)
        if (!item.at.isEmpty()) // such as the point that is on a curve
            return {placeOfItem(item)};
    for (const auto &item : items)
        if (shape(item).contains(QLatin1String("position")))
            return {placeOfItem(item)};
    return {placeOfItem(items[1])};
}

void SketchMarks::draw(render::View &view, const ViewColours &colours) {
    layOut(view);
    if (m_hidden != m_told)
        emit hiddenChanged(m_told = m_hidden);
    if (!m_sketch)
        return;
    const auto *hovered = m_rules.hovered();
    const auto ties = [&](const QString &entity) {
        return hovered && std::any_of(hovered->items.begin(), hovered->items.end(), [&](const SketchItem &item) { return item.entity == entity; });
    };
    render::Drawing lit(m_sketch->place), tied(m_sketch->place), points(m_sketch->place);
    for (const auto &value : std::as_const(m_sketch->entities)) {
        const auto entity = value.toObject();
        const auto id = entity[QLatin1String("id")].toString();
        if (m_rules.isLit(id))
            (ties(id) ? tied : lit).line(outlineOf(entity));
    }
    if (hovered)
        for (const auto &point : pointsOf(*hovered, m_sketch->entities))
            points.line({point, point}); // which is round, and as large as the line is wide
    drawSizes(view, colours);
    const auto hover = colour(colours.hoverEdge);
    const auto add = [&](const render::Drawing &drawing, const std::vector<std::pair<render::Colour, double>> &pens) {
        if (drawing.empty())
            return;
        const auto body = drawing.body();
        for (const auto &[line, width] : pens)
            view.layers.push_back({.body = body, .fill = {}, .line = line, .width = width, .over = true});
    };
    add(lit, {{hover, 3.5}}); // what a chosen rule ties (R-SKT-017 C4)
    auto halo = hover;
    halo.alpha *= DIMMED;
    // What the rule under the pointer ties stands out from the rest (R-SKT-050 C1, C2).
    add(tied, {{halo, TIED_HALO}, {hover, TIED}});
    add(points, {{colour(colours.background), TIED_POINT + 2 * TIED_RING}, {hover, TIED_POINT}});
}

void SketchMarks::layOut() {
    render::View view;
    layOut(view);
}

void SketchMarks::layOut(render::View &view) {
    m_laidOut = laidOutNow();
    m_marks.clear();
    m_sizes.clear();
    m_gone.clear();
    m_hidden = 0;
    if (!m_sketch)
        return;
    const auto sight = this->sight();
    m_room.begin();
    findGroups();
    addSizes(sight);
    std::vector<Vec2> warned;
    const auto warn = [&](const Vec2 &at, const QString &rule) {
        if (std::any_of(warned.begin(), warned.end(), [&](const Vec2 &other) { return std::hypot(at.x - other.x, at.y - other.y) < 1e-6; }))
            return;
        warned.push_back(at);
        m_marks.push_back({rule, {QStringLiteral("warning"), sight.seen(at), {}, SketchSign::Tone::wrong}, {}});
    };
    const auto showCorners = [&](const SketchRow &row) { // a size on one corner, and the others equal to it (R-SKT-035 C8)
        const auto *group = groupOf(row.id());
        if (!group || !isShown(row) || m_style == DimensionStyle::Standard)
            return; // a drawing writes "4X R12" in the size
        const auto tone = toneOf(row);
        const auto centre = placeOf(m_sketch->entities, group->member, QStringLiteral("center"));
        if (centre)
            m_marks.push_back({.rule = row.id(), .sign = {.rule = QStringLiteral("group"), .at = sight.seen(*centre), .text = group->letter, .tone = tone, .centred = true}, .box = {}});
        for (const auto &arc : group->others)
            m_marks.push_back({.rule = row.id(), .sign = {.rule = QStringLiteral("equal"), .at = sight.seen(middleOf(entityOf(m_sketch->entities, arc))), .text = group->letter, .tone = tone}, .box = {}});
    };
    const auto show = [&](const SketchRow &row) {
        if (row.type == QLatin1String("corners"))
            return showCorners(row);
        const bool hasLines = std::any_of(m_marks.begin(), m_marks.end(), [&](const Mark &mark) { return mark.isSize && mark.rule == row.id(); });
        const auto *group = row.isDimension() ? nullptr : groupOf(row.id());
        const auto *size = group ? m_rules.row(group->size) : nullptr;
        const bool isTagged = size && isShown(*size); // the tags of a group are part of its size (R-SKT-033 C1)
        if (hasLines || m_gone.contains(row.id()) || !(isShown(row) || isTagged))
            return;
        const auto tone = toneOf(row);
        const bool isWrong = tone == SketchSign::Tone::wrong;
        if (group && m_style == DimensionStyle::Standard && !isWrong)
            return; // a drawing counts the members in the size instead (C2)
        const auto places = placesOf(row);
        for (qsizetype i = 0; i < qsizetype(places.size()); ++i) {
            const auto &at = places[std::size_t(i)];
            if (isWrong)
                warn(at, row.id());
            if (group && row.items.value(i).entity == group->member) { // its letter at the centre of the arc that is measured
                const auto centre = placeOf(m_sketch->entities, group->member, QStringLiteral("center")).value_or(at);
                m_marks.push_back({.rule = row.id(), .sign = {.rule = QStringLiteral("group"), .at = sight.seen(centre), .text = group->letter, .tone = tone, .centred = true}, .box = {}});
                continue;
            }
            m_marks.push_back({row.id(), {row.isDimension() ? QString() : row.type, sight.seen(at), row.isDimension() ? sizeText(row, row.size) : row.letter, tone, !row.names.isEmpty()}, {}});
        }
    };
    const auto &question = m_rules.question();
    for (const auto &row : m_rules.rows())
        if (!question || row.id() != question->changes)
            show(row);
    if (question) // the new rule, or the dimension with its new size
        show(question->added);
    QStringList labelled;
    for (const auto &value : std::as_const(m_sketch->entities)) {
        const auto entity = value.toObject();
        const auto state = m_rules.stateOf(entity[QLatin1String("id")].toString());
        if (const auto overlay = overlayOf(entity); !overlay.isEmpty()) { // one label for each sketch that is shown
            if (!labelled.contains(overlay)) {
                labelled << overlay;
                m_marks.push_back({.rule = {},
                                   .sign = {.rule = QStringLiteral("reference"), .at = sight.seen(middleOf(entity)), .text = tr("REF")},
                                   .box = {},
                                   .isSize = false,
                                   .shape = entity[QLatin1String("id")].toString()});
            }
        } else if (state == ShapeState::Conflict)
            warn(middleOf(entity), {});
        else if (isLinked(state))
            m_marks.push_back({.rule = {},
                               .sign = {state == ShapeState::Lost ? QStringLiteral("broken link") : QStringLiteral("link"), sight.seen(middleOf(entity))},
                               .box = {},
                               .isSize = false,
                               .shape = entity[QLatin1String("id")].toString()});
    }
    giveWay(view, sight);
    m_room.end();
}

void SketchMarks::giveWay(render::View &view, const SketchSight &sight) {
    const auto &question = m_rules.question();
    const bool isDimmed = m_rules.hovered();
    QHash<QString, bool> isOut; // by the rule, or by the shape of a link (R-SKT-046 C1, C3)
    std::vector<Mark> marks;
    std::vector<SketchSign> signs;
    std::vector<bool> mayGiveWay;
    for (auto &mark : m_marks) {
        const bool isLink = mark.rule.isEmpty() && mark.sign.rule == QLatin1String("link");
        const auto *row = mark.rule.isEmpty() ? nullptr : question && mark.rule == question->added.id() ? &question->added : m_rules.row(mark.rule);
        bool gives = !mark.isSize && mark.sign.tone == SketchSign::Tone::plain && (isLink || row) && mark.sign.rule != QLatin1String("warning");
        if (gives) {
            const auto key = isLink ? QStringLiteral("l:") + mark.shape : QStringLiteral("g:") + mark.rule;
            if (!isOut.contains(key)) {
                const double length = isLink ? curveOnScreen(entityOf(m_sketch->entities, mark.shape), sight) : shortestCurve(*row, m_sketch->entities, sight);
                isOut[key] = m_room.isOut(key, length, scaled(markRoom::GLYPH_GOES), scaled(markRoom::GLYPH_COMES));
            }
            gives = isLink ? !(m_isHeld && m_isHeld(mark.shape)) : !isKept(*row);
            if (gives && isOut[key]) {
                ++m_hidden;
                continue;
            }
        }
        mark.sign.faded = isDimmed && mark.sign.tone == SketchSign::Tone::plain; // the rule under the pointer stands out (R-SKT-050 C3)
        signs.push_back(mark.sign);
        mayGiveWay.push_back(gives);
        marks.push_back(std::move(mark));
    }
    const auto boxes = placeSigns(view, signs, mayGiveWay, m_viewport.devicePixelRatio());
    m_marks.clear();
    for (std::size_t i = 0; i < boxes.size(); ++i) {
        if (boxes[i].isNull()) { // no room near its geometry (C4)
            ++m_hidden;
            continue;
        }
        marks[i].box = boxes[i];
        m_marks.push_back(std::move(marks[i]));
    }
}

bool SketchMarks::isKept(const SketchRow &row) const {
    if (toneOf(row) != SketchSign::Tone::plain || m_dragged == row.id())
        return true;
    return m_isHeld && std::any_of(row.items.begin(), row.items.end(), [&](const SketchItem &item) { return m_isHeld(item.entity); });
}

SketchSign::Tone SketchMarks::toneOf(const SketchRow &row) const {
    const auto *group = groupOf(row.id());
    const auto isLit = [&](const QString &id) { return !id.isEmpty() && (id == m_rules.lit() || m_rules.isChosen(id)); };
    const bool withGroup = group && isLit(group->size == row.id() ? group->equal : group->size); // the size and its tags light together (C8)
    return m_rules.isWrong(row)            ? SketchSign::Tone::wrong
           : isLit(row.id()) || withGroup ? SketchSign::Tone::lit
                                          : SketchSign::Tone::plain;
}

/** Whether the filter wants it. What is wrong always shows. */
bool SketchMarks::isShown(const SketchRow &row) const {
    const bool isWanted = m_filter == MarkFilter::All || (m_filter == MarkFilter::Dimensions && row.isDimension());
    return m_rules.isWrong(row) || (isWanted && !row.hidden);
}

/** Adds the labels of all dimensions: first those that have a place, then the others, the shortest one nearest to the shapes. */
void SketchMarks::addSizes(const SketchSight &sight) {
    struct One {
        const SketchRow *row;
        DimensionShape shape;
        double length;
    };
    std::vector<One> all;
    const auto &question = m_rules.question();
    const auto use = [&](const SketchRow *row, DimensionShape shape) {
        if (!row || !isShown(*row))
            return;
        if (!m_dragged.isEmpty() && shape.rule == m_dragged)
            shape.at = m_place;
        const bool isAsked = question && row == &question->added;
        if (!isAsked && !row->id().isEmpty() &&
            m_room.isOut(QStringLiteral("s:") + row->id(), measuredOnScreen(shape, sight), scaled(markRoom::SIZE_GOES), scaled(markRoom::SIZE_COMES)) &&
            !isKept(*row)) { // too short on screen to read its label beside it (R-SKT-046 C2)
            ++m_hidden;
            m_gone.insert(row->id());
            return;
        }
        const double length = shape.at ? -1 : shape.form == DimensionShape::Form::Straight ? std::abs(dot(shape.to - shape.from, shape.way)) : 0;
        all.push_back({row, std::move(shape), length});
    };
    for (const auto &drawn : std::as_const(m_sketch->dimensions)) {
        auto shape = readDimension(drawn);
        const bool isAsked = question && shape.rule == question->changes;
        if (isAsked)
            shape.text = withoutUnit(question->added.size);
        const auto *row = isAsked ? &question->added : m_rules.row(shape.rule); // not in the call: Windows moves the shape first
        use(row, std::move(shape));
    }
    if (question && !question->drawn.isEmpty()) {
        auto shape = readDimension(question->drawn);
        shape.text = withoutUnit(question->added.size);
        use(&question->added, std::move(shape));
    }
    if (all.empty())
        return;
    std::stable_sort(all.begin(), all.end(), [](const One &a, const One &b) { return a.length < b.length; });
    DimensionRoom room(m_sketch->entities, sight);
    for (const auto &one : all)
        addSize(*one.row, one.shape, sight, room);
}

void SketchMarks::addSize(const SketchRow &row, const DimensionShape &shape, const SketchSight &sight, DimensionRoom &room) {
    const auto tone = toneOf(row);
    const auto *group = groupOf(row.id());
    const auto count = group && group->size == row.id() && group->count > 1 ? QStringLiteral("%1X ").arg(group->count) : QString();
    const SketchSign guided{.rule = {}, .at = {}, .text = sizeText(row, shape.text), .tone = tone, .named = !row.names.isEmpty(), .measured = !row.driving, .centred = true};
    const SketchSign standard{.rule = {}, .at = {}, .text = count + shape.text, .tone = tone, .named = false, .measured = !row.driving, .centred = true, .drafted = true};
    // Placed by the larger of the two, so that a switch moves nothing (R-SKT-033 C3).
    const double pixels = m_viewport.devicePixelRatio();
    const auto one = sizeOf(guided, pixels), other = sizeOf(standard, pixels);
    const QSizeF size(std::max(one.width(), other.width()), std::max(one.height(), other.height()));
    const auto at = labelPlace(shape, size, sight, room);
    auto sign = m_style == DimensionStyle::Standard ? standard : guided;
    sign.at = sight.seen(at);
    m_sizes.push_back({.shape = shape, .at = at, .line = at - besideLine(shape, at, size, sight), .tone = tone});
    const bool isWrong = sign.tone == SketchSign::Tone::wrong;
    m_marks.push_back({.rule = row.id(), .sign = std::move(sign), .box = {}, .isSize = true});
    if (isWrong) { // with a triangle right beside it
        const auto side = scaled(18.0);
        const SketchSign triangle{.rule = QStringLiteral("warning"), .at = sight.seen(at) + QPointF(size.width() / 2 + scaled(2.0) + side / 2, 0), .tone = SketchSign::Tone::wrong, .centred = true};
        m_marks.push_back({.rule = row.id(), .sign = triangle, .box = {}});
    }
}

/** Adds the lines and arrows of the dimensions, in the colour of their labels when they are not just there. */
void SketchMarks::drawSizes(render::View &view, const ViewColours &colours) const {
    const auto sight = this->sight();
    for (const auto tone : {SketchSign::Tone::plain, SketchSign::Tone::lit, SketchSign::Tone::wrong}) {
        render::Drawing lines(m_sketch->place);
        for (const auto &size : m_sizes)
            if (size.tone == tone)
                drawDimension(lines, size.shape, size.line, sight);
        auto quiet = colours.sketchDefined;
        quiet.setAlphaF(m_rules.hovered() ? 0.7F * DIMMED : 0.7F);
        const auto ink = colour(tone == SketchSign::Tone::plain ? quiet : tone == SketchSign::Tone::lit ? colours.accent : colours.sketchConflict);
        if (auto body = lines.empty() ? nullptr : lines.body())
            view.layers.push_back({.body = std::move(body), .fill = ink, .line = ink, .width = 1, .over = true});
    }
}

void SketchMarks::drag(const QString &rule, const Vec2 &at) {
    m_dragged = rule;
    m_place = at;
    m_viewport.update();
}

SketchSight SketchMarks::sight() const {
    return {m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place};
}

SketchMarks::LaidOut SketchMarks::laidOutNow() const {
    return {.camera = m_viewport.camera(), .size = m_viewport.size(), .scale = interfaceScale(), .pixels = m_viewport.devicePixelRatio()};
}

void SketchMarks::keepUp() {
    if (m_sketch && m_laidOut != laidOutNow())
        layOut();
}

const SketchMarks::Mark *SketchMarks::find(const QPointF &at) {
    keepUp();
    const auto found = std::find_if(m_marks.begin(), m_marks.end(), [&](const Mark &mark) { return !mark.rule.isEmpty() && mark.box.contains(at); });
    return found == m_marks.end() ? nullptr : &*found;
}

void SketchMarks::hover(const std::optional<QPointF> &at) {
    if (!m_active)
        return;
    const auto *mark = at ? find(*at) : nullptr;
    const auto rule = mark ? mark->rule : QString();
    const auto was = std::exchange(m_hovered, rule);
    if (!rule.isEmpty())
        m_rules.light(rule);
    else if (!was.isEmpty() && m_rules.lit() == was) // what another lit stays, such as the size that the Dimension tool would change
        m_rules.light({});
}

bool SketchMarks::press(const QMouseEvent &event, bool) {
    const auto at = event.position();
    if (!m_active || event.button() != Qt::LeftButton || event.modifiers().testFlag(Qt::AltModifier) || m_viewport.modes().isOn() ||
        m_viewport.isOnCorner(at))
        return false;
    const auto *mark = find(at);
    if (!mark)
        return false;
    m_viewport.setFocus();
    m_pressed = mark->rule;
    return true;
}

bool SketchMarks::release(const QMouseEvent &event) {
    const auto rule = std::exchange(m_pressed, {});
    if (const auto *mark = find(event.position()); mark && !rule.isEmpty() && mark->rule == rule)
        emit clicked(rule, event.modifiers().testFlag(Qt::ShiftModifier));
    return true;
}

bool SketchMarks::key(QKeyEvent &event) {
    if (!m_active || event.type() == QEvent::KeyRelease || (event.key() != Qt::Key_Delete && event.key() != Qt::Key_Backspace) ||
        event.modifiers() & ~Qt::KeypadModifier)
        return false;
    const auto rows = m_rules.allChosen();
    if (rows.isEmpty())
        return false;
    event.accept(); // instead of a shortcut for the model
    if (event.type() == QEvent::KeyPress && !event.isAutoRepeat())
        m_rules.remove(rows);
    return true;
}
