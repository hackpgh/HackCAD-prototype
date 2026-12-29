#include "board_paper.h"

#include "board_drawing.h"
#include "interface_scale.h"
#include "theme.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QResizeEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;
using namespace board_drawing;

namespace {

const QColor BOARD(0xbf, 0xe3, 0xcb), BOARD_EDGE(0x3f, 0x8f, 0x5d), TOP(0xc4, 0x78, 0x2f), BOTTOM(0x8a, 0x4a, 0x6b), OTHER_SIDE(0x4a, 0x50, 0x58),
    HOLE(0xf7, 0xf8, 0xfa), HOLE_EDGE(0x6b, 0x4a, 0x20), GUIDE(0xb0, 0x20, 0x90);
constexpr double GRID = 0.5;    ///< Bends snap to this, in mm.
constexpr double STEP = 0.1;    ///< What is dragged moves in these steps, in mm.
constexpr double REACH = 6;     ///< How far beside a trace or a hole a click still takes it, in pixels.
constexpr double LEAST_ZOOM = 0.3, MOST_ZOOM = 200;

QJsonArray jsonOf(const QPolygonF &points) {
    QJsonArray result;
    for (const auto &point : points)
        result.append(QJsonArray{point.x(), point.y()});
    return result;
}

double rounded(double value, double step) { return std::round(value / step) * step; }

/** All within `radius` of a point, of a line, or of the inside of a polygon. */
QPainterPath pathOf(const QPolygonF &points, double radius) {
    QPainterPath path;
    if (points.isEmpty())
        return path;
    if (points.size() == 1) {
        path.addEllipse(points.first(), radius, radius);
        return path;
    }
    path.addPolygon(points);
    if (points.size() > 2)
        path.closeSubpath();
    if (radius <= 0)
        return path;
    QPainterPathStroker stroker;
    stroker.setWidth(2 * radius);
    stroker.setJoinStyle(Qt::RoundJoin);
    stroker.setCapStyle(Qt::RoundCap);
    const auto rim = stroker.createStroke(path);
    return points.size() > 2 ? path.united(rim) : rim.simplified();
}

QPainterPath flatPath(const QJsonValue &flat) { return pathOf(pointsOf(flat["points"_L1]), flat["radius"_L1].toDouble()); }

/** The nearest point of a segment. */
QPointF nearestOn(const QPointF &from, const QPointF &to, const QPointF &at) {
    const auto along = to - from;
    const double length = QPointF::dotProduct(along, along);
    const double share = length > 0 ? std::clamp(QPointF::dotProduct(at - from, along) / length, 0.0, 1.0) : 0.0;
    return from + share * along;
}

double distance(const QPointF &a, const QPointF &b) { return QLineF(a, b).length(); }

bool isTop(const QJsonObject &of, QStringView key) { return of[key].toString() == "top"_L1; }

} // namespace

BoardPaper::BoardPaper(QWidget *parent) : QWidget(parent) {
    setObjectName(u"boardPaper"_s);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setScaledMinimumSize(*this, QSize(240, 180));
}

QSize BoardPaper::sizeHint() const { return scaled(QSize(640, 420)); }

void BoardPaper::changed() {
    emit busyChanged();
    update();
}

// What waits for the board ----------------------------------------------------------------------------------------------------------

void BoardPaper::setBoard(const QJsonObject &board) {
    const bool isOther = board[u"layout"] != m_board[u"layout"];
    m_board = board;
    if (isOther)
        m_over = m_cursor = QString();
    if (isOther) {
        m_drag = {};
        m_held = {};
        m_route.clear();
        m_waits = Waits::Nothing;
        m_isMoved = false;
    } else if (m_waits == Waits::Board) {
        m_drag = {};
        m_preview = {};
        m_waits = Waits::Nothing;
    }
    readSheet();
    if (!m_selected.isEmpty() && !stops().contains(m_selected))
        select({});
    if (!m_isMoved)
        fit();
    if (isOther)
        emit busyChanged();
    emit layersChanged();
    update();
}

void BoardPaper::setPreview(const QJsonObject &preview, bool latest) {
    if (!isBusy() || m_waits == Waits::Board)
        return;
    m_preview = preview;
    m_previewIsLatest = latest;
    if (latest && m_waits == Waits::Drop)
        drop();
    else if (latest && m_waits == Waits::Finish) {
        m_waits = Waits::Nothing;
        m_isPinned = preview[u"finish"].toString() != "ok"_L1;
        if (!m_isPinned)
            sendTrace(false, false);
    }
    update();
}

void BoardPaper::refused() {
    m_waits = Waits::Nothing;
    m_goesOn.reset();
    if (m_drag.what != Dragged::None)
        m_drag = {};
    if (m_route.isEmpty() && !isHolding())
        m_preview = {};
    changed();
}

// trace: R-ELEC-010.C1
void BoardPaper::accepted() {
    if (m_goesOn) {
        const auto from = *m_goesOn;
        m_goesOn.reset();
        m_route = {from};
        m_isPinned = false;
        m_waits = Waits::Nothing;
        m_preview = {};
        setTopActive(!m_isTopActive);
        changed();
        return;
    }
    const bool wasRouting = isRouting();
    m_isPinned = false;
    m_route.clear();
    m_held = {};
    m_waits = wasRouting || m_drag.what == Dragged::None ? Waits::Nothing : Waits::Board;
    if (m_waits == Waits::Nothing)
        m_preview = {};
    changed();
}

// Tools -----------------------------------------------------------------------------------------------------------------------------

void BoardPaper::setTool(Tool tool) {
    if (tool == m_tool)
        return;
    giveUp();
    m_tool = tool;
    setCursor(tool == Tool::Select ? Qt::ArrowCursor : Qt::CrossCursor);
    changed();
}

void BoardPaper::hold(const QJsonObject &what) {
    giveUp();
    m_held = what;
    if (isHolding()) {
        select({});
        ask();
    }
    changed();
}

void BoardPaper::carryTo(const QPointF &at) {
    m_pointer = toBoard(at);
    m_isByKeys = false;
    ask();
    update();
}

// trace: R-ELEC-008.C3, C6, C10
void BoardPaper::putDown() {
    if (!isHolding() || m_waits != Waits::Nothing)
        return;
    m_waits = Waits::Drop;
    if (m_previewIsLatest)
        drop();
}

bool BoardPaper::isBusy() const { return m_drag.what != Dragged::None || isRouting() || isHolding(); }

void BoardPaper::giveUp() {
    if (!isBusy())
        return;
    m_drag = {};
    m_held = {};
    m_route.clear();
    m_goesOn.reset();
    m_isPinned = false;
    m_waits = Waits::Nothing;
    m_preview = {};
    changed();
}

void BoardPaper::takeBendBack() {
    if (!isRouting())
        return;
    if (m_route.size() == 1) {
        giveUp();
        return;
    }
    if (m_isPinned) { // the end that did not fit is not a bend yet
        m_isPinned = false;
        m_pointer = m_route.last();
    } else {
        m_route.removeLast();
    }
    ask();
    changed();
}

void BoardPaper::dropVia() {
    if (isRouting() && m_waits == Waits::Nothing)
        sendTrace(true, false);
}

void BoardPaper::finishTrace(bool connect) {
    if (isRouting())
        sendTrace(false, connect);
}

void BoardPaper::sendTrace(bool via, bool connect) {
    auto points = m_route;
    if (points.size() < 2 || distance(points.last(), m_pointer) > 1e-6)
        points << m_pointer;
    if (points.size() == 2 && distance(points[0], points[1]) < 1e-6) {
        emit told(tr("Move the pointer first, so that the trace has a length."));
        return;
    }
    QJsonObject args{{u"layer"_s, isTopActive() ? u"top"_s : u"bottom"_s}, {u"points"_s, jsonOf(points)}};
    if (m_traceWidth > 0)
        args[u"width"_s] = m_traceWidth;
    if (via) {
        args[u"via"_s] = true;
        m_goesOn = m_pointer;
    }
    if (connect)
        args[u"connect"_s] = true;
    emit commandWanted(u"add_trace"_s, args);
}

// Selection and layers --------------------------------------------------------------------------------------------------------------

QJsonObject BoardPaper::entry(QStringView list, const QString &id) const {
    const auto key = list == u"parts" ? "part"_L1 : "id"_L1;
    const auto entries = m_board[list].toArray();
    for (const auto &one : entries)
        if (one[key].toString() == id)
            return one.toObject();
    return {};
}

QStringList BoardPaper::stops() const {
    QStringList result;
    for (const auto list : {u"parts", u"traces", u"vias", u"holes", u"keep_outs"}) {
        const auto entries = m_board[list].toArray();
        for (const auto &one : entries)
            result << one[QStringView(list) == u"parts" ? "part"_L1 : "id"_L1].toString();
    }
    return result;
}

void BoardPaper::select(const QString &id) {
    if (id == m_selected)
        return;
    m_selected = id;
    emit selectedChanged();
    update();
}

void BoardPaper::setTopActive(bool top) {
    if (top == m_isTopActive)
        return;
    m_isTopActive = top;
    m_hidden.remove(top ? TopCopper : BottomCopper);
    if (isRouting())
        ask();
    emit layersChanged();
    update();
}

void BoardPaper::setShown(Layer layer, bool shown) {
    if (shown == isShown(layer))
        return;
    if (shown)
        m_hidden.remove(layer);
    else
        m_hidden.insert(layer);
    emit layersChanged();
    update();
}

void BoardPaper::setFindings(const QJsonArray &findings) {
    m_findings = findings;
    update();
}

// The view --------------------------------------------------------------------------------------------------------------------------

QPointF BoardPaper::toWidget(const QPointF &at) const { return {width() / 2.0 + (at.x() - m_middle.x()) * m_zoom, height() / 2.0 - (at.y() - m_middle.y()) * m_zoom}; }

QPointF BoardPaper::toBoard(const QPointF &at) const { return {m_middle.x() + (at.x() - width() / 2.0) / m_zoom, m_middle.y() - (at.y() - height() / 2.0) / m_zoom}; }

void BoardPaper::fit() {
    m_isMoved = false;
    m_middle = {};
    double wide = 160, high = 100; // before there is a board
    if (const auto outline = pointsOf(m_board[u"outline"]); !outline.isEmpty()) {
        const auto box = outline.boundingRect();
        wide = box.width();
        high = box.height();
        m_middle = box.center();
    } else if (isProto()) {
        wide = m_sheet.size().width();
        high = m_sheet.size().height();
    } else if (!m_new.isEmpty()) {
        wide = std::max(wide, m_new.width());
        high = std::max(high, m_new.height());
    }
    const double margin = 2 * scaled(32.0), beside = isProto() ? 2 * scaled(70.0) : margin; // for the names of the rails
    m_zoom = std::clamp(std::min((width() - beside) / std::max(wide, 1.0), (height() - margin) / std::max(high, 1.0)), LEAST_ZOOM, MOST_ZOOM);
    update();
}

void BoardPaper::showPlace(const QPointF &at) {
    m_middle = at;
    m_isMoved = true;
    m_zoom = std::max(m_zoom, scaled(18.0));
    update();
}

void BoardPaper::setNewOutline(double width, double height, double corner) {
    m_new = QSizeF(width, height);
    m_newCorner = corner;
    if (m_drag.what != Dragged::Outline && !m_isMoved)
        fit();
    update();
}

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
    if (isProto())
        if (const auto lead = leadAt(at))
            return *lead;
    // The bends of the selected trace come first, as they are small.
    if (const auto points = pointsOf(trace(m_selected)[u"points"]); points.size() > 2)
        for (int i = 1; i + 1 < points.size(); ++i)
            if (distance(points[i], at) <= reach)
                return {.id = m_selected, .drags = Dragged::Bend, .index = i};
    const auto vias = m_board[u"vias"].toArray();
    for (const auto &via : vias)
        if (distance({via["x"_L1].toDouble(), via["y"_L1].toDouble()}, at) <= via["size"_L1].toDouble() / 2)
            return {.id = via["id"_L1].toString()};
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
    if (!found.id.isEmpty())
        return found;
    const auto areas = m_board[u"keep_outs"].toArray();
    for (const auto &area : areas)
        if (pointsOf(area["points"_L1]).containsPoint(at, Qt::OddEvenFill))
            return {.id = area["id"_L1].toString()};
    return {};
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

// Previews and commands ---------------------------------------------------------------------------------------------------------------

QJsonObject BoardPaper::dragArgs() const {
    const auto by = exact(m_drag.now - m_drag.from);
    if (m_drag.what == Dragged::Segment)
        return {{u"trace"_s, m_drag.id}, {u"segment"_s, m_drag.index}, {u"by"_s, QJsonObject{{u"x"_s, by.x()}, {u"y"_s, by.y()}}}};
    if (m_drag.what == Dragged::Bend) {
        auto points = pointsOf(trace(m_drag.id)[u"points"]);
        if (m_drag.index < points.size())
            points[m_drag.index] = exact(points[m_drag.index] + by);
        return {{u"trace"_s, m_drag.id}, {u"points"_s, jsonOf(points)}};
    }
    const auto one = m_drag.what == Dragged::Hole ? entry(u"holes", m_drag.id) : part(m_drag.id);
    return {{m_drag.what == Dragged::Hole ? u"hole"_s : u"part"_s, m_drag.id}, {u"x"_s, exact(one[u"x"].toDouble() + by.x())}, {u"y"_s, exact(one[u"y"].toDouble() + by.y())}};
}

// trace: UXR-ELEC-003.C3
void BoardPaper::ask() {
    m_previewIsLatest = false;
    if (isProto()) {
        askHoles();
    } else if (isHolding()) {
        auto args = m_held;
        args[u"x"_s] = exact(rounded(m_pointer.x(), STEP));
        args[u"y"_s] = exact(rounded(m_pointer.y(), STEP));
        emit previewWanted(u"spot_preview"_s, args);
    } else if (isRouting()) {
        auto points = m_route;
        if (distance(points.last(), m_pointer) > 1e-6)
            points << m_pointer;
        QJsonObject args{{u"layer"_s, isTopActive() ? u"top"_s : u"bottom"_s}, {u"points"_s, jsonOf(points)}};
        if (m_traceWidth > 0)
            args[u"width"_s] = m_traceWidth;
        emit previewWanted(u"trace_preview"_s, args);
    } else if (m_drag.what == Dragged::Part) {
        emit previewWanted(u"spot_preview"_s, dragArgs());
    } else if (m_drag.what == Dragged::Segment || m_drag.what == Dragged::Bend) {
        emit previewWanted(u"trace_preview"_s, dragArgs());
    }
}

/** What is dragged or held is let go, now that the core has said where it lands. */
void BoardPaper::drop() {
    m_waits = Waits::Nothing;
    if (isProto()) {
        dropInHoles();
        return;
    }
    const bool isPart = isHolding() || m_drag.what == Dragged::Part;
    if (isPart && m_preview.contains(u"x")) {
        auto args = isHolding() ? m_held : QJsonObject{{u"part"_s, m_drag.id}};
        for (const auto key : {"x"_L1, "y"_L1, "rotation"_L1})
            args[key] = m_preview[key];
        const auto name = args.value(u"part").toString();
        emit commandWanted(u"place_on_board"_s, args);
        if (!name.isEmpty() && !isHolding())
            select(name);
        return;
    }
    if (isPart) { // the reason is in the preview, which its owner shows
        if (!isHolding())
            refused();
        return;
    }
    emit commandWanted(m_drag.what == Dragged::Hole ? u"change_board_hole"_s : u"change_trace"_s, dragArgs());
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
        else if (event->button() == Qt::RightButton && (isRouting() || isHolding()))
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
    case Tool::Select: {
        const auto hit = hitAt(at);
        select(hit.id);
        if (hit.drags != Dragged::None)
            startDrag(hit, at, event->pos());
        break;
    }
    }
    update();
}

void BoardPaper::mouseMoveEvent(QMouseEvent *event) {
    if (m_waits != Waits::Nothing)
        return;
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
    if (m_drag.what == Dragged::None || m_waits != Waits::Nothing)
        return;
    const auto drag = m_drag;
    if (drag.what == Dragged::View) {
        m_drag = {};
        if (!drag.started && event->button() == Qt::RightButton) {
            const auto at = toBoard(event->position());
            const auto hit = hitAt(at);
            select(hit.id);
            if (!hit.id.isEmpty() || isProto())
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
    if (hit.drags != Dragged::Segment)
        return;
    auto points = pointsOf(trace(hit.id)[u"points"]);
    points.insert(hit.index + 1, exact(nearestOn(points[hit.index], points[hit.index + 1], at)));
    emit commandWanted(u"change_trace"_s, {{u"trace"_s, hit.id}, {u"points"_s, jsonOf(points)}});
}

// Keys --------------------------------------------------------------------------------------------------------------------------------

bool BoardPaper::wantsKey(const QKeyEvent &event) const {
    if (event.modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        return false;
    if (event.key() == Qt::Key_Escape) // gives up what is drawn before it ends the tool
        return isBusy();
    if (isProto())
        return wantsHoleKey(event);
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
    const auto all = stops();
    if (!hasFocus() || m_tool != Tool::Select || all.isEmpty())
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
    else
        emit commandWanted(u"delete_board_items"_s, {{u"items"_s, QJsonArray{m_selected}}});
}

void BoardPaper::say(const QString &words) {
    m_said = words;
    QAccessibleAnnouncementEvent event(this, words);
    QAccessible::updateAccessibility(&event);
}

// Drawing -----------------------------------------------------------------------------------------------------------------------------

void BoardPaper::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.fillRect(rect(), viewColours(palette()).background);
    painter.setRenderHint(QPainter::Antialiasing);
    if (isProto())
        paintHoles(painter);
    else
        paintBoard(painter);
    if (hasFocus()) {
        painter.setPen(QPen(palette().color(QPalette::Highlight), scaled(2.0)));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(rect()).adjusted(1, 1, -1, -1));
    }
}

void BoardPaper::leaveEvent(QEvent *event) {
    QWidget::leaveEvent(event);
    lightHole(nullptr);
}

void BoardPaper::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    m_background = {}; // other colours or letters
}

void BoardPaper::paintBoard(QPainter &painter) const {
    painter.save();
    painter.translate(toWidget({}));
    painter.scale(m_zoom, -m_zoom);
    if (m_tool == Tool::Outline)
        drawGrid(painter);
    drawBoard(painter);
    // From the other side to the active one, which is on top (E4).
    drawCopper(painter, !isTopActive());
    drawCopper(painter, isTopActive());
    drawHoles(painter);
    const auto parts = m_board[u"parts"].toArray();
    if (isShown(Silkscreen))
        for (const auto &part : parts)
            if (m_drag.what != Dragged::Part || !m_drag.started || part["part"_L1].toString() != m_drag.id)
                drawPart(painter, part.toObject(), false);
    drawOver(painter);
    painter.restore();
    drawLabels(painter);
}

void BoardPaper::drawGrid(QPainter &painter) const {
    const double step = m_zoom >= 5 ? 1 : 10; // millimetres, or centimetres when they are too close
    const auto from = toBoard(QPointF(0, height())), to = toBoard(QPointF(width(), 0));
    painter.setPen(QPen(viewColours(palette()).grid, 0));
    for (double x = std::floor(from.x() / step) * step; x <= to.x(); x += step)
        painter.drawLine(QPointF(x, from.y()), QPointF(x, to.y()));
    for (double y = std::floor(from.y() / step) * step; y <= to.y(); y += step)
        painter.drawLine(QPointF(from.x(), y), QPointF(to.x(), y));
}

void BoardPaper::drawBoard(QPainter &painter) const {
    QPainterPath path;
    if (const auto outline = pointsOf(m_board[u"outline"]); !outline.isEmpty()) {
        path = pathOf(outline, 0);
        const auto cuts = m_board[u"cut_outs"].toArray();
        for (const auto &cut : cuts)
            path.addPath(pathOf(pointsOf(cut), 0));
    } else if (!m_new.isEmpty()) {
        const double corner = std::min({m_newCorner, m_new.width() / 2, m_new.height() / 2});
        path.addRoundedRect(QRectF(-m_new.width() / 2, -m_new.height() / 2, m_new.width(), m_new.height()), corner, corner);
    }
    painter.setPen(lineOf(BOARD_EDGE, 1.5 * pixel()));
    painter.setBrush(BOARD);
    painter.drawPath(path);
    const auto areas = m_board[u"keep_outs"].toArray();
    for (const auto &area : areas) {
        painter.setPen(lineOf(area["id"_L1].toString() == m_selected ? AIRWIRE : WRONG, 1.5 * pixel(), Qt::DashLine));
        painter.setBrush(QBrush(QColor(WRONG.red(), WRONG.green(), WRONG.blue(), 40)));
        painter.drawPolygon(pointsOf(area["points"_L1]));
    }
}

void BoardPaper::drawTrace(QPainter &painter, const QJsonArray &points, double width, const QColor &colour) const {
    painter.setPen(lineOf(colour, width));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolyline(pointsOf(points));
}

// trace: SCR-ELEC-02.E3, E4
void BoardPaper::drawCopper(QPainter &painter, bool top) const {
    if (!isShown(top ? TopCopper : BottomCopper) || (top && copperLayers() < 2))
        return;
    auto colour = top ? TOP : BOTTOM;
    if (top != isTopActive())
        colour.setAlpha(140);
    const auto traces = m_board[u"traces"].toArray();
    for (const auto &value : traces) {
        const auto one = value.toObject();
        if (isTop(one, u"layer") != top)
            continue;
        const bool isMoving = m_drag.started && m_drag.id == one[u"id"].toString();
        const auto points = isMoving && m_preview.contains(u"points") ? m_preview[u"points"].toArray() : one[u"points"].toArray();
        if (one[u"id"].toString() == m_selected)
            drawTrace(painter, points, one[u"width"].toDouble() + 4 * pixel(), AIRWIRE);
        drawTrace(painter, points, one[u"width"].toDouble(), isMoving && !m_preview[u"faults"].toArray().isEmpty() ? WRONG : colour);
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(colour);
    const auto parts = m_board[u"parts"].toArray();
    for (const auto &part : parts) {
        if (m_drag.what == Dragged::Part && m_drag.started && part["part"_L1].toString() == m_drag.id)
            continue;
        const auto pads = part["pads"_L1].toArray();
        for (const auto &pad : pads)
            if (pad[top ? "top"_L1 : "bottom"_L1].toBool())
                painter.drawPath(flatPath(pad["copper"_L1]));
    }
    const auto vias = m_board[u"vias"].toArray();
    for (const auto &via : vias) {
        const double radius = via["size"_L1].toDouble() / 2;
        painter.setPen(via["id"_L1].toString() == m_selected ? lineOf(AIRWIRE, 2 * pixel()) : QPen(Qt::NoPen));
        painter.drawEllipse(QPointF(via["x"_L1].toDouble(), via["y"_L1].toDouble()), radius, radius);
    }
}

void BoardPaper::drawHoles(QPainter &painter) const {
    if (!isShown(Drill))
        return;
    painter.setPen(lineOf(HOLE_EDGE, pixel()));
    painter.setBrush(HOLE);
    const auto parts = m_board[u"parts"].toArray();
    for (const auto &part : parts) {
        if (m_drag.what == Dragged::Part && m_drag.started && part["part"_L1].toString() == m_drag.id)
            continue;
        const auto pads = part["pads"_L1].toArray();
        for (const auto &pad : pads)
            if (pad["hole"_L1].isObject())
                painter.drawPath(flatPath(pad["hole"_L1]));
        const auto holes = part["holes"_L1].toArray();
        for (const auto &hole : holes)
            painter.drawPath(flatPath(hole));
    }
    const auto vias = m_board[u"vias"].toArray();
    for (const auto &via : vias) {
        const double radius = via["drill"_L1].toDouble() / 2;
        painter.drawEllipse(QPointF(via["x"_L1].toDouble(), via["y"_L1].toDouble()), radius, radius);
    }
    const auto holes = m_board[u"holes"].toArray();
    for (const auto &hole : holes) {
        const bool isChosen = hole["id"_L1].toString() == m_selected;
        QPointF at(hole["x"_L1].toDouble(), hole["y"_L1].toDouble());
        if (m_drag.what == Dragged::Hole && m_drag.started && hole["id"_L1].toString() == m_drag.id)
            at += m_drag.now - m_drag.from;
        painter.setPen(lineOf(isChosen ? AIRWIRE : HOLE_EDGE, (isChosen ? 2.5 : 1) * pixel()));
        painter.drawEllipse(at, hole["diameter"_L1].toDouble() / 2, hole["diameter"_L1].toDouble() / 2);
    }
}

/** The silkscreen of a part; a dashed one is on the bottom, seen through the board (E5). */
void BoardPaper::drawPart(QPainter &painter, const QJsonObject &part, bool isGhost) const {
    const bool top = isTop(part, u"side"), isChosen = !isGhost && part[u"part"].toString() == m_selected;
    const auto outline = pointsOf(part[u"outline"]);
    const bool isWrong = isGhost && (!m_preview[u"faults"].toArray().isEmpty() || !m_preview[u"reason"].toString().isEmpty());
    const auto colour = isWrong ? WRONG : isChosen || isGhost ? AIRWIRE : top ? INK : OTHER_SIDE;
    painter.setPen(lineOf(colour, (isChosen || isGhost ? 2.5 : 1.3) * pixel(), top && !(isGhost && isProto()) ? Qt::SolidLine : Qt::DashLine));
    painter.setBrush(isGhost ? QBrush(QColor(255, 255, 255, 90)) : isProto() ? QBrush(QColor(255, 255, 255, 215)) : QBrush(Qt::NoBrush));
    painter.drawPolygon(outline);
    painter.setBrush(Qt::NoBrush);
    const auto marks = part[u"marks"].toArray();
    for (const auto &mark : marks)
        painter.drawPolyline(pointsOf(mark));
    if (!isGhost || isProto()) // where its legs land is marked on the holes
        return;
    painter.setPen(lineOf(colour, pixel()));
    const auto pads = part[u"pads"].toArray();
    for (const auto &pad : pads)
        painter.drawPath(flatPath(pad["copper"_L1]));
}

// trace: R-ELEC-008.C10, SCR-ELEC-02.E9
void BoardPaper::drawOver(QPainter &painter) const {
    painter.setBrush(Qt::NoBrush);
    painter.setPen(lineOf(AIRWIRE, 1.5 * pixel(), Qt::DashLine));
    const auto wires = m_board[u"airwires"].toArray();
    for (const auto &wire : wires)
        if (wire["start"_L1].isArray() && wire["end"_L1].isArray())
            painter.drawLine(pointOf(wire["start"_L1]), pointOf(wire["end"_L1]));

    if (isRouting()) {
        auto points = m_route;
        points << m_pointer;
        const bool isWrong = !m_preview[u"faults"].toArray().isEmpty() || m_preview[u"finish"].toString() == "other_net"_L1;
        const double width = m_traceWidth > 0 ? m_traceWidth : m_board[u"rules"][u"width"].toDouble(0.6);
        drawTrace(painter, jsonOf(points), width, isWrong ? WRONG : isTopActive() ? TOP : BOTTOM);
    }
    const bool isDragged = m_drag.what == Dragged::Part && m_drag.started;
    if (isDragged || isHolding()) {
        if (const auto footprint = m_preview[u"footprint"].toObject(); !footprint.isEmpty()) {
            drawPart(painter, footprint, true);
        } else if (isDragged) {
            painter.save();
            painter.translate(m_drag.now - m_drag.from);
            drawPart(painter, part(m_drag.id), true);
            painter.restore();
        }
        painter.setPen(lineOf(GUIDE, 1.5 * pixel(), Qt::DashLine));
        const auto from = toBoard(QPointF(0, height())), to = toBoard(QPointF(width(), 0));
        const auto guides = m_preview[u"guides"].toArray();
        for (const auto &guide : guides) {
            const double at = guide["at"_L1].toDouble();
            if (guide["axis"_L1].toString() == "x"_L1)
                painter.drawLine(QPointF(at, from.y()), QPointF(at, to.y()));
            else
                painter.drawLine(QPointF(from.x(), at), QPointF(to.x(), at));
        }
    }
    if (m_drag.what == Dragged::Area) {
        painter.setPen(lineOf(WRONG, 1.5 * pixel(), Qt::DashLine));
        painter.drawRect(QRectF(m_drag.from, m_drag.now).normalized());
    }
    painter.setPen(lineOf(WRONG, 2 * pixel()));
    for (const auto &faults : {m_findings, isBusy() ? m_preview[u"faults"].toArray() : QJsonArray()})
        for (const auto &fault : faults) {
            const double radius = 9 * pixel();
            painter.drawEllipse(QPointF(fault["x"_L1].toDouble(), fault["y"_L1].toDouble()), radius, radius);
        }
}

void BoardPaper::drawLabels(QPainter &painter) const {
    if (!isShown(Silkscreen))
        return;
    painter.setFont(smallFont(font()));
    const auto parts = m_board[u"parts"].toArray();
    for (const auto &part : parts) {
        const auto box = pointsOf(part["outline"_L1]).boundingRect();
        painter.setPen(part["part"_L1].toString() == m_selected ? AIRWIRE.darker(130) : INK);
        painter.drawText(QRectF(toWidget(box.center()) - QPointF(60, 12), QSizeF(120, 24)), Qt::AlignCenter, part["part"_L1].toString());
    }
}
