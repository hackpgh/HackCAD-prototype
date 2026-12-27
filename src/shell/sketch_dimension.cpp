#include "sketch_dimension.h"

#include "drawing.h"
#include "interface_scale.h"
#include "project.h"
#include "sketch_geometry.h"
#include "sketch_glyphs.h"
#include "sketch_marks.h"
#include "sketch_picks.h"
#include "theme.h"
#include "value_in_place.h"
#include "view_modes.h"
#include "viewport.h"

#include <QApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>

using render::Vec2;

namespace {

constexpr double EDGE = 4; ///< How near the edge of a slot itself has to be, in pixels at 100 % (R-SKT-030 C3).

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

} // namespace

SketchDimension::SketchDimension(Project &project, SketchRules &rules, SketchMarks &marks, SketchPicks &picks, ValueInPlace &field, Viewport &viewport, QObject *parent)
    : SketchToolObject(parent), m_project(project), m_rules(rules), m_marks(marks), m_under(picks), m_field(field), m_viewport(viewport) {
    viewport.addLayer(*this, Rank::SketchTools);
    connect(&viewport.modes(), &ViewModes::changed, this, [this] { m_pressed.reset(); });
    connect(&field, &ValueInPlace::closed, this, [this](bool used) {
        const auto next = std::exchange(m_next, {});
        if (used && next && m_on && !m_rules.question()) // once the field has closed, which it is about to
            QMetaObject::invokeMethod(this, [this, point = *next] { askStation(point); }, Qt::QueuedConnection);
        if (!m_place)
            return look(); // it was about a size that is there
        m_place.reset();
        if (used || m_want == QLatin1String("station")) // which Esc leaves out
            clear(); // the next one
        else
            look();
        emit changed();
    });
}

void SketchDimension::setSketch(const std::optional<SketchState> &sketch) {
    const bool isOther = !sketch || !m_sketch || sketch->id != m_sketch->id;
    m_sketch = sketch;
    if (!m_on)
        return;
    if (isOther)
        return end();
    const auto isGone = [&](const Pick &pick) { return !pick.isOrigin && entityOf(m_sketch->entities, pick.item.entity).isEmpty(); };
    if (std::any_of(m_picks.begin(), m_picks.end(), isGone))
        clear();
    look();
    if (m_place && m_offer.isEmpty()) { // such as after an undo
        m_place.reset();
        m_field.escape();
        clear();
    }
}

void SketchDimension::use(bool wanted, const QList<SketchItem> &selected) {
    if (!m_on && !wanted)
        return;
    const bool isNext = wanted && !m_on && m_sketch;
    end();
    if (!isNext)
        return;
    m_on = true;
    for (const auto &item : selected) // which were clicked as edges, as no slot was asked about then
        m_picks << Pick{.item = item, .isEdge = true};
    if (!m_picks.isEmpty()) {
        look();
        if (m_offer.isEmpty() && !(m_picks.size() == 1 && isPoint(m_picks[0])))
            clear(); // they have nothing in common
    }
    m_viewport.modes().set(ViewMode::Select);
    m_viewport.setFocus();
    emit changed();
    showThere();
}

void SketchDimension::clear() {
    m_picks.clear();
    m_want.clear();
    m_other = false;
    m_pressed.reset();
    m_place.reset();
    look();
}

void SketchDimension::end() {
    if (std::exchange(m_place, {}))
        m_field.escape();
    const bool was = std::exchange(m_on, false);
    clear();
    if (was)
        emit changed();
}

bool SketchDimension::escape() {
    if (!m_on)
        return false;
    if (m_field.isOpen())
        return m_field.escape(); // which says that it is closed, also on a size that is there
    if (m_picks.isEmpty()) {
        end();
        return true;
    }
    clear();
    emit changed();
    showThere();
    return true;
}

bool SketchDimension::enter() {
    if (m_field.isOpen()) {
        m_field.finish();
        return true;
    }
    if (!m_on)
        return false;
    if (m_picks.isEmpty())
        end();
    else if (!m_offer.isEmpty())
        place();
    return true;
}

bool SketchDimension::isPoint(const Pick &pick) const {
    return pick.isOrigin || !pick.item.at.isEmpty() || entityOf(m_sketch->entities, pick.item.entity)[QLatin1String("type")] == QLatin1String("point");
}

/** Where a pick is, when it is one point; nothing for a whole shape. */
std::optional<Vec2> SketchDimension::spotOf(const Pick &pick) const {
    if (pick.isOrigin)
        return m_sketch->originAt();
    return pick.item.at.isEmpty() ? std::nullopt : placeOf(m_sketch->entities, pick.item.entity, pick.item.at);
}

/** Whether a place in the view is on the mark at the origin. */
bool SketchDimension::isOriginAt(const QPointF &at) const {
    const auto seen = sight();
    return seen.under(at) && QLineF(seen.seen(m_sketch->originAt()), at).length() <= scaled(REACH);
}

bool SketchDimension::isRound() const {
    const auto type = m_offer[QLatin1String("type")].toString();
    return type == QLatin1String("radius") || type == QLatin1String("diameter");
}

/** The size that would come, in words. */
QString SketchDimension::name() const {
    const auto type = m_offer[QLatin1String("type")].toString();
    return type == QLatin1String("radius")                ? tr("Radius")
           : type == QLatin1String("diameter")            ? tr("Diameter")
           : type == QLatin1String("turning_diameter")    ? tr("Diameter")
           : m_want == QLatin1String("station")           ? tr("From the top")
           : type == QLatin1String("angle")               ? tr("Angle")
           : type == QLatin1String("arc_length")          ? tr("Length of the arc")
           : type == QLatin1String("horizontal_distance") ? tr("Width, left to right")
           : type == QLatin1String("vertical_distance")   ? tr("Height, up and down")
           : type == QLatin1String("major_diameter")      ? tr("Long diameter")
           : type == QLatin1String("minor_diameter")      ? tr("Short diameter")
           : type == QLatin1String("length")              ? tr("Length")
                                                          : tr("Distance");
}

/** The kind of the first shape that was clicked. */
QString SketchDimension::kind() const { return m_picks.isEmpty() ? QString() : entityOf(m_sketch->entities, m_picks[0].item.entity)[QLatin1String("kind")].toString(); }

QString SketchDimension::hint() const {
    if (m_place)
        return tr("Type the size or a name, then Enter · Enter alone keeps %1 · Esc goes back").arg(m_offer[QLatin1String("said")].toString());
    if (m_field.isOpen()) // on a size that is there
        return tr("Type the size or a name, then Enter · Esc goes back");
    if (const auto says = m_offer.value(QLatin1String("says")).toString(); !says.isEmpty())
        return says; // it is there already, or the others give it (R-SKT-049 C1, C5)
    if (m_picks.isEmpty())
        return m_over && m_offer.isEmpty() && !m_hint.isEmpty() && !isPoint(*m_over) ? m_hint : tr("Click a line, a circle, or two points · Esc ends the tool");
    if (m_offer.isEmpty())
        return m_hint;
    QStringList all{tr("%1 %2: click where it should go").arg(name(), m_offer[QLatin1String("said")].toString())};
    if (m_offer.contains(QLatin1String("turns")))
        all = {tr("Angle %1: move into the corner that you mean, and click").arg(m_offer[QLatin1String("said")].toString())};
    if (isRound())
        all << (m_offer[QLatin1String("type")] == QLatin1String("radius") ? tr("Right-click for the diameter") : tr("Right-click for the radius"));
    if (m_picks.size() == 1 && m_want.isEmpty() && !m_over) {
        if (kind() == QLatin1String("line") && !isPoint(m_picks[0]))
            all << tr("A for its angle");
        if (kind() == QLatin1String("arc") && !isPoint(m_picks[0]))
            all << tr("L for the length of the arc");
        all << tr("or click a second shape");
    }
    return all.join(QStringLiteral(" · "));
}

SketchSight SketchDimension::sight() const {
    return {m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place};
}

std::optional<SketchDimension::Pick> SketchDimension::pickAt(const QPointF &at, bool withEdge) const {
    const auto item = m_under.itemAt(at);
    if (!(item && isPoint({.item = *item})) && isOriginAt(at)) // a point of a shape that is there comes first, and the origin before a curve
        return Pick{.item = {}, .isOrigin = true};
    if (!item)
        return {};
    bool isEdge = false;
    if (const auto point = withEdge ? sight().under(at) : std::nullopt)
        isEdge = distanceTo(outlineOf(entityOf(m_sketch->entities, item->entity)), *point) <= scaled(EDGE) * sight().pixel(*point);
    return Pick{.item = *item, .isEdge = isEdge};
}

/** Asks the core what these give with the label at the pointer, or where it was placed. */
QJsonObject SketchDimension::ask(const QList<Pick> &picks) const {
    const auto seen = sight();
    auto at = m_place ? m_place : seen.under(m_pointer.value_or(QRectF(m_viewport.rect()).center()));
    if (!at)
        return {{QStringLiteral("hint"), tr("The sketch is seen from the side. Turn the view to measure in it")}};
    QJsonArray items;
    bool isFromOrigin = false;
    for (const auto &pick : picks) {
        if (pick.isOrigin) {
            isFromOrigin = true;
            continue;
        }
        QJsonObject one{{QStringLiteral("entity"), pick.item.entity}};
        if (!pick.item.at.isEmpty())
            one.insert(QStringLiteral("at"), pick.item.at);
        if (pick.isEdge)
            one.insert(QStringLiteral("edge"), true);
        items << one;
    }
    QJsonObject args{{QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("items"), items}, {QStringLiteral("at"), writePoint(*at)}};
    if (isFromOrigin)
        args.insert(QStringLiteral("origin"), true);
    if (m_other)
        args.insert(QStringLiteral("other"), true);
    if (!m_want.isEmpty())
        args.insert(QStringLiteral("want"), m_want);
    QString reason;
    const auto text = m_project.query(QStringLiteral("sketch_dimension"), QJsonDocument(args).toJson(), &reason);
    auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (!text)
        answer.insert(QStringLiteral("hint"), reason);
    else if (answer.contains(QLatin1String("problem")))
        answer.insert(QStringLiteral("hint"), answer[QLatin1String("problem")]);
    return answer;
}

/** Finds what the pointer is on and what a dimension would be with it. */
void SketchDimension::look() {
    const auto before = hint();
    m_offer = {};
    m_hint.clear();
    if (!m_on || !m_sketch) {
        m_over.reset();
        m_viewport.update();
        return showThere();
    }
    if (m_place)
        m_over.reset();
    else
        m_over = m_pointer && !(m_picks.isEmpty() && m_marks.covers(*m_pointer)) ? pickAt(*m_pointer, m_withEdge) : std::nullopt;
    const auto use = [&](const QJsonObject &answer) {
        const bool isGood = !answer.contains(QLatin1String("hint"));
        m_offer = isGood ? answer : QJsonObject();
        m_hint = isGood ? QString() : answer[QLatin1String("hint")].toString();
        return isGood;
    };
    auto picks = m_picks;
    // With one clicked shape the other one goes with it; on its own points, or after a key said what is wanted, a click is for the place.
    const bool takesMore = m_over && (m_picks.isEmpty() || (m_picks.size() == 1 && m_want.isEmpty() && m_over->item != m_picks[0].item));
    const bool isOwn = takesMore && !m_picks.isEmpty() && m_over->item.entity == m_picks[0].item.entity && !isPoint(m_picks[0]);
    if (takesMore && !isOwn) {
        picks << *m_over;
        use(ask(picks));
    } else {
        m_over.reset();
        if (!picks.isEmpty())
            use(ask(picks));
    }
    m_viewport.update();
    if (before != hint())
        emit changed();
    showThere();
}

/** Lights the size that is there, which a click would change, and no longer one that it lit before (R-SKT-049 C1). */
void SketchDimension::showThere() {
    const auto there = m_offer.value(QLatin1String("there")).toString();
    const auto was = std::exchange(m_lit, there);
    if (!there.isEmpty())
        m_rules.light(there);
    else if (!was.isEmpty() && m_rules.lit() == was)
        m_rules.light({});
}

void SketchDimension::hover(const std::optional<QPointF> &at) {
    if (!m_on || !isShown() || m_field.isOpen())
        return;
    if (at || m_picks.isEmpty()) // the ghost stays where it was when the pointer goes to the hint or a button
        m_pointer = at;
    look();
}

bool SketchDimension::press(const QMouseEvent &event, bool) {
    const auto at = event.position();
    const bool isLeft = event.button() == Qt::LeftButton;
    if (!m_on || !isShown() || m_rules.question() || event.modifiers().testFlag(Qt::AltModifier) || m_viewport.modes().isOn() || m_viewport.isOnCorner(at))
        return false;
    if (!isLeft && (event.button() != Qt::RightButton || m_place || !isRound() || m_picks.isEmpty()))
        return false;
    if (isLeft && m_picks.isEmpty() && m_marks.covers(at))
        return false; // a size that is there can be changed at once
    if (m_field.isOpen() && !m_field.finish())
        return true; // the field says what is wrong with it
    if (m_rules.question())
        return true; // the size that was typed fights others
    m_viewport.setFocus();
    m_pressed = at;
    m_button = event.button();
    m_withEdge = event.modifiers().testFlag(Qt::ControlModifier);
    return true;
}

bool SketchDimension::release(const QMouseEvent &event) {
    const auto pressed = std::exchange(m_pressed, {});
    if (!pressed || !m_on || !m_sketch || QLineF(*pressed, event.position()).length() >= QApplication::startDragDistance())
        return true;
    m_pointer = event.position();
    if (m_button == Qt::RightButton)
        m_other = !m_other;
    look();
    if (m_button == Qt::LeftButton)
        act();
    return true;
}

/** A click: takes the shape that it is on, or places the dimension. */
void SketchDimension::act() {
    if (m_over)
        return take(*m_over);
    if (m_picks.isEmpty()) {
        const auto answer = ask({});
        return emit said(answer[QLatin1String("hint")].toString());
    }
    if (m_offer.isEmpty())
        return emit said(m_hint);
    place();
}

/** Takes a shape, unless it has no size, or nothing in common with the other one (R-SKT-028 C7). */
void SketchDimension::take(const Pick &pick) {
    if (m_offer.isEmpty() && (!m_picks.isEmpty() || !isPoint(pick)))
        return emit said(m_hint);
    m_picks << pick;
    m_over.reset();
    m_other = false;
    look();
    emit changed();
    showThere();
}

/** Where the label is in the view. */
QRect SketchDimension::labelBox() const {
    const auto at = sight().seen(m_place.value_or(Vec2{}));
    return QRectF(at - QPointF(1, 1), QSizeF(2, 2)).toAlignedRect();
}

/**
 * Puts the label down and asks for the size. A size that is there is opened for a new value instead, and one that the others give is
 * placed as it is, as it only measures (R-SKT-049 C2, C6).
 */
void SketchDimension::place() {
    if (const auto there = m_offer.value(QLatin1String("there")).toString(); !there.isEmpty()) {
        clear();
        emit changed();
        emit m_rules.sizeWanted(there);
        return emit changed(); // for the hint of the field
    }
    if (m_offer.value(QLatin1String("measure")).toBool()) {
        const auto offer = m_offer;
        clear();
        if (const auto why = m_rules.addOffered(offer, {}, {}); !why.isEmpty())
            emit said(why);
        emit changed();
        return showThere();
    }
    m_place = sight().under(m_pointer.value_or(QRectF(m_viewport.rect()).center()));
    if (m_place)
        askSize();
}

/**
 * Asks how far from the top the point of a turning profile is that just got its diameter, unless that is known. The label goes to the
 * other side of the centre line, each one further out than the ones before.
 */
void SketchDimension::askStation(const Pick &point) {
    const auto at = m_on && m_sketch && m_picks.isEmpty() && !m_field.isOpen() ? spotOf(point) : std::nullopt;
    if (!at)
        return;
    double widest = 0;
    for (const auto &entity : m_sketch->entities)
        for (const auto &spot : outlineOf(entity.toObject()))
            widest = std::max(widest, std::abs(spot.x));
    const auto &rows = m_rules.rows();
    const auto before = std::ranges::count_if(rows, [](const SketchRow &row) { return row.type == QLatin1String("vertical_distance"); });
    const double away = widest + double(before + 1) * scaled(34.0) * sight().pixel(*at);
    m_picks = {point};
    m_want = QStringLiteral("station");
    m_place = Vec2{at->x < 0 ? away : -away, at->y / 2};
    look();
    if (m_offer.isEmpty() || m_offer.contains(QLatin1String("there")) || m_offer.value(QLatin1String("measure")).toBool())
        clear();
    else
        askSize();
    emit changed();
}

/** Opens the field on the label for the size that is offered. */
void SketchDimension::askSize() {
    ValueToChange value;
    value.title = name();
    value.formula = m_offer[QLatin1String("said")].toString();
    value.kind = m_offer[QLatin1String("type")] == QLatin1String("angle") ? QStringLiteral("angle") : QStringLiteral("length");
    value.owner = m_rules.sketch();
    value.apply = [this](const QString &formula, const QList<NewParameter> &create) {
        const auto offer = m_offer; // it is another one as soon as the sketch is
        const auto place = std::exchange(m_place, {});
        const auto picks = std::exchange(m_picks, {});
        const auto why = m_rules.addOffered(offer, bare(formula), create);
        if (!why.isEmpty()) { // still there, for another size
            m_place = place;
            m_picks = picks;
            m_offer = offer;
        } else {
            clear();
            const auto point = offer[QLatin1String("items")].toArray().at(0);
            if (offer[QLatin1String("type")] == QLatin1String("turning_diameter"))
                m_next = Pick{.item = {.entity = point[QLatin1String("entity")].toString(), .at = point[QLatin1String("at")].toString()}};
            emit changed();
        }
        return why;
    };
    m_field.ask(value, labelBox(), true);
    emit changed();
}

bool SketchDimension::key(QKeyEvent &event) {
    if (!m_on || !isShown())
        return false;
    if (m_field.isOpen())
        return m_field.take(event);
    const bool isLine = kind() == QLatin1String("line"), isArc = kind() == QLatin1String("arc");
    const bool asks = m_picks.size() == 1 && !isPoint(m_picks[0]) && !event.modifiers() && ((isLine && event.key() == Qt::Key_A) || (isArc && event.key() == Qt::Key_L));
    if (!asks || event.type() == QEvent::KeyRelease)
        return false;
    event.accept(); // instead of the tools that have these letters
    if (event.type() == QEvent::KeyPress && !event.isAutoRepeat()) {
        const auto want = isLine ? QStringLiteral("angle") : QStringLiteral("arc_length");
        m_want = m_want == want ? QString() : want;
        look();
        emit changed();
    }
    return true;
}

void SketchDimension::draw(render::View &view, const ViewColours &colours) {
    m_signs.clear();
    if (!m_on || !m_sketch)
        return;
    if (m_place)
        m_field.follow(labelBox());
    const auto shapes = [&](const QList<Pick> &picks, const QColor &ink) {
        render::Drawing lines(m_sketch->place);
        for (const auto &pick : picks)
            if (!pick.isOrigin && pick.item.at.isEmpty())
                lines.line(outlineOf(entityOf(m_sketch->entities, pick.item.entity)));
        if (!lines.empty())
            view.layers.push_back({.body = lines.body(), .fill = {}, .line = colour(ink), .width = 3.5, .over = true});
    };
    if (m_over)
        shapes({*m_over}, colours.hoverEdge);
    shapes(m_picks, colours.accent);
    const auto seen = sight();
    auto points = m_picks;
    if (m_over)
        points << *m_over;
    render::Drawing spots(m_sketch->place);
    for (const auto &pick : points)
        if (const auto at = spotOf(pick)) {
            const double half = scaled(4.0) * seen.pixel(*at);
            spots.fill({{at->x - half, at->y - half}, {at->x + half, at->y - half}, {at->x + half, at->y + half}, {at->x - half, at->y + half}});
        }
    const auto accent = colour(colours.accent);
    if (!spots.empty())
        view.layers.push_back({.body = spots.body(), .fill = accent, .line = accent, .width = 1, .over = true});
    if (m_offer.isEmpty() || !m_offer.value(QLatin1String("there")).toString().isEmpty())
        return; // no ghost where the size is there already (R-SKT-049 C1)
    const bool measures = m_offer.value(QLatin1String("measure")).toBool();
    render::Drawing lines(m_sketch->place);
    for (const auto &middle : m_offer[QLatin1String("middles")].toArray()) {
        const auto ends = middle.toArray();
        lines.dashed({{ends[0].toDouble(), ends[1].toDouble()}, {ends[2].toDouble(), ends[3].toDouble()}}, scaled(6.0) * seen.pixel({ends[0].toDouble(), ends[1].toDouble()}));
    }
    const auto add = [&](const QJsonValue &drawn, SketchSign::Tone tone) {
        const auto shape = readDimension(drawn);
        const auto at = shape.at.value_or(Vec2{});
        SketchSign sign{.rule = {}, .at = seen.seen(at), .text = shape.text, .tone = tone, .measured = measures, .centred = true};
        if (tone == SketchSign::Tone::ghost)
            drawDimension(lines, shape, at - besideLine(shape, at, sizeOf(sign, m_viewport.devicePixelRatio()), seen), seen, true);
        m_signs.push_back(std::move(sign));
    };
    add(m_offer[QLatin1String("drawn")], SketchSign::Tone::ghost);
    if (!m_place) {
        const auto mine = readDimension(m_offer[QLatin1String("drawn")]);
        for (const auto &turn : m_offer[QLatin1String("turns")].toArray()) {
            const auto shape = readDimension(turn);
            const bool isMine = std::abs(std::remainder(shape.start - mine.start, 2 * 3.14159265358979)) < 1e-6 && std::abs(shape.sweep - mine.sweep) < 1e-6;
            if (!isMine)
                add(turn, SketchSign::Tone::quiet);
        }
    }
    const auto ink = measures ? colour(QColor(0x5f6670)) : accent; // grey, as it would only measure (R-SKT-049 C5)
    if (!lines.empty())
        view.layers.push_back({.body = lines.body(), .fill = ink, .line = ink, .width = 1.5, .over = true});
    addSigns(view, m_signs, m_viewport.devicePixelRatio());
}
