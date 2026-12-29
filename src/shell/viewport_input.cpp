#include "viewport.h"

#include "interface_scale.h"
#include "screen_part.h"

#include <QApplication>
#include <QLineF>
#include <QMouseEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace {

using namespace viewport_names;

constexpr double DEGREES = 0.4;       // per pixel of an orbit
constexpr double ZOOM_PER_STEP = 1.2; // of the mouse wheel
constexpr double TURN_PER_STEP = 15;  // degrees
constexpr double PAN_PER_STEP = 0.1;  // of the height of the view
constexpr double STILL = 4;           // pixels that a hand may shake during a click on the axis widget

Vec2 vec(const QPointF &p) { return {p.x(), p.y()}; }

/** Whether the system gives a two-finger drag as such. Elsewhere a trackpad looks like a wheel. */
bool isTwoFingerDrag(const QWheelEvent &event) { return event.phase() != Qt::NoScrollPhase; }

/** The steps of the wheel on the axis that moved: some systems turn the wheel sideways while Shift or Alt is held. */
double stepsOf(const QPointF &angle) { return (std::abs(angle.y()) >= std::abs(angle.x()) ? angle.y() : angle.x()) / 120; }

} // namespace

/** Whether a press at a place is for the view cube or the axis widget, or for the buttons under it. */
bool Viewport::isOnCorner(const QPointF &at) const { return m_corner->isVisibleTo(this) && m_corner->contains(m_corner->mapFromParent(at)); }

/** Whether a click at a place goes on where the last one was: the hand may shake, but the model is seen as it was. */
bool Viewport::isAtLastClick(const QPointF &at) const {
    return m_clicks.count > 0 && m_clicks.camera == m_camera && QLineF(m_clicks.at, at).length() <= scaled(STILL);
}

std::vector<render::Hit> Viewport::hitsAt(const QPointF &at) const {
    const double reach = scaled(render::Scene::REACH);
    if (!m_seen.all) {
        const auto hit = scene().pick(m_camera, viewSize(), vec(at), reach);
        return hit ? std::vector{*hit} : std::vector<render::Hit>{};
    }
    auto hits = scene().pick_all(m_camera, viewSize(), vec(at), reach);
    if (!m_ownScene || !m_unitOf)
        return hits;
    std::set<QString> met; // of one thing only the first that is hit
    std::erase_if(hits, [&](const render::Hit &hit) {
        const auto unit = m_unitOf(hit.item.body);
        return unit.isEmpty() || !met.insert(unit).second;
    });
    return hits;
}

std::optional<render::Hit> Viewport::pickAt(const QPointF &at) const {
    const auto hits = hitsAt(at);
    if (hits.empty())
        return std::nullopt;
    return hits[isAtLastClick(at) ? m_clicks.count % hits.size() : 0];
}

void Viewport::goBehind(const QPointF &at) {
    if (!m_seen.all)
        return;
    if (isAtLastClick(at))
        ++m_clicks.count;
    else
        m_clicks = {.at = at, .camera = m_camera, .count = 1};
}

void Viewport::goBack() {
    if (m_clicks.count > 0)
        --m_clicks.count;
}

/** Highlights what is under a place, or nothing. */
void Viewport::hoverAt(const std::optional<QPointF> &at) {
    m_corner->hover(at ? std::optional(m_corner->mapFromParent(*at)) : std::nullopt);
    showPointer();
    const auto place = at && !isOnCorner(*at) && !m_modes->isOn() ? at : std::nullopt;
    if (!place || !isAtLastClick(*place))
        m_clicks = {}; // clicks elsewhere begin with what is in front
    m_hit = place && !m_layers.coversModel() ? pickAt(*place) : std::nullopt;
    m_layers.hover(place);
    const auto now = m_hit ? std::optional(m_hit->item) : std::nullopt;
    if (now == m_hovered)
        return;
    m_hovered = now;
    emit hoverChanged();
    update();
}

/** Begins or ends what a button does: a drag that is going on stops, and nothing is lit. */
void Viewport::modeChanged() {
    if (std::exchange(m_drag, Drag::None) == Drag::Box)
        update(); // without the box
    hoverAt(std::nullopt);
}

/** Shows by the pointer what a drag from here does. */
void Viewport::showPointer() {
    const bool drags = m_drag == Drag::Pan || m_drag == Drag::Orbit;
    if (!m_modes->isOn() || (!drags && m_corner->isHovered()))
        return unsetCursor();
    if (m_drag == Drag::Pan)
        setCursor(Qt::ClosedHandCursor);
    else if (m_drag == Drag::Orbit || m_modes->mode() == ViewMode::Orbit)
        setCursor(ViewModes::orbitCursor());
    else
        setCursor(Qt::OpenHandCursor);
}

/** Starts what the pointer does from the place where the button was pressed. */
void Viewport::startDrag(Drag drag) {
    m_corner->row().cancel(); // a button that another mouse button holds
    m_drag = drag;
    m_last = m_pressed;
    if (drag == Drag::Orbit || drag == Drag::Pan) {
        m_turn.stop();
        m_pivot = pivotAt(m_pressed);
    }
    hoverAt(std::nullopt);
}

/** Begins what a press on something in the corner does; false when there is nothing at that place. */
bool Viewport::pressCorner(const QPointF &at) {
    if (!isOnCorner(at))
        return false;
    hoverAt(at);
    if (m_corner->row().press(m_corner->row().mapFrom(this, at))) {
        m_drag = Drag::Button;
        return true;
    }
    m_drag = m_corner->shown() == CornerWidget::Axes ? Drag::Ball : Drag::None;
    const auto direction = m_corner->directionAt(m_corner->mapFromParent(at));
    if (!direction)
        return true;
    for (int i = 0; i < 7; ++i) {
        const auto standard = render::direction(StandardView(i));
        if (standard.azimuth == direction->azimuth && standard.elevation == direction->elevation) {
            turnTo(StandardView(i));
            return true;
        }
    }
    turnTo(*direction); // a corner
    return true;
}

void Viewport::mousePressEvent(QMouseEvent *event) {
    m_pressed = m_last = event->position();
    const auto middle = middleDragMove(event->modifiers(), m_navigation) == CameraMove::Pan ? Drag::Pan : Drag::Orbit;
    if (event->button() == Qt::MiddleButton) {
        startDrag(middle);
    } else if (event->button() == Qt::LeftButton) {
        if (pressCorner(m_pressed))
            return;
        const bool alt = event->modifiers().testFlag(Qt::AltModifier);
        if (m_modes->isOn()) // there are no clicks then, so the drag begins at once
            return startDrag(alt || m_modes->mode() == ViewMode::Pan ? Drag::Pan : Drag::Orbit);
        hoverAt(m_pressed); // so that what is selected is what is lit
        m_drag = Drag::Click; // Option pans, also with Shift; Shift draws a box; a plain drag orbits
        m_clickBecomes = alt ? Drag::Pan : event->modifiers().testFlag(Qt::ShiftModifier) ? Drag::Box : Drag::Orbit;
    } else {
        QWidget::mousePressEvent(event);
    }
}

void Viewport::mouseMoveEvent(QMouseEvent *event) {
    const auto at = event->position();
    if (m_drag == Drag::Click && (at - m_pressed).manhattanLength() >= QApplication::startDragDistance())
        startDrag(m_clickBecomes);
    if (m_drag == Drag::Ball && QLineF(m_pressed, at).length() >= STILL) {
        m_holdsRim = m_corner->axes().isRim(m_corner->axes().mapFrom(this, m_pressed));
        m_drag = Drag::Roll; // from the place of the press, so that nothing of the way is lost
        m_turn.stop();
    }
    const auto &axes = m_corner->axes();
    const auto onAxes = [&](const QPointF &place) { return axes.mapFrom(this, place); };
    switch (m_drag) {
    case Drag::None:
        hoverAt(at);
        break;
    case Drag::Orbit:
        m_untouched = false;
        m_turn.orbit(m_pivot, (m_last.x() - at.x()) * DEGREES, (at.y() - m_last.y()) * DEGREES);
        break;
    case Drag::Pan:
        m_camera.pan(m_pivot, vec(m_last), vec(at), viewSize());
        m_untouched = false;
        cameraMoved();
        break;
    case Drag::Roll:
        m_camera.roll_ball(AxisWidget::onBall(onAxes(m_last)), AxisWidget::onBall(onAxes(at)), m_holdsRim, m_camera.centre);
        m_untouched = false;
        cameraMoved();
        break;
    case Drag::Button:
        m_corner->row().drag(m_corner->row().mapFrom(this, at));
        break;
    case Drag::Click:
        break;
    case Drag::Ball:
        return; // m_last stays at the press
    case Drag::Box:
        update();
        break;
    }
    m_last = at;
}

void Viewport::mouseReleaseEvent(QMouseEvent *event) {
    const auto drag = std::exchange(m_drag, Drag::None);
    const auto at = event->position();
    const bool shift = event->modifiers().testFlag(Qt::ShiftModifier);
    const auto select = [&](const std::vector<Item> &items) {
        if (shift)
            m_selection.toggle(items);
        else
            m_selection.set(items);
    };
    if (drag == Drag::Click && !m_layers.click(m_pressed)) {
        m_clicked = m_hit;
        if (m_hovered)
            select({*m_hovered});
        else if (!shift && !m_layers.keepsSelection())
            m_selection.clear();
        goBehind(m_pressed);
    }
    if (drag == Drag::Button)
        m_corner->row().release(m_corner->row().mapFrom(this, at));
    if (drag == Drag::Ball) {
        if (const auto view = m_corner->axes().ballAt(m_corner->axes().mapFrom(this, m_pressed)))
            turnTo(*view);
    }
    if (drag == Drag::Box) {
        const render::Rectangle area{{std::min(m_pressed.x(), at.x()), std::min(m_pressed.y(), at.y())},
                                     {std::max(m_pressed.x(), at.x()), std::max(m_pressed.y(), at.y())}};
        const bool crosses = at.x() < m_pressed.x();
        if (!m_layers.box(area, crosses) && !m_layers.coversModel()) {
            const auto items = scene().inside(m_camera, viewSize(), area, crosses);
            if (!items.empty() || !m_layers.keepsSelection())
                m_selection.set(items); // Shift draws the box, so it replaces the selection
        }
        update(); // without the box
    }
    hoverAt(at);
}

void Viewport::mouseDoubleClickEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton || m_modes->isOn() || isOnCorner(event->position()))
        return mousePressEvent(event); // quick clicks in the corner all count, and so do quick drags
    m_drag = Drag::None; // the release that follows selects nothing
    goBack();
    hoverAt(event->position());
    if (!m_hovered)
        return;
    std::vector<Item> items{*m_hovered};
    if (m_hovered->kind == Kind::edge)
        items = scene().chain(*m_hovered);
    if (m_hovered->kind == Kind::face)
        items = {{m_hovered->body, Kind::body, 0}};
    m_selection.set(std::move(items));
    goBehind(event->position());
}

void Viewport::leaveEvent(QEvent *) { hoverAt(std::nullopt); }

/** Zooms so that what is under a place stays there. */
void Viewport::zoomAt(const QPointF &at, double factor) {
    m_turn.stop();
    m_untouched = false;
    m_camera.zoom(scene().surface(m_camera, viewSize(), vec(at)).value_or(m_camera.unproject(vec(at), m_camera.centre, viewSize())), factor);
    cameraMoved();
}

void Viewport::wheelEvent(QWheelEvent *event) {
    event->accept();
    const bool fingers = isTwoFingerDrag(*event);
    const auto phase = event->phase();
    // One gesture does one thing until it has run out, whatever happens to the keys meanwhile. Qt may tell the end of the touch
    // before the momentum.
    if (!fingers || phase == Qt::ScrollBegin || (m_scrollEnded && phase != Qt::ScrollMomentum)) {
        m_scrollMove = scrollMove(event->modifiers());
        m_scrollPlain = m_scrollMove == CameraMove::Zoom;
        m_scrollPivot.reset();
    }
    m_scrollEnded = !fingers || phase == Qt::ScrollEnd;

    const auto at = event->position();
    const QPointF angle = event->angleDelta();
    const QPointF pixels = event->hasPixelDelta() ? QPointF(event->pixelDelta()) : angle / 2;
    if (angle.isNull() && pixels.isNull())
        return; // a gesture begins or ends
    if (m_scrollPlain) { // with no key held, up or down zooms and sideways pans: a wheel step by step, two fingers by how they begin
        m_scrollMove = plainScrollMove(angle.x(), angle.y());
        m_scrollPlain = !fingers;
    }
    if (m_scrollMove == CameraMove::Zoom) {
        zoomAt(at, std::pow(ZOOM_PER_STEP, angle.y() / 120));
        return hoverAt(at);
    }
    m_untouched = false;
    if (m_scrollMove == CameraMove::Pan)
        m_turn.stop();
    if (!m_scrollPivot)
        m_scrollPivot = pivotAt(at);
    const auto step = m_scrollPlain ? QPointF(angle.x() / 120 * PAN_PER_STEP * width(), 0) : angle / 120 * PAN_PER_STEP * height();
    if (m_scrollMove == CameraMove::Pan)
        m_camera.pan(*m_scrollPivot, vec(at), vec(at + (fingers ? pixels : step)), viewSize());
    else if (fingers)
        m_turn.orbit(*m_scrollPivot, -pixels.x() * DEGREES, pixels.y() * DEGREES);
    else
        m_turn.orbit(*m_scrollPivot, -stepsOf(angle) * TURN_PER_STEP, 0);
    cameraMoved();
    hoverAt(at);
    if (m_drag == Drag::None && event->modifiers().testFlag(Qt::AltModifier)) {
        // QMenuBar takes the keyboard when Alt is released, unless the mouse was used meanwhile; a wheel does not count for it.
        QMouseEvent used(QEvent::MouseMove, at, event->globalPosition(), Qt::NoButton, Qt::NoButton, event->modifiers());
        QApplication::sendEvent(this, &used);
    }
}

bool Viewport::cancelDrag() {
    if (m_drag != Drag::Box && m_drag != Drag::Click && m_drag != Drag::Ball && m_drag != Drag::Button)
        return false;
    m_corner->row().cancel();
    m_drag = Drag::None;
    update();
    return true;
}

