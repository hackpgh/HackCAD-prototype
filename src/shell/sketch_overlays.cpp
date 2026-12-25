#include "sketch_overlays.h"

#include "drawing.h"
#include "interface_scale.h"
#include "project.h"
#include "sketch_command.h"
#include "sketch_geometry.h"
#include "sketch_picks.h"
#include "sketch_shelf.h"
#include "theme.h"
#include "view_modes.h"

#include <QAction>
#include <QApplication>
#include <QDropEvent>
#include <QEvent>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>
#include <utility>

namespace {

constexpr double DASH = 7; ///< As the canvas draws references.

render::Colour colour(const QColor &c) { return {float(c.redF()), float(c.greenF()), float(c.blueF()), 1}; }

} // namespace

SketchOverlays::SketchOverlays(Project &project, SketchPicks &picks, Viewport &viewport, QObject *parent)
    : SketchToolObject(parent), m_project(project), m_picks(picks), m_viewport(viewport), m_card(viewport, viewport.drawsIntoWindow()) {
    connect(&m_card, &OverlayCard::hovered, this, [this](OverlayUse use) { preview(m_asked, use); });
    connect(&m_card, &OverlayCard::left, this, &SketchOverlays::forget);
    connect(&m_card, &OverlayCard::chosen, this, [this](OverlayUse use) {
        const auto sketch = m_asked;
        end();
        take(sketch, use);
        m_viewport.setFocus();
    });
    connect(&m_card, &OverlayCard::closed, this, [this] {
        end();
        m_viewport.setFocus();
    });
    viewport.addLayer(*this, Rank::SketchTools);
    viewport.setAcceptDrops(true);
    viewport.installEventFilter(this);
    m_card.keepClearOf(viewport.corner());
}

QString SketchOverlays::active() const { return !m_asked.isEmpty() ? QString(QUESTION) : m_carried ? QString(MOVE) : QString(); }

QString SketchOverlays::hint() const {
    if (!m_asked.isEmpty())
        return tr("Choose how to use this sketch · Esc adds nothing");
    return tr("Click where the reference goes · R turns it, M mirrors it · Esc leaves it where it was");
}

/** What the core would do with a sketch in the open one; nothing, with the reason said, when it can do neither. */
std::optional<QJsonObject> SketchOverlays::read(const QString &sketch) {
    if (!m_sketch)
        return {};
    const QJsonObject args{{QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("sketch"), sketch}};
    QString problem;
    const auto text = m_project.query(QStringLiteral("sketch_overlay"), QJsonDocument(args).toJson(), &problem);
    const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (text)
        problem = answer[QLatin1String("problem")].toString();
    if (problem.isEmpty())
        return answer;
    emit said(problem);
    return {};
}

bool SketchOverlays::ask(const QString &sketch, const QPoint &at) {
    const auto answer = read(sketch);
    if (!answer)
        return false;
    end();
    m_asked = sketch;
    m_viewport.modes().set(ViewMode::Select);
    m_card.open(*answer, at);
    qApp->installEventFilter(this); // a click anywhere else closes it
    emit changed();
    return true;
}

bool SketchOverlays::take(const QString &sketch, OverlayUse use) {
    forget();
    if (!m_sketch)
        return false;
    const bool isAdd = use == OverlayUse::add;
    const QJsonObject args{{QStringLiteral("feature"), m_sketch->id}, {isAdd ? QStringLiteral("from") : QStringLiteral("sketch"), sketch}};
    if (m_project.execute(commandText(isAdd ? QStringLiteral("add_from_sketch") : QStringLiteral("show_overlay"), args, newId())))
        return true;
    emit said(m_project.problem());
    return false;
}

void SketchOverlays::preview(const QString &sketch, OverlayUse use) {
    const auto answer = read(sketch);
    m_preview.reset();
    if (answer)
        m_preview = Preview{use, (*answer)[use == OverlayUse::add ? QLatin1String("add") : QLatin1String("reference")].toArray()};
    m_viewport.update();
}

void SketchOverlays::forget() {
    if (std::exchange(m_preview, {}))
        m_viewport.update();
}

/** Closes the question and puts down what is carried, and changes nothing in the sketch. */
void SketchOverlays::end() {
    forget();
    m_isPressed = false;
    const bool was = !active().isEmpty();
    if (!std::exchange(m_asked, {}).isEmpty())
        qApp->removeEventFilter(this);
    m_carried.reset();
    m_card.close();
    if (!was)
        return;
    m_viewport.update();
    emit changed();
}

bool SketchOverlays::escape() {
    const bool was = !active().isEmpty();
    end();
    return was;
}

bool SketchOverlays::enter() {
    if (!m_carried)
        return !m_asked.isEmpty(); // Enter answers no question that nobody chose for
    place();
    return true;
}

void SketchOverlays::setSketch(const std::optional<SketchState> &sketch) {
    const bool isOther = !sketch || !m_sketch || sketch->id != m_sketch->id;
    const bool hasChanged = isOther || sketch->entities != m_sketch->entities;
    m_sketch = sketch;
    if (isOther || (hasChanged && !m_asked.isEmpty()) || (m_carried && !m_sketch->overlay(m_carried->overlay)))
        end(); // the question was about the sketch as it was
    holdAgain();
}

/** Finds the held point again after the reference was turned or mirrored under the pointer, or puts it down when the point is gone. */
void SketchOverlays::holdAgain() {
    if (!m_carried)
        return;
    const auto spots = spotsOf(entityOf(m_sketch->entities, m_carried->entity));
    if (m_carried->spot < spots.size())
        m_carried->from = spots[m_carried->spot].place;
    else
        end();
}

bool SketchOverlays::execute(const QString &command, const QString &overlay, QJsonObject args) {
    if (!m_sketch)
        return false;
    args.insert(QStringLiteral("feature"), m_sketch->id);
    args.insert(QStringLiteral("overlay"), overlay);
    if (m_project.execute(commandText(command, args, newId())))
        return true;
    emit said(m_project.problem());
    return false;
}

void SketchOverlays::copy(const QString &overlay) { execute(QStringLiteral("copy_overlay"), overlay); }

void SketchOverlays::remove(const QString &overlay) { execute(QStringLiteral("remove_overlay"), overlay); }

void SketchOverlays::setHidden(const QString &overlay, bool hidden) {
    execute(QStringLiteral("hide_overlay"), overlay, {{QStringLiteral("hidden"), hidden}});
}

void SketchOverlays::turn(const QString &overlay) {
    if (const auto *one = m_sketch ? m_sketch->overlay(overlay) : nullptr)
        execute(QStringLiteral("place_overlay"), overlay, {{QStringLiteral("rotation"), (one->rotation + 1) % 4}});
}

/** Left becomes right as it is seen now: a mirror after a turn is the same as the opposite turn after a mirror. */
void SketchOverlays::mirror(const QString &overlay) {
    if (const auto *one = m_sketch ? m_sketch->overlay(overlay) : nullptr)
        execute(QStringLiteral("place_overlay"), overlay,
                {{QStringLiteral("rotation"), (4 - one->rotation) % 4}, {QStringLiteral("mirrored"), !one->mirrored}});
}

void SketchOverlays::addSelected(QMenu &menu, const QPointF &at) {
    if (!m_sketch)
        return;
    QString overlay;
    QStringList lines;
    for (const auto &item : m_picks.items())
        if (const auto of = overlayOf(entityOf(m_sketch->entities, item.entity)); !of.isEmpty() && (overlay.isEmpty() || of == overlay)) {
            overlay = of;
            if (!lines.contains(item.entity))
                lines << item.entity;
        }
    if (overlay.isEmpty())
        return;
    menu.addSeparator();
    addTo(menu, overlay, lines, at);
}

void SketchOverlays::addTo(QMenu &menu, const QString &overlay, const QStringList &lines, const std::optional<QPointF> &at) {
    const auto *one = m_sketch ? m_sketch->overlay(overlay) : nullptr;
    if (!one)
        return;
    const auto add = [&](const QString &text, const char *name, bool isPossible, auto &&does) {
        auto *action = menu.addAction(text, this, std::forward<decltype(does)>(does));
        action->setObjectName(QLatin1String(name));
        action->setEnabled(isPossible);
    };
    const bool isShown = !one->hidden, canMove = isShown && !one->lost;
    add(tr("Copy into sketch"), "copyOverlay", true, [this, overlay] { copy(overlay); });
    if (!lines.isEmpty())
        add(tr("Copy the selected lines into sketch"), "copyOverlayLines", true, [this, overlay, lines] {
            execute(QStringLiteral("copy_overlay"), overlay, {{QStringLiteral("entities"), QJsonArray::fromStringList(lines)}});
        });
    add(tr("Move reference"), "moveOverlay", canMove, [this, overlay, at] { carry(overlay, at); });
    add(tr("Turn reference 90°"), "turnOverlay", canMove, [this, overlay] { turn(overlay); });
    add(tr("Mirror reference"), "mirrorOverlay", canMove, [this, overlay] { mirror(overlay); });
    add(isShown ? tr("Hide reference") : tr("Show reference"), "hideOverlay", true, [this, overlay, isShown] { setHidden(overlay, isShown); });
    add(tr("Remove reference"), "removeOverlay", true, [this, overlay] { remove(overlay); });
}

void SketchOverlays::carry(const QString &overlay, const std::optional<QPointF> &at) {
    const auto *one = m_sketch ? m_sketch->overlay(overlay) : nullptr;
    if (!one || one->hidden || one->lost)
        return;
    const SketchSight sight(m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place);
    const auto pointer = at ? *at : QPointF(m_viewport.rect().center());
    std::optional<Carried> held;
    double nearest = std::numeric_limits<double>::infinity();
    for (const auto &value : std::as_const(m_sketch->entities)) {
        const auto entity = value.toObject();
        if (overlayOf(entity) != overlay)
            continue;
        const auto spots = spotsOf(entity);
        for (std::size_t i = 0; i < spots.size(); ++i)
            if (const double away = QLineF(sight.seen(spots[i].place), pointer).length(); away < nearest) {
                nearest = away;
                held = Carried{.overlay = overlay, .entity = entity[QLatin1String("id")].toString(), .spot = i, .from = spots[i].place, .to = spots[i].place};
            }
    }
    if (!held)
        return;
    end();
    m_picks.clear();
    m_carried = std::move(held);
    m_viewport.modes().set(ViewMode::Select);
    m_viewport.setFocus();
    m_viewport.update();
    emit changed();
}

/** Where the held point goes: onto a point of the sketch's own shapes or of another reference that is near, else under the pointer. */
render::Vec2 SketchOverlays::carriedTo(const QPointF &at) const {
    const SketchSight sight(m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place);
    double nearest = scaled(REACH);
    std::optional<render::Vec2> to;
    const auto take = [&](const render::Vec2 &point) {
        if (const double away = QLineF(sight.seen(point), at).length(); away <= nearest) {
            nearest = away;
            to = point;
        }
    };
    take(m_sketch->originAt());
    for (const auto &value : std::as_const(m_sketch->entities))
        if (const auto entity = value.toObject(); overlayOf(entity) != m_carried->overlay)
            for (const auto &spot : spotsOf(entity))
                take(spot.place);
    return to ? *to : sight.under(at).value_or(m_carried->to);
}

bool SketchOverlays::place() {
    const auto *one = m_carried ? m_sketch->overlay(m_carried->overlay) : nullptr;
    if (!one)
        return false;
    const auto carried = *m_carried;
    const auto shift = one->shift + carried.to - carried.from;
    end();
    return execute(QStringLiteral("place_overlay"), carried.overlay, {{QStringLiteral("shift"), writePoint(shift)}});
}

void SketchOverlays::hover(const std::optional<QPointF> &at) {
    if (!m_carried || !m_sketch || !at || !isShown() || m_viewport.isOnCorner(*at))
        return;
    m_carried->to = carriedTo(*at);
    m_viewport.update();
}

bool SketchOverlays::press(const QMouseEvent &event, bool) {
    if (active().isEmpty() || event.button() != Qt::LeftButton || m_viewport.modes().isOn() || m_viewport.isOnCorner(event.position()))
        return false;
    if (!m_asked.isEmpty()) {
        end(); // I2: a click elsewhere, which does nothing else
    } else if (m_sketch) {
        m_isPressed = true;
        m_carried->to = carriedTo(event.position());
    }
    return true;
}

bool SketchOverlays::release(const QMouseEvent &) {
    if (std::exchange(m_isPressed, false))
        place();
    return true;
}

bool SketchOverlays::key(QKeyEvent &event) {
    const bool isTurn = event.key() == Qt::Key_R, isMirror = event.key() == Qt::Key_M;
    if (!m_carried || event.type() == QEvent::KeyRelease || event.modifiers() != Qt::NoModifier || !(isTurn || isMirror))
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress && !event.isAutoRepeat()) {
        const auto overlay = m_carried->overlay;
        isTurn ? turn(overlay) : mirror(overlay);
    }
    return true;
}

void SketchOverlays::draw(render::View &view, const ViewColours &colours) {
    if (!m_sketch || !isShown())
        return;
    const double pixel = view.camera.pixel(m_sketch->place.origin, view.size) * view.scale;
    const auto show = [&](const QJsonArray &entities, bool isReference, bool isHelp, const render::Vec2 &by, const QString &overlay = {}) {
        render::Drawing drawing(m_sketch->place);
        for (const auto &value : entities) {
            const auto entity = value.toObject();
            if ((!overlay.isEmpty() && overlayOf(entity) != overlay) || (!isReference && entity[QLatin1String("construction")].toBool() != isHelp))
                continue;
            auto line = outlineOf(entity);
            for (auto &point : line)
                point = point + by;
            if (line.size() < 2)
                continue;
            isReference || isHelp ? drawing.dashed(line, DASH * pixel) : drawing.line(line);
        }
        if (!drawing.empty())
            view.layers.push_back({.body = drawing.body(), .fill = {}, .line = colour(isReference ? colours.overlay : colours.sketchFree),
                                   .width = isHelp ? 1.25 : 2, .over = true});
    };
    if (m_preview) {
        show(m_preview->entities, m_preview->use == OverlayUse::reference, false, {});
        if (m_preview->use == OverlayUse::add)
            show(m_preview->entities, false, true, {});
    }
    if (m_carried)
        show(m_sketch->entities, true, false, m_carried->to - m_carried->from, m_carried->overlay);
}

bool SketchOverlays::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (type == QEvent::MouseButtonPress && !m_asked.isEmpty()) {
        const auto *widget = qobject_cast<QWidget *>(watched);
        if (widget && widget != &m_viewport && widget != &m_card && !m_card.isAncestorOf(widget))
            end();
        return false;
    }
    if (watched != &m_viewport || (type != QEvent::DragEnter && type != QEvent::DragMove && type != QEvent::Drop))
        return QObject::eventFilter(watched, event);
    auto &drop = *static_cast<QDropEvent *>(event); // the base of all three
    const auto sketch = SketchShelf::sketchIn(*drop.mimeData());
    if (sketch.isEmpty())
        return QObject::eventFilter(watched, event);
    if (!m_sketch || sketch == m_sketch->id || !(drop.possibleActions() & Qt::CopyAction)) {
        drop.ignore();
        return true;
    }
    drop.setDropAction(Qt::CopyAction);
    drop.accept();
    if (type == QEvent::Drop)
        ask(sketch, drop.position().toPoint());
    return true;
}
