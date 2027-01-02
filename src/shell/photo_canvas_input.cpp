/**
 * @file
 * What the mouse and the keys do on the photo of a board.
 */
#include "photo_canvas.h"

#include "interface_scale.h"

#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace {

constexpr double REACH = 9;       ///< Pixels at 100 % around a handle that take hold of it.
constexpr double CLICK = 4;       ///< Pixels at 100 % that a click may move.
constexpr double CLOSEST = 24;    ///< Pixels of the view for one of the photo.
constexpr double FARTHEST = 0.02;
constexpr double STEP = 1.1;      ///< By which a key makes a hole or a port larger.
constexpr double KEY_ZOOM = 1.25;
constexpr double LEAST = 2;       ///< Pixels of the photo: the smallest hole and the smallest port.

QPointF boxCorner(const QPointF &from, const QPointF &to, int corner) { return {corner % 2 ? to.x() : from.x(), corner / 2 ? to.y() : from.y()}; }

} // namespace

void PhotoCanvas::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    update();
}

void PhotoCanvas::zoomAt(const QPointF &view, double times) {
    if (!hasPhoto())
        return;
    const auto under = toPhoto(view);
    m_zoom = std::clamp(pixelsPerPhotoPixel() * times, FARTHEST, CLOSEST);
    m_middle += under - toPhoto(view);
    update();
}

void PhotoCanvas::wheelEvent(QWheelEvent *event) {
    const double turn = event->angleDelta().y() != 0 ? event->angleDelta().y() : event->pixelDelta().y();
    zoomAt(event->position(), std::pow(1.0015, turn));
    event->accept();
}

// What there is to take hold of --------------------------------------------------------------------------------------------------------

/** What lies under the pointer, small things before large ones and the chosen one before the others. */
std::optional<PhotoCanvas::Handle> PhotoCanvas::handleAt(const QPointF &view) const {
    const double reach = scaled(REACH);
    const auto away = [&](const QPointF &photo) { return QLineF(toView(photo), view).length(); };
    std::optional<Handle> nearest;
    double least = reach;
    const auto tryPoint = [&](const QPointF &photo, const Handle &handle) {
        if (const double distance = away(photo) - (handle == m_chosen ? 1 : 0); distance < least) {
            least = distance;
            nearest = handle;
        }
    };
    if (m_from)
        tryPoint(*m_from, {.kind = Handle::RulerFrom});
    if (m_to)
        tryPoint(*m_to, {.kind = Handle::RulerTo});
    for (int i = 0; i < m_corners.size(); ++i)
        tryPoint(m_corners[i], {.kind = Handle::Corner, .index = i});
    if (m_chosen.kind == Handle::WholePort || m_chosen.kind == Handle::PortCorner) // only the chosen one shows its corners
        for (int corner = 0; corner < 4; ++corner)
            tryPoint(boxCorner(m_ports[m_chosen.index].from, m_ports[m_chosen.index].to, corner), {.kind = Handle::PortCorner, .index = m_chosen.index, .corner = corner});
    if (nearest)
        return nearest;
    for (int i = 0; i < m_holes.size(); ++i) {
        const double r = m_holes[i].diameter / 2 * pixelsPerPhotoPixel(), distance = away(m_holes[i].at);
        if (std::abs(distance - r) <= reach && distance > r * 0.6)
            return Handle{.kind = Handle::HoleRim, .index = i};
        if (distance < std::max(r, reach))
            return Handle{.kind = Handle::HoleMiddle, .index = i};
    }
    for (int i = 0; i < m_ports.size(); ++i)
        if (QRectF(toView(m_ports[i].from), toView(m_ports[i].to)).normalized().contains(view))
            return Handle{.kind = Handle::WholePort, .index = i};
    return std::nullopt;
}

/** The point that a handle moves; none for a rim or a port. */
QPointF *PhotoCanvas::pointOf(const Handle &handle) {
    switch (handle.kind) {
    case Handle::RulerFrom:
        return m_from ? &*m_from : nullptr;
    case Handle::RulerTo:
        return m_to ? &*m_to : nullptr;
    case Handle::Corner:
        return &m_corners[handle.index];
    case Handle::HoleMiddle:
        return &m_holes[handle.index].at;
    default:
        return nullptr;
    }
}

void PhotoCanvas::moveTo(const Handle &handle, const QPointF &photo) {
    const auto to = clamped(photo);
    if (auto *point = pointOf(handle)) {
        *point = to;
    } else if (handle.kind == Handle::HoleRim) {
        auto &hole = m_holes[handle.index];
        hole.diameter = std::max(2 * QLineF(hole.at, to).length(), LEAST);
        m_usualHole = hole.diameter;
    } else if (handle.kind == Handle::WholePort) {
        auto &port = m_ports[handle.index];
        const auto size = port.to - port.from;
        const QRectF room(QPointF(0, 0), QPointF(m_photo.width(), m_photo.height()));
        QRectF box = QRectF(photo, photo + size).normalized();
        box.moveTo(std::clamp(box.left(), 0.0, std::max(0.0, room.right() - box.width())), std::clamp(box.top(), 0.0, std::max(0.0, room.bottom() - box.height())));
        port = {.from = box.topLeft(), .to = box.bottomRight()};
    } else if (handle.kind == Handle::PortCorner) {
        auto &port = m_ports[handle.index];
        (handle.corner % 2 ? port.to : port.from).setX(to.x());
        (handle.corner / 2 ? port.to : port.from).setY(to.y());
    }
}

/** Puts there what the tool is for, and takes hold of it. */
void PhotoCanvas::place(const QPointF &photo) {
    const auto at = clamped(photo);
    Handle made;
    if (m_tool == Tool::Ruler && !hasRuler()) {
        if (!m_from)
            m_from = at;
        m_to = at;
        made = {.kind = Handle::RulerTo};
    } else if (m_tool == Tool::Outline && m_corners.size() < 4) {
        m_corners.append(at);
        made = {.kind = Handle::Corner, .index = corners() - 1};
    } else if (m_tool == Tool::Hole) {
        m_holes.append({.at = at, .diameter = std::max(m_usualHole > 0 ? m_usualHole : m_photo.width() / 40.0, LEAST)});
        made = {.kind = Handle::HoleRim, .index = holes() - 1};
    } else if (m_tool == Tool::Port) {
        m_ports.append({.from = at, .to = at});
        made = {.kind = Handle::PortCorner, .index = ports() - 1, .corner = 3};
    } else {
        return;
    }
    choose(made);
    m_dragged = made;
    m_isNew = true;
}

// The mouse ----------------------------------------------------------------------------------------------------------------------------

void PhotoCanvas::mousePressEvent(QMouseEvent *event) {
    if (!hasPhoto())
        return;
    m_pressed = m_last = event->position();
    m_isNew = m_isMoved = m_pans = false;
    m_dragged.reset();
    if (event->button() != Qt::LeftButton) {
        m_pans = true;
        return;
    }
    const auto photo = toPhoto(event->position());
    if (const auto handle = handleAt(event->position())) {
        choose(*handle);
        m_dragged = handle;
        const auto *point = pointOf(*handle);
        m_grip = point ? *point - photo
               : handle->kind == Handle::WholePort  ? m_ports[handle->index].from - photo
               : handle->kind == Handle::PortCorner ? boxCorner(m_ports[handle->index].from, m_ports[handle->index].to, handle->corner) - photo
                                                    : QPointF();
        return;
    }
    m_grip = {};
    if (QRectF(QPointF(0, 0), QSizeF(m_photo.size())).contains(photo))
        place(photo);
    m_pans = !m_dragged;
    update();
}

void PhotoCanvas::mouseMoveEvent(QMouseEvent *event) {
    const auto at = event->position();
    if (event->buttons() == Qt::NoButton) {
        setCursor(hasPhoto() && handleAt(at) ? Qt::SizeAllCursor : hasPhoto() ? Qt::CrossCursor : Qt::ArrowCursor);
        return;
    }
    m_isMoved = m_isMoved || QLineF(m_pressed, at).length() > scaled(CLICK);
    if (m_pans) {
        const double zoom = pixelsPerPhotoPixel(); // before it is changed
        m_zoom = zoom;
        m_middle -= (at - m_last) / zoom;
        update();
    } else if (m_dragged && m_isMoved) {
        moveTo(*m_dragged, toPhoto(at) + m_grip);
        update();
        emit edited();
    }
    m_last = at;
}

void PhotoCanvas::mouseReleaseEvent(QMouseEvent * /*event*/) {
    const auto dragged = std::exchange(m_dragged, std::nullopt);
    const bool isNew = std::exchange(m_isNew, false);
    m_pans = false;
    if (!dragged || (!isNew && !m_isMoved))
        return;
    if (dragged->kind == Handle::RulerTo && m_from && m_to && QLineF(toView(*m_from), toView(*m_to)).length() <= scaled(CLICK)) {
        m_to.reset(); // a click: the next one is the other end
        choose({.kind = Handle::RulerFrom});
    } else if (dragged->kind == Handle::PortCorner) {
        auto &port = m_ports[dragged->index];
        auto box = QRectF(port.from, port.to).normalized();
        if (box.width() < LEAST || box.height() < LEAST) { // a click: a port of a usual size to be dragged into shape
            const QPointF half(m_photo.width() / 24.0, m_photo.width() / 32.0);
            box = QRectF(clamped(box.center() - half), clamped(box.center() + half));
        }
        port = {.from = box.topLeft(), .to = box.bottomRight()};
        choose({.kind = Handle::WholePort, .index = dragged->index});
    } else if (dragged->kind == Handle::HoleRim) {
        choose({.kind = Handle::HoleMiddle, .index = dragged->index});
    }
    update();
    emit edited();
}

// The keys -----------------------------------------------------------------------------------------------------------------------------

QList<PhotoCanvas::Handle> PhotoCanvas::all() const {
    QList<Handle> all;
    if (m_from)
        all.append({.kind = Handle::RulerFrom});
    if (m_to)
        all.append({.kind = Handle::RulerTo});
    for (int i = 0; i < corners(); ++i)
        all.append({.kind = Handle::Corner, .index = i});
    for (int i = 0; i < holes(); ++i)
        all.append({.kind = Handle::HoleMiddle, .index = i});
    for (int i = 0; i < ports(); ++i)
        all.append({.kind = Handle::WholePort, .index = i});
    return all;
}

void PhotoCanvas::choose(const Handle &handle) {
    m_chosen = handle;
    describe();
    update();
}

void PhotoCanvas::chooseNext(int way) {
    const auto things = all();
    if (things.isEmpty())
        return;
    const auto at = things.indexOf(m_chosen);
    choose(things[at < 0 ? (way > 0 ? 0 : things.size() - 1) : (at + way + things.size()) % things.size()]);
}

void PhotoCanvas::placeInMiddle() {
    const auto middle = clamped(toPhoto(QPointF(width(), height()) / 2));
    if (m_tool == Tool::Ruler && !m_from) { // both ends, to be moved apart
        const QPointF half(m_photo.width() / 4.0, 0);
        m_from = clamped(middle - half);
        m_to = clamped(middle + half);
        choose({.kind = Handle::RulerFrom});
    } else {
        place(middle);
        if (!m_dragged)
            return;
        m_isMoved = true;
        mouseReleaseEvent(nullptr); // as a click there
        return;
    }
    emit edited();
}

void PhotoCanvas::resizeChosen(double times) {
    if (m_chosen.kind == Handle::HoleMiddle) {
        auto &hole = m_holes[m_chosen.index];
        hole.diameter = m_usualHole = std::clamp(hole.diameter * times, LEAST, double(m_photo.width()));
    } else {
        auto &port = m_ports[m_chosen.index];
        const auto middle = (port.from + port.to) / 2;
        auto half = (port.to - port.from) / 2 * times;
        half = {std::max(half.x(), LEAST / 2), std::max(half.y(), LEAST / 2)};
        port = {.from = clamped(middle - half), .to = clamped(middle + half)};
    }
}

void PhotoCanvas::removeChosen() {
    const auto gone = std::exchange(m_chosen, {});
    if (gone.kind == Handle::RulerFrom || gone.kind == Handle::RulerTo) {
        m_from.reset();
        m_to.reset();
    } else if (gone.kind == Handle::Corner) {
        m_corners.removeAt(gone.index);
    } else if (gone.kind == Handle::HoleMiddle || gone.kind == Handle::HoleRim) {
        m_holes.removeAt(gone.index);
    } else if (gone.kind != Handle::None) {
        m_ports.removeAt(gone.index);
    }
    describe();
}

bool PhotoCanvas::pressKey(const QKeyEvent &event) {
    const int key = event.key();
    if (key == Qt::Key_Space) {
        placeInMiddle();
        return true;
    }
    if (key == Qt::Key_PageDown || key == Qt::Key_PageUp) {
        chooseNext(key == Qt::Key_PageDown ? 1 : -1);
        return true;
    }
    const bool isLarger = key == Qt::Key_Plus || key == Qt::Key_Equal, isSmaller = key == Qt::Key_Minus;
    const bool hasSize = m_chosen.kind == Handle::HoleMiddle || m_chosen.kind == Handle::WholePort;
    if ((isLarger || isSmaller) && !hasSize) {
        zoom(isLarger ? KEY_ZOOM : 1 / KEY_ZOOM);
        return true;
    }
    if (m_chosen.kind == Handle::None)
        return false;
    const double step = event.modifiers().testFlag(Qt::ShiftModifier) ? 10 : 1;
    const QPointF way(key == Qt::Key_Left ? -step : key == Qt::Key_Right ? step : 0, key == Qt::Key_Up ? -step : key == Qt::Key_Down ? step : 0);
    if (!way.isNull()) {
        const auto *point = pointOf(m_chosen);
        const auto from = point ? *point : m_ports[m_chosen.index].from;
        moveTo(m_chosen, from + way);
    } else if (isLarger || isSmaller) {
        resizeChosen(isLarger ? STEP : 1 / STEP);
    } else if (key == Qt::Key_Delete || key == Qt::Key_Backspace) {
        removeChosen();
    } else {
        return false;
    }
    update();
    emit edited();
    return true;
}

void PhotoCanvas::keyPressEvent(QKeyEvent *event) {
    if (!hasPhoto() || m_dragged || !pressKey(*event))
        QWidget::keyPressEvent(event);
}

void PhotoCanvas::focusInEvent(QFocusEvent *event) {
    QWidget::focusInEvent(event);
    update();
}

void PhotoCanvas::focusOutEvent(QFocusEvent *event) {
    QWidget::focusOutEvent(event);
    update();
}

/** What a screen reader says: what is chosen, and what the keys do. */
void PhotoCanvas::describe() {
    if (!hasPhoto()) {
        setAccessibleDescription(emptyWords());
        return;
    }
    QString chosen;
    switch (m_chosen.kind) {
    case Handle::RulerFrom:
        chosen = tr("First end of the ruler line.");
        break;
    case Handle::RulerTo:
        chosen = tr("Second end of the ruler line.");
        break;
    case Handle::Corner:
        chosen = tr("Corner %1 of 4.").arg(m_chosen.index + 1);
        break;
    case Handle::HoleMiddle:
    case Handle::HoleRim:
        chosen = tr("Hole %1 of %2.").arg(m_chosen.index + 1).arg(holes());
        break;
    case Handle::WholePort:
    case Handle::PortCorner:
        chosen = tr("Port %1 of %2.").arg(m_chosen.index + 1).arg(ports());
        break;
    case Handle::None:
        break;
    }
    const auto keys = tr("Space places a mark in the middle, the arrow keys move it, plus and minus change its size, Page Up and Page Down choose another, Delete removes it.");
    setAccessibleDescription(chosen.isEmpty() ? keys : chosen + u' ' + keys);
}
