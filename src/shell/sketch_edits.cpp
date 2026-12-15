#include "sketch_edits.h"

#include "interface_scale.h"
#include "sketch_command.h"
#include "sketch_values.h"
#include "theme.h"
#include "view_modes.h"

#include <QApplication>
#include <QJsonDocument>
#include <QJsonValue>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

using render::Vec2;

namespace {

constexpr double REACH = 8;  ///< How near a point catches, in pixels at 100 % (R-SKT-010 C2).
constexpr double DOT = 4.5;  ///< The circle around a corner, in pixels.
constexpr double ROUND = 4;  ///< Sizes by the mouse go in steps of about this many pixels.
constexpr double HUGE_SIZE = 1e6; ///< No fillet is this large, so that the core says which one fits.

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

/** Where a way from a to b crosses a line through points first, as a part of the way that is more than `after`. */
std::optional<double> crossing(const Vec2 &a, const Vec2 &b, const std::vector<Vec2> &line, double after) {
    const auto way = b - a;
    std::optional<double> first;
    for (std::size_t i = 0; i + 1 < line.size(); ++i) {
        const auto side = line[i + 1] - line[i], to = line[i] - a;
        const double turn = way.x * side.y - way.y * side.x;
        if (turn == 0)
            continue;
        const double t = (to.x * side.y - to.y * side.x) / turn, along = (to.x * way.y - to.y * way.x) / turn;
        if (t > after && t <= 1 && along >= 0 && along <= 1 && (!first || t < *first))
            first = t;
    }
    return first;
}

} // namespace

SketchEdits::SketchEdits(Project &project, Viewport &viewport, SketchValues &values, QObject *parent)
    : QObject(parent), m_project(project), m_viewport(viewport), m_values(values) {
    connect(&values, &SketchValues::changed, this, [this] {
        if (hasBegun())
            refresh();
    });
    connect(&values, &SketchValues::accepted, this, [this] {
        if (hasBegun())
            enter();
    });
    connect(&viewport.modes(), &ViewModes::changed, this, [this] {
        m_down.reset();
        endStroke();
    });
    viewport.installEventFilter(this);
}

bool SketchEdits::has(const QString &tool) {
    static const QStringList tools{QStringLiteral("fillet"), QStringLiteral("offset"), QStringLiteral("trim"), QStringLiteral("mirror")};
    return tools.contains(tool);
}

void SketchEdits::setSketch(const std::optional<SketchState> &sketch) {
    m_sketch = sketch;
    m_lit.clear();
    m_litCorner.reset();
    if (m_busy || active().isEmpty())
        return;
    if (!m_sketch) {
        m_stroke.reset();
        m_held = false;
        return use({});
    }
    const bool had = hasBegun(); // an undo may have taken away what is worked on
    const auto isGone = [this](const QString &id) { return entityOf(m_sketch->entities, id).isEmpty(); };
    if (m_corner) {
        if (const auto place = placeOf(m_sketch->entities, m_corner->entity, m_corner->at))
            m_corner->place = *place;
        else
            m_corner.reset();
    }
    if (active() == QLatin1String("offset") && std::any_of(m_chosen.cbegin(), m_chosen.cend(), isGone))
        m_chosen.clear();
    m_chosen.removeIf(isGone);
    if (had && !hasBegun()) {
        drop();
        emit changed();
    }
    refresh();
}

void SketchEdits::use(const QString &tool, const QStringList &selected) {
    if (tool.isEmpty() && m_tool.isEmpty() && !m_held)
        return;
    const auto next = tool == m_tool ? QString() : tool;
    endStroke();
    m_held = m_letGo = false;
    drop();
    m_down.reset();
    m_tool = m_sketch ? next : QString();
    if (!m_tool.isEmpty()) {
        m_viewport.modes().set(ViewMode::Select);
        m_viewport.setFocus();
        if (m_tool == QLatin1String("mirror")) {
            m_chosen = selected;
            m_isReady = !selected.isEmpty();
        } else if (m_tool == QLatin1String("offset") && !selected.isEmpty()) {
            chooseChain(selected);
        }
    }
    refresh();
    emit changed();
}

/** Forgets what is chosen. */
void SketchEdits::drop() {
    m_corner.reset();
    m_chosen.clear();
    m_isReady = false;
    m_values.forget();
    if (m_values.isEntered())
        m_viewport.setFocus();
    m_values.offer({});
}

bool SketchEdits::escape() {
    if (active().isEmpty())
        return false;
    if (m_stroke && !m_stroke->isOver) {
        m_stroke->isOver = true;
        if (std::exchange(m_stroke->isStep, false)) {
            m_busy = true;
            m_project.undo();
            m_busy = false;
        }
        m_stroke->removed = 0;
        refresh();
        return true;
    }
    if (m_held) {
        hold(false);
        return true;
    }
    if (!hasBegun()) {
        use({});
        return true;
    }
    drop();
    m_down.reset();
    refresh();
    emit changed();
    return true;
}

bool SketchEdits::enter() {
    if (active().isEmpty())
        return false;
    if (is("mirror") && !m_isReady) {
        if (m_chosen.isEmpty()) {
            emit said(tr("Select what to mirror first"));
            return true;
        }
        m_isReady = true;
        refresh();
        emit changed();
        return true;
    }
    if (!hasBegun())
        return escape();
    if (is("mirror"))
        emit said(hint());
    else
        finishAt(m_at.value_or(m_chosenAt));
    return true;
}

SketchSight SketchEdits::sight() const {
    return {m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place};
}

double SketchEdits::reach(const Vec2 &at) const { return scaled(REACH) * sight().pixel(at); }

std::optional<Vec2> SketchEdits::under(const QPointF &at) {
    auto point = sight().under(at);
    if (!point)
        emit said(tr("The sketch is seen from the side. Turn the view to draw in it"));
    return point;
}

/** The nearest end in reach that a fillet can begin at. */
std::optional<SketchSpot> SketchEdits::cornerNear(const QPointF &at) const {
    const auto seen = sight();
    std::optional<SketchSpot> best;
    double nearest = scaled(REACH);
    for (const auto &value : std::as_const(m_sketch->entities))
        for (const auto &spot : spotsOf(value.toObject()))
            if (const double away = QLineF(seen.seen(spot.place), at).length();
                (spot.at == QLatin1String("start") || spot.at == QLatin1String("end")) && away <= nearest) {
                nearest = away;
                best = spot;
            }
    return best;
}

/** The nearest line or curve in reach. */
QString SketchEdits::shapeNear(const QPointF &at, bool onlyLines) const {
    const auto point = sight().under(at);
    if (!point)
        return {};
    QString best;
    double nearest = reach(*point);
    for (const auto &value : std::as_const(m_sketch->entities)) {
        const auto entity = value.toObject();
        if (onlyLines && entity[QLatin1String("kind")].toString() != QLatin1String("line"))
            continue;
        if (const double away = distanceTo(outlineOf(entity), *point); away <= nearest) {
            nearest = away;
            best = entity[QLatin1String("id")].toString();
        }
    }
    return best;
}

QJsonObject SketchEdits::arguments(const QString &tool, const QStringList &entities, const std::optional<Vec2> &point) const {
    QJsonObject args{{QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("tool"), tool}};
    if (!entities.isEmpty())
        args.insert(QStringLiteral("entities"), QJsonArray::fromStringList(entities));
    if (point) {
        args.insert(QStringLiteral("points"), QJsonArray{writePoint(*point)});
        args.insert(QStringLiteral("reach"), reach(*point));
    }
    return args;
}

/** What the core would make of it. */
QJsonObject SketchEdits::ask(const QJsonObject &args) const {
    QString reason;
    const auto text = m_project.query(QStringLiteral("sketch_edit"), QJsonDocument(args).toJson(), &reason);
    if (!text)
        return {{QStringLiteral("problem"), reason}};
    return QJsonDocument::fromJson(*text).object();
}

/** Why the core refuses, with the largest size in the units of the project; empty when it does not. */
QString SketchEdits::why(const QJsonObject &answer) const {
    if (const auto largest = answer[QLatin1String("largest")]; largest.isDouble())
        return tr("Largest that fits: %1").arg(m_project.show(std::abs(largest.toDouble())).text);
    return answer[QLatin1String("problem")].toString();
}

void SketchEdits::tell(int removed) {
    if (removed == 1)
        emit said(tr("1 rule no longer applied and was removed"));
    else if (removed > 1)
        emit said(tr("%1 rules no longer applied and were removed").arg(removed));
}

bool SketchEdits::eventFilter(QObject *, QEvent *event) {
    if (!m_sketch)
        return false;
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
    case QEvent::MouseMove:
    case QEvent::MouseButtonRelease:
        return !active().isEmpty() && mouse(*static_cast<QMouseEvent *>(event));
    case QEvent::ShortcutOverride:
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
        return key(*static_cast<QKeyEvent *>(event));
    case QEvent::FocusOut:
    case QEvent::WindowDeactivate: // nobody hears then that T goes up
        hold(false);
        return false;
    default:
        return false;
    }
}

/** Takes the left button, unless it pans, orbits or is on a control; everything else goes on to the view. */
bool SketchEdits::mouse(const QMouseEvent &event) {
    const auto at = event.position();
    switch (event.type()) {
    case QEvent::MouseMove:
        if (!m_down)
            return false; // the view tells hover()
        if (!m_dragged && QLineF(*m_down, at).length() < QApplication::startDragDistance())
            return true;
        m_at = at;
        if (m_stroke) {
            m_dragged = true;
            if (const auto point = sight().under(at); point && !m_stroke->isOver)
                strokeTo(*point);
            return true;
        }
        if (!std::exchange(m_dragged, true) && !hasBegun())
            clickAt(*m_down);
        hover(at);
        return true;
    case QEvent::MouseButtonRelease: {
        if (!m_down || event.button() != Qt::LeftButton)
            return false;
        const auto down = *std::exchange(m_down, {});
        if (m_stroke) {
            if (!m_dragged && !m_stroke->isOver && !m_stroke->isStep && !m_stroke->why.isEmpty())
                emit said(m_stroke->why);
            endStroke();
            hover(at);
        } else {
            clickAt(m_dragged && !is("mirror") && hasBegun() ? at : down);
        }
        return true;
    }
    default:
        return press(event);
    }
}

bool SketchEdits::press(const QMouseEvent &event) {
    const auto at = event.position();
    if (event.button() != Qt::LeftButton || m_viewport.modes().isOn() || m_viewport.isOnCorner(at) ||
        event.modifiers().testFlag(Qt::AltModifier)) // a drag orbits or pans, and a click comes back by click()
        return false;
    m_viewport.setFocus();
    m_at = at;
    m_dragged = false;
    m_extends = event.modifiers().testFlag(Qt::ShiftModifier);
    if (is("trim")) {
        const auto point = under(at);
        if (!point)
            return true;
        m_down = at;
        strokeFrom(*point);
        return true;
    }
    m_down = at;
    return true;
}

void SketchEdits::click(const QPointF &at) {
    if (!m_sketch || active().isEmpty())
        return;
    if (!is("trim"))
        return clickAt(at);
    if (const auto point = under(at)) {
        strokeFrom(*point);
        if (!m_stroke->isStep && !m_stroke->why.isEmpty())
            emit said(m_stroke->why);
        endStroke();
        refresh();
    }
}

void SketchEdits::clickAt(const QPointF &at) {
    if (!under(at))
        return;
    m_at = at;
    if (is("mirror") ? m_isReady : hasBegun())
        finishAt(at);
    else
        choose(at);
}

void SketchEdits::choose(const QPointF &at) {
    if (is("fillet"))
        return chooseCorner(at);
    const auto shape = shapeNear(at, false);
    if (is("mirror")) {
        if (shape.isEmpty())
            emit said(hint());
        else if (!m_chosen.removeOne(shape))
            m_chosen << shape;
    } else if (shape.isEmpty()) {
        emit said(hint());
    } else {
        m_chosenAt = at;
        chooseChain({shape});
    }
    refresh();
    emit changed();
}

void SketchEdits::chooseCorner(const QPointF &at) {
    const auto corner = cornerNear(at);
    auto args = arguments(QStringLiteral("fillet"), {}, corner ? corner->place : *sight().under(at));
    args.insert(QStringLiteral("size"), HUGE_SIZE);
    if (const auto answer = ask(args); !corner || !answer.contains(QLatin1String("largest")))
        return emit said(why(answer));
    m_corner = corner;
    m_chosenAt = at;
    m_values.offer({{tr("Radius")}});
    m_values.follow(at);
    refresh();
    emit changed();
}

/** Takes lines and arcs for the offset, if they make one chain. */
void SketchEdits::chooseChain(const QStringList &entities) {
    auto args = arguments(QStringLiteral("offset"), entities, {});
    args.insert(QStringLiteral("size"), 1e-3); // which fits beside anything that can have a copy
    if (const auto answer = ask(args); answer.contains(QLatin1String("problem")))
        return emit said(why(answer));
    m_chosen = entities;
    m_values.offer({{tr("Distance")}});
    if (m_at)
        m_values.follow(*m_at);
}

/** A size by the mouse in round numbers: the steps are as wide as a few pixels. */
double SketchEdits::rounded(double size, const Vec2 &at) const {
    const double step = render::grid_step(scaled(ROUND) * sight().pixel(at), gridSteps(m_project));
    return std::copysign(std::max(1.0, std::round(std::abs(size) / step)) * step, size);
}

/** The change with the size that is typed, or else with the one that the pointer gives; `args` is what makes it. */
QJsonObject SketchEdits::sized(const std::optional<Vec2> &pointer, QJsonObject &args) {
    const auto size = QStringLiteral("size");
    const auto largest = [](const QJsonObject &answer) { return answer[QLatin1String("largest")]; };
    const auto typed = m_values.typed(0);
    args = is("fillet") ? arguments(QStringLiteral("fillet"), {}, m_corner->place) : arguments(QStringLiteral("offset"), m_chosen, pointer);
    if (typed) {
        args.insert(size, *typed);
        return ask(args);
    }
    if (!pointer)
        return {};
    double measured = 0;
    if (is("fillet")) {
        measured = length(*pointer - m_corner->place);
    } else {
        const auto through = ask(args);
        measured = through.contains(QLatin1String("largest")) ? largest(through).toDouble() : through[size].toDouble();
        if (measured == 0)
            return through;
    }
    args.insert(size, rounded(measured, *pointer));
    auto answer = ask(args);
    if (!largest(answer).isDouble())
        return answer;
    args.insert(size, largest(answer)); // the pointer is farther than it goes
    return ask(args);
}

/** The second click, or Enter. */
void SketchEdits::finishAt(const QPointF &at) {
    const auto point = under(at);
    if (!point)
        return;
    if (is("mirror")) {
        const auto line = shapeNear(at, true);
        if (line.isEmpty())
            return emit said(hint());
        if (!commit(arguments(QStringLiteral("mirror"), QStringList{line} + m_chosen, {})))
            return;
    } else {
        if (!m_values.problem().isEmpty())
            return m_values.setReason(m_values.problem());
        if (!m_values.isTyped() && QLineF(at, m_chosenAt).length() < QApplication::startDragDistance())
            return; // the same click again
        QJsonObject args;
        if (const auto answer = sized(point, args); !answer.contains(QLatin1String("entities")))
            return m_values.setReason(why(answer));
        if (!commit(args))
            return;
    }
    drop();
    m_viewport.setFocus();
    refresh();
    emit changed();
}

/** Makes a change as one step. False when that is not possible, and then it says why. */
bool SketchEdits::commit(const QJsonObject &args) {
    const auto answer = ask(args);
    if (!answer.contains(QLatin1String("entities"))) {
        emit said(why(answer));
        return false;
    }
    m_busy = true; // the sketch changes under the tool
    const bool done = m_project.execute(commandText(QStringLiteral("edit_sketch"), args, newId()));
    m_busy = false;
    if (!done)
        emit said(m_project.problem());
    else
        tell(answer[QLatin1String("removed")].toInt());
    return done;
}

/** Removes one piece, or makes one line or arc longer, in the step of the stroke. */
bool SketchEdits::cut(const QString &entity, const Vec2 &point) {
    const auto args = arguments(m_extends ? QStringLiteral("extend") : m_trim, entity.isEmpty() ? QStringList() : QStringList{entity}, point);
    const auto answer = ask(args);
    if (!answer.contains(QLatin1String("entities"))) {
        m_stroke->why = why(answer);
        return false;
    }
    m_busy = true;
    const bool done = m_project.execute(commandText(QStringLiteral("edit_sketch"), args, m_stroke->group));
    m_busy = false;
    if (!done) {
        m_stroke->why = m_project.problem();
        return false;
    }
    m_stroke->isStep = true;
    m_stroke->removed += answer[QLatin1String("removed")].toInt();
    if (m_extends) // each of them once, as the next curve would be next
        for (const auto &changed : answer[QLatin1String("entities")].toArray())
            m_stroke->left << changed[QLatin1String("id")].toString();
    return true;
}

void SketchEdits::strokeFrom(const Vec2 &point) {
    m_stroke = Stroke{point, newId(), {}, {}};
    cut({}, point);
    preview();
}

/** Cuts what the pointer went over since the last time, one after the other, however far that is. */
void SketchEdits::strokeTo(const Vec2 &point) {
    double after = 0;
    const auto from = m_stroke->last;
    while (m_stroke && m_sketch) {
        std::optional<double> next;
        QString entity;
        for (const auto &value : std::as_const(m_sketch->entities)) {
            const auto shape = value.toObject();
            const auto id = shape[QLatin1String("id")].toString();
            if (m_stroke->left.contains(id))
                continue;
            if (const auto at = crossing(from, point, outlineOf(shape), after); at && (!next || *at < *next)) {
                next = at;
                entity = id;
            }
        }
        if (!next)
            break;
        after = *next;
        if (!cut(entity, from + (point - from) * after)) {
            m_stroke->left << entity;
            emit said(m_stroke->why);
        }
    }
    if (m_stroke)
        m_stroke->last = point;
    preview();
}

/** The button went up. */
void SketchEdits::endStroke() {
    if (!m_stroke)
        return;
    const auto removed = m_stroke->removed;
    m_stroke.reset();
    tell(removed);
    if (std::exchange(m_letGo, false))
        hold(false);
}

/** T went down or up. */
void SketchEdits::hold(bool held) {
    if (held == m_held)
        return;
    if (!held && m_stroke) {
        m_letGo = true;
        return;
    }
    m_held = held;
    refresh();
    emit changed();
}

bool SketchEdits::key(QKeyEvent &event) {
    const auto type = event.type();
    if (type != QEvent::ShortcutOverride && event.key() == Qt::Key_Shift && !m_stroke) {
        m_extends = type == QEvent::KeyPress;
        if (is("trim")) {
            refresh();
            emit changed();
        }
        return false;
    }
    if (event.key() == Qt::Key_T && !(event.modifiers() & ~Qt::ShiftModifier)) {
        const bool isFree = !hasBegun() && m_values.isHidden();
        if (type == QEvent::ShortcutOverride) {
            event.accept();
        } else if (!event.isAutoRepeat()) {
            if (type == QEvent::KeyRelease) {
                hold(false);
            } else if (m_tool != m_trim && !(isFree && m_canHold)) {
                emit said(tr("Press Esc to end what you have begun; then hold T to trim"));
            } else if (m_tool != m_trim) {
                m_extends = event.modifiers().testFlag(Qt::ShiftModifier);
                hold(true);
            }
        }
        return true;
    }
    return hasBegun() && m_values.take(event, is("offset"));
}

void SketchEdits::hover(const std::optional<QPointF> &at) {
    m_at = at;
    if (active().isEmpty() || !m_sketch)
        return;
    if (at && !m_values.isHidden())
        m_values.follow(*at);
    refresh();
}

void SketchEdits::refresh() {
    preview();
    m_viewport.update();
}

/** Finds out what a click would take, and asks the core what it would do. */
void SketchEdits::preview() {
    m_preview = m_cut = {};
    m_lit.clear();
    m_litCorner.reset();
    if (active().isEmpty() || !m_sketch || m_stroke)
        return;
    const auto pointer = m_at ? sight().under(*m_at) : std::nullopt;
    QJsonObject answer;
    if (is("trim")) {
        if (pointer)
            answer = ask(arguments(m_extends ? QStringLiteral("extend") : m_trim, {}, pointer));
        m_cut = answer[QLatin1String("cut")].toArray();
        if (!m_extends)
            return;
    } else if (is("mirror") ? m_isReady : hasBegun()) {
        if (is("mirror")) {
            m_lit = pointer ? shapeNear(*m_at, true) : QString();
            if (!m_lit.isEmpty())
                answer = ask(arguments(QStringLiteral("mirror"), QStringList{m_lit} + m_chosen, {}));
        } else {
            if (!m_values.problem().isEmpty())
                return m_values.setReason(m_values.problem());
            QJsonObject args;
            answer = sized(pointer, args);
            m_values.setReason(why(answer));
            if (!m_values.isTyped() && answer.contains(QLatin1String("entities")))
                m_values.measure({args[QLatin1String("size")].toDouble()});
        }
    } else if (pointer) {
        if (!is("fillet")) {
            m_lit = shapeNear(*m_at, false);
        } else if (const auto corner = cornerNear(*m_at)) {
            auto args = arguments(QStringLiteral("fillet"), {}, corner->place);
            args.insert(QStringLiteral("size"), HUGE_SIZE);
            if (ask(args).contains(QLatin1String("largest")))
                m_litCorner = corner;
        }
    }
    m_preview = answer[QLatin1String("entities")].toArray();
}

QString SketchEdits::hint() const {
    if (is("fillet"))
        return m_corner ? tr("Click how round the corner becomes, or type the radius") : tr("Click a corner of two lines or arcs");
    if (is("offset"))
        return hasBegun() ? tr("Click where the copy goes, or type the distance · A minus turns it to the other side")
                          : tr("Click a line, an arc or a circle to copy at a distance");
    if (is("mirror"))
        return m_isReady ? tr("Click the line to mirror across") : tr("Click what to mirror, then press Enter");
    if (is("trim"))
        return m_extends ? tr("Click near the end that goes on to the next curve")
                         : tr("Click a piece to remove it, or drag across several · With Shift an end goes on to the next curve");
    return {};
}

void SketchEdits::draw(render::View &view, const ViewColours &colours) const {
    if (!m_sketch || active().isEmpty())
        return;
    render::Drawing solid(m_sketch->place), dashed(m_sketch->place);
    const auto circle = [this](render::Drawing &drawing, const Vec2 &at) {
        const double radius = scaled(DOT) * sight().pixel(at);
        drawing.arc(at, {radius, 0}, radius, 0, 2 * std::numbers::pi);
    };
    const auto outline = [&](const QString &id) {
        const auto entity = entityOf(m_sketch->entities, id);
        if (entity[QLatin1String("kind")].toString() == QLatin1String("point"))
            circle(solid, readPoint(entity[QLatin1String("position")]));
        else
            solid.line(outlineOf(entity));
    };
    const bool isCut = !m_cut.isEmpty();
    for (const auto &piece : std::as_const(m_cut)) {
        std::vector<Vec2> line;
        for (const auto &point : piece.toArray())
            line.push_back(readPoint(point));
        solid.line(line);
    }
    if (!isCut) {
        for (const auto &id : m_chosen)
            outline(id);
        if (!m_lit.isEmpty() && !m_chosen.contains(m_lit))
            outline(m_lit);
        if (const auto &corner = m_corner ? m_corner : m_litCorner)
            circle(solid, corner->place);
    }
    const double dash = scaled(6.0) * sight().pixel({});
    for (const auto &value : std::as_const(m_preview))
        dashed.dashed(outlineOf(value.toObject()), dash);
    const bool dark = view.style.background.red + view.style.background.green + view.style.background.blue < 1.5F;
    const auto line = isCut ? QColor(dark ? 0xff8a80 : 0xc62828) : hasBegun() ? colours.accent : colours.hoverEdge;
    if (auto body = solid.body())
        view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour(line), .width = isCut ? 4.5 : 3.5, .over = true});
    if (auto body = dashed.body())
        view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour(colours.accent), .width = 2, .over = true});
}
