/**
 * @file
 * The part of BoardPaper that takes the mouse, the wheel and the keys, and finds what is under the pointer.
 */
#include "board_paper.h"
#include "board_paper_shared.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

using namespace Qt::StringLiterals;
using namespace board_drawing;

namespace {

constexpr double REACH = 6;     ///< How far beside a trace or a hole a click still takes it, in pixels.

} // namespace

void BoardPaper::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    if (!m_isMoved)
        fit();
}

void BoardPaper::wheelEvent(QWheelEvent *event) {
    const double turn = event->angleDelta().y() != 0 ? event->angleDelta().y() : event->pixelDelta().y();
    const auto under = toBoard(event->position());
    m_zoom = std::clamp(m_zoom * std::pow(1.0015, turn), LEAST_ZOOM, MOST_ZOOM);
    m_middle += under - toBoard(event->position());
    m_isMoved = true;
    event->accept();
    update();
}

// What is under the pointer ---------------------------------------------------------------------------------------------------------

BoardPaper::Hit BoardPaper::hitAt(const QPointF &at) const {
    const double reach = REACH * pixel();
    if (isProto()) {
        if (const auto lead = m_isUnderside ? std::nullopt : leadAt(at))
            return *lead;
        if (const auto wire = wireAt(at); !wire.isEmpty() || m_isUnderside) // the parts are on the other side
            return {.id = wire};
    }
    // The bends of the selected trace come first, as they are small.
    if (const auto points = pointsOf(trace(m_selected)[u"points"]); points.size() > 2)
        for (int i = 1; i + 1 < points.size(); ++i)
            if (distance(points[i], at) <= reach)
                return {.id = m_selected, .drags = Dragged::Bend, .index = i};
    const auto vias = m_board[u"vias"].toArray();
    for (const auto &via : vias)
        if (distance({via["x"_L1].toDouble(), via["y"_L1].toDouble()}, at) <= via["size"_L1].toDouble() / 2)
            return {.id = via["id"_L1].toString()};
    if (const auto jumper = jumperPadAt(at); !jumper.isEmpty())
        return {.id = jumper};
    const auto holes = m_board[u"holes"].toArray();
    for (const auto &hole : holes)
        if (distance({hole["x"_L1].toDouble(), hole["y"_L1].toDouble()}, at) <= std::max(hole["diameter"_L1].toDouble() / 2, reach))
            return {.id = hole["id"_L1].toString(), .drags = Dragged::Hole};
    const auto traces = m_board[u"traces"].toArray();
    for (const bool top : {isTopActive(), !isTopActive()}) {
        if (!isShown(top ? TopCopper : BottomCopper))
            continue;
        for (const auto &one : traces) {
            if (isTop(one.toObject(), u"layer") != top)
                continue;
            const auto points = pointsOf(one["points"_L1]);
            for (int i = 0; i + 1 < points.size(); ++i)
                if (distance(nearestOn(points[i], points[i + 1], at), at) <= std::max(one["width"_L1].toDouble() / 2, reach / 2))
                    return {.id = one["id"_L1].toString(), .drags = Dragged::Segment, .index = i};
        }
    }
    if (const auto jumper = jumperArcAt(at); !jumper.isEmpty())
        return {.id = jumper};
    if (const auto found = partUnder(at); !found.id.isEmpty())
        return found;
    const auto areas = m_board[u"keep_outs"].toArray();
    for (const auto &area : areas)
        if (pointsOf(area["points"_L1]).containsPoint(at, Qt::OddEvenFill))
            return {.id = area["id"_L1].toString()};
    return {};
}

BoardPaper::Hit BoardPaper::partUnder(const QPointF &at) const {
    const double reach = REACH * pixel();
    const auto parts = m_board[u"parts"].toArray();
    Hit found;
    double least = std::numeric_limits<double>::max(); // the smallest, as a small part may sit over a large one
    for (const auto &one : parts) {
        const auto box = pointsOf(one["outline"_L1]).boundingRect().adjusted(-reach, -reach, reach, reach);
        if (box.contains(at) && box.width() * box.height() < least) {
            least = box.width() * box.height();
            found = {.id = one["part"_L1].toString(), .drags = Dragged::Part};
        }
    }
    return found;
}

/** Pads and vias take a trace at their middle, a trace at its nearest point. */
std::optional<BoardPaper::Copper> BoardPaper::copperAt(const QPointF &at) const {
    const bool top = isTopActive();
    const double reach = REACH * pixel();
    std::optional<Copper> other;
    const auto parts = m_board[u"parts"].toArray();
    for (const auto &part : parts) {
        const auto pads = part["pads"_L1].toArray();
        for (const auto &pad : pads) {
            const auto path = flatPath(pad["copper"_L1]);
            const auto middle = path.boundingRect().center();
            if (!path.contains(at) && distance(middle, at) > reach)
                continue;
            const Copper found{.at = exact(middle), .otherSide = !pad[top ? "top"_L1 : "bottom"_L1].toBool()};
            if (!found.otherSide)
                return found;
            other = found;
        }
    }
    const auto vias = m_board[u"vias"].toArray();
    for (const auto &via : vias)
        if (const QPointF middle(via["x"_L1].toDouble(), via["y"_L1].toDouble()); distance(middle, at) <= std::max(via["size"_L1].toDouble() / 2, reach))
            return Copper{.at = middle};
    if (const auto pad = jumperCopperAt(at))
        return Copper{.at = exact(*pad)};
    const auto traces = m_board[u"traces"].toArray();
    for (const auto &one : traces) {
        if (isTop(one.toObject(), u"layer") != top)
            continue;
        const auto points = pointsOf(one["points"_L1]);
        for (int i = 0; i + 1 < points.size(); ++i)
            if (const auto on = nearestOn(points[i], points[i + 1], at); distance(on, at) <= std::max(one["width"_L1].toDouble() / 2, reach / 2))
                return Copper{.at = exact(on)};
    }
    return other;
}

/** Where the trace goes when the pointer is here: copper first, else the grid; `straight` keeps to steps of 45° from the last bend. */
QPointF BoardPaper::routed(const QPointF &at, bool straight) const {
    if (const auto copper = copperAt(at); copper && !copper->otherSide)
        return copper->at;
    if (!straight || m_route.isEmpty())
        return exact(QPointF(rounded(at.x(), GRID), rounded(at.y(), GRID)));
    const auto from = m_route.last();
    const auto way = at - from;
    const int turn = int(std::lround(std::atan2(way.y(), way.x()) / (M_PI / 4)));
    const double angle = turn * M_PI / 4;
    const QPointF along(std::cos(angle), std::sin(angle));
    return exact(from + rounded(QPointF::dotProduct(way, along), GRID) * along);
}

// trace: R-ELEC-010.C1, UXR-ELEC-003.C1
void BoardPaper::clickRoute(const QPointF &at) {
    const auto copper = copperAt(at);
    if (m_route.isEmpty()) {
        if (!copper) {
            emit told(tr("Start the trace on a pad, a via or another trace."));
            return;
        }
        if (copper->otherSide) {
            emit told(isTopActive() ? tr("This pad is on the bottom copper. Press X to draw there.") : tr("This pad is on the top copper. Press X to draw there."));
            return;
        }
        m_route = {copper->at};
        m_pointer = copper->at;
        ask();
        changed();
        return;
    }
    if (distance(m_route.last(), m_pointer) < 1e-6)
        return;
    if (copper && !copper->otherSide) {
        m_waits = Waits::Finish;
        if (m_previewIsLatest)
            setPreview(m_preview);
        return;
    }
    m_route << m_pointer;
    ask();
    changed();
}

void BoardPaper::startDrag(const Hit &hit, const QPointF &at, const QPoint &pressed) {
    m_drag = {.what = hit.drags, .id = hit.id, .index = hit.index, .from = at, .now = at, .pressed = pressed, .started = false};
    m_preview = {};
}

void BoardPaper::mousePressEvent(QMouseEvent *event) {
    setFocus(Qt::MouseFocusReason);
    const auto at = toBoard(event->position());
    if (m_waits == Waits::Drop || m_waits == Waits::Finish)
        return;
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        if (!isBusy())
            startDrag({.id = {}, .drags = Dragged::View}, event->position(), event->pos());
        else if (event->button() == Qt::RightButton && (isRouting() || isHolding() || isWiring()))
            giveUp();
        return;
    }
    if (event->button() != Qt::LeftButton)
        return;
    if (m_waits == Waits::Board) { // what was dropped is on the board already
        m_drag = {};
        m_waits = Waits::Nothing;
    }
    if (isHolding()) {
        m_pointer = at;
        m_isByKeys = false;
        ask();
        putDown();
        return;
    }
    switch (m_tool) {
    case Tool::Outline:
        m_middle -= at; // the outline is drawn around its middle, which is where the pointer went down
        m_isMoved = true;
        startDrag({.id = {}, .drags = Dragged::Outline}, {}, event->pos());
        break;
    case Tool::KeepOut:
        startDrag({.id = {}, .drags = Dragged::Area}, exact(QPointF(rounded(at.x(), GRID), rounded(at.y(), GRID))), event->pos());
        break;
    case Tool::Hole:
        emit commandWanted(u"add_board_hole"_s, {{u"x"_s, exact(rounded(at.x(), GRID))}, {u"y"_s, exact(rounded(at.y(), GRID))}});
        break;
    case Tool::Route: {
        m_isPinned = false;
        const auto then = routed(at, event->modifiers().testFlag(Qt::ShiftModifier));
        if (then != m_pointer) {
            m_pointer = then;
            if (isRouting())
                ask();
        }
        clickRoute(at);
        break;
    }
    case Tool::Wire:
    case Tool::Bridge:
    case Tool::CutStrip:
        pressLinks(at, event->modifiers().testFlag(Qt::ShiftModifier));
        break;
    case Tool::Opening:
        pressOpening(at);
        break;
    case Tool::Select: {
        const auto hit = hitAt(at);
        select(hit.id);
        if (hit.id.isEmpty())
            emit markPicked(markAt(at));
        if (hit.drags == Dragged::None || m_looksOnly)
            break;
        if (isLinked())
            m_tries = event->pos();
        else
            startDrag(hit, at, event->pos());
        break;
    }
    }
    update();
}

void BoardPaper::mouseMoveEvent(QMouseEvent *event) {
    if (m_waits != Waits::Nothing)
        return;
    if (m_tries) {
        if ((event->pos() - *m_tries).manhattanLength() >= 4) {
            m_tries.reset();
            emit readOnlyTried();
        }
        return;
    }
    const auto at = toBoard(event->position());
    if (m_drag.what == Dragged::View) {
        if (!m_drag.started && (event->pos() - m_drag.pressed).manhattanLength() < 4)
            return;
        m_drag.started = true;
        m_isMoved = true;
        m_middle -= at - toBoard(m_drag.now);
        m_drag.now = event->position();
        update();
        return;
    }
    if (isHolding()) {
        m_pointer = at;
        m_isByKeys = false;
        ask();
        update();
        return;
    }
    if (isRouting() && m_isPinned)
        return;
    if (isRouting()) {
        m_pointer = routed(at, event->modifiers().testFlag(Qt::ShiftModifier));
        ask();
        update();
        return;
    }
    if (m_drag.what == Dragged::None) {
        if (isProto())
            hoverHoles(at);
        else if (m_tool == Tool::Opening)
            lightOpening(openingAt(at), false);
        if (isWiring() || m_isTrailing) {
            m_pointer = at;
            if (m_isTrailing)
                trailTo(at);
            update();
        }
        return;
    }
    if (!m_drag.started && (event->pos() - m_drag.pressed).manhattanLength() < 4)
        return;
    m_drag.started = true;
    if (m_drag.what == Dragged::Outline) {
        m_drag.now = at;
        emit outlineDragged(std::max(1.0, std::round(2 * std::abs(at.x()))), std::max(1.0, std::round(2 * std::abs(at.y()))));
        return;
    }
    if (m_drag.what == Dragged::Area) {
        m_drag.now = exact(QPointF(rounded(at.x(), GRID), rounded(at.y(), GRID)));
        update();
        return;
    }
    const auto by = at - m_drag.from;
    m_drag.now = m_drag.from + QPointF(rounded(by.x(), STEP), rounded(by.y(), STEP));
    ask();
    update();
}

void BoardPaper::mouseReleaseEvent(QMouseEvent *event) {
    m_tries.reset();
    if (m_isTrailing && event->button() == Qt::LeftButton) {
        m_isTrailing = false;
        if (!m_trail.isEmpty()) // Esc gave it up
            endTrail(toBoard(event->position()));
        return;
    }
    if (m_drag.what == Dragged::None || m_waits != Waits::Nothing)
        return;
    const auto drag = m_drag;
    if (drag.what == Dragged::View) {
        m_drag = {};
        if (!drag.started && event->button() == Qt::RightButton) {
            const auto at = toBoard(event->position());
            const auto hit = hitAt(at);
            const auto mark = hit.id.isEmpty() && !isProto() ? markAt(at) : CircuitMark();
            if (!mark.isEmpty())
                emit markPicked(mark); // a connection still to make
            else if (isProto() || !hit.id.isEmpty() || m_mark.net.isEmpty()) // a net that is lit stays so, for the menu
                select(hit.id);
            if (!hit.id.isEmpty() || isProto() || !m_mark.net.isEmpty())
                emit menuWanted(hit.id, event->globalPosition().toPoint(), at);
        }
        return;
    }
    if (event->button() != Qt::LeftButton)
        return;
    if (!drag.started || drag.what == Dragged::Outline) {
        m_drag = {};
        changed();
        return;
    }
    if (drag.what == Dragged::Area) {
        const auto box = QRectF(drag.from, drag.now).normalized();
        m_drag = {};
        if (!box.isEmpty())
            emit commandWanted(u"add_keep_out"_s, {{u"points"_s, jsonOf({box.topLeft(), box.topRight(), box.bottomRight(), box.bottomLeft()})}});
        changed();
        return;
    }
    m_waits = Waits::Drop;
    if (drag.what == Dragged::Hole || m_previewIsLatest)
        drop();
}

/** A double click on a trace gives it a bend there (R-ELEC-010 C8). */
void BoardPaper::mouseDoubleClickEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton || m_tool != Tool::Select || isHolding()) {
        mousePressEvent(event);
        return;
    }
    const auto at = toBoard(event->position());
    const auto hit = hitAt(at);
    if (hit.drags != Dragged::Segment || m_looksOnly)
        return;
    if (isLinked()) {
        emit readOnlyTried();
        return;
    }
    auto points = pointsOf(trace(hit.id)[u"points"]);
    points.insert(hit.index + 1, exact(nearestOn(points[hit.index], points[hit.index + 1], at)));
    emit commandWanted(u"change_trace"_s, {{u"trace"_s, hit.id}, {u"points"_s, jsonOf(points)}});
}

// Keys --------------------------------------------------------------------------------------------------------------------------------

bool BoardPaper::wantsKey(const QKeyEvent &event) const {
    if (m_looksOnly || event.modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        return false;
    if (event.key() == Qt::Key_Escape) // gives up what is drawn before it ends the tool
        return isBusy();
    if (isProto())
        return wantsHoleKey(event);
    if (m_tool == Tool::Opening)
        return event.key() == Qt::Key_Left || event.key() == Qt::Key_Right || event.key() == Qt::Key_Return || event.key() == Qt::Key_Enter;
    const auto text = event.text();
    if (m_drag.what == Dragged::Outline)
        return !text.isEmpty() && text[0].isDigit();
    switch (event.key()) {
    case Qt::Key_X:
        return copperLayers() == 2;
    case Qt::Key_F:
    case Qt::Key_R:
        return isHolding() || !part(m_selected).isEmpty();
    case Qt::Key_V:
        return isRouting();
    case Qt::Key_J:
        return !isBusy();
    case Qt::Key_Backspace:
    case Qt::Key_Delete:
        return isRouting() || !m_selected.isEmpty();
    case Qt::Key_Left:
    case Qt::Key_Right:
    case Qt::Key_Up:
    case Qt::Key_Down:
        return !m_selected.isEmpty();
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return isHolding();
    default:
        return false;
    }
}

bool BoardPaper::event(QEvent *event) {
    if (event->type() == QEvent::ShortcutOverride && wantsKey(*static_cast<QKeyEvent *>(event))) { // of the window otherwise
        event->accept();
        return true;
    }
    return QWidget::event(event);
}

bool BoardPaper::focusNextPrevChild(bool next) {
    if (hasFocus() && skipNext(next))
        return true;
    const auto all = stops();
    if (!hasFocus() || (m_tool != Tool::Select && m_tool != Tool::Opening) || all.isEmpty())
        return QWidget::focusNextPrevChild(next);
    const auto now = all.indexOf(m_selected);
    const auto then = now < 0 ? (next ? 0 : all.size() - 1) : next ? now + 1 : now - 1;
    if (then < 0 || then >= all.size()) {
        select({});
        return QWidget::focusNextPrevChild(next);
    }
    select(all[then]);
    return true;
}

// trace: SCR-ELEC-02.A1
void BoardPaper::keyPressEvent(QKeyEvent *event) {
    if (!wantsKey(*event)) {
        QWidget::keyPressEvent(event);
        return;
    }
    if (event->key() == Qt::Key_Escape) {
        giveUp();
        return;
    }
    if (isProto()) {
        pressHoleKey(*event);
        return;
    }
    if (m_tool == Tool::Opening) {
        pressOpeningKey(event->key());
        return;
    }
    if (isLinked() && event->key() != Qt::Key_X) {
        emit readOnlyTried();
        return;
    }
    const double step = event->modifiers().testFlag(Qt::ShiftModifier) ? 0.1 : 1.0;
    if (m_drag.what == Dragged::Outline) {
        m_drag = {};
        emit sizeTyped(event->text());
        return;
    }
    switch (event->key()) {
    case Qt::Key_X:
        setTopActive(!m_isTopActive);
        say(m_isTopActive ? tr("Top copper") : tr("Bottom copper"));
        break;
    case Qt::Key_F:
        turnHeldOrSelected(true);
        break;
    case Qt::Key_R:
        turnHeldOrSelected(false);
        break;
    case Qt::Key_V:
        dropVia();
        break;
    case Qt::Key_J:
        emit jumperWanted();
        break;
    case Qt::Key_Backspace:
    case Qt::Key_Delete:
        if (isRouting())
            takeBendBack();
        else
            removeSelected();
        break;
    case Qt::Key_Left:
        moveSelected(-step, 0);
        break;
    case Qt::Key_Right:
        moveSelected(step, 0);
        break;
    case Qt::Key_Up:
        moveSelected(0, step);
        break;
    case Qt::Key_Down:
        moveSelected(0, -step);
        break;
    default:
        putDown();
    }
}

void BoardPaper::moveSelected(double x, double y) {
    const bool isHole = !entry(u"holes", m_selected).isEmpty();
    const auto one = isHole ? entry(u"holes", m_selected) : part(m_selected);
    if (one.isEmpty()) {
        emit told(tr("The arrow keys move parts and holes. Drag a trace to move it."));
        return;
    }
    const auto to = exact(QPointF(one[u"x"].toDouble() + x, one[u"y"].toDouble() + y));
    emit commandWanted(isHole ? u"change_board_hole"_s : u"place_on_board"_s, {{isHole ? u"hole"_s : u"part"_s, m_selected}, {u"x"_s, to.x()}, {u"y"_s, to.y()}});
    say(tr("%1 at X %2, Y %3").arg(m_selected).arg(to.x()).arg(to.y()));
}

// trace: R-ELEC-008.C3, C5
void BoardPaper::turnHeldOrSelected(bool flip) {
    const auto one = isHolding() ? m_held : part(m_selected);
    QJsonObject args{{u"part"_s, m_selected}};
    if (flip)
        args[u"side"_s] = one[u"side"].toString() == "bottom"_L1 ? u"top"_s : u"bottom"_s;
    else
        args[u"rotation"_s] = std::fmod(one[u"rotation"].toDouble() + 90, 360);
    if (!isHolding()) {
        emit commandWanted(u"place_on_board"_s, args);
        return;
    }
    for (const auto key : {"side"_L1, "rotation"_L1})
        if (args.contains(key))
            m_held[key] = args[key];
    ask();
}

void BoardPaper::removeSelected() {
    if (!part(m_selected).isEmpty())
        emit commandWanted(u"take_off_board"_s, {{u"part"_s, m_selected}});
    else if (const auto chosen = wire(m_selected); !chosen.isEmpty())
        emit commandWanted(u"delete_wire"_s, {{u"from"_s, chosen[u"from"]}, {u"to"_s, chosen[u"to"]}});
    else
        emit commandWanted(u"delete_board_items"_s, {{u"items"_s, QJsonArray{m_selected}}});
}

void BoardPaper::leaveEvent(QEvent *event) {
    QWidget::leaveEvent(event);
    lightHole(nullptr);
}

void BoardPaper::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    m_background = {}; // other colours or letters
}
