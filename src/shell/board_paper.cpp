#include "board_paper.h"

#include "board_paper_shared.h"
#include "interface_scale.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;
using namespace board_drawing;

BoardPaper::BoardPaper(QWidget *parent) : QWidget(parent) {
    setObjectName(u"boardPaper"_s);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setScaledMinimumSize(*this, QSize(240, 90));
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
    if (isOther) {
        m_over = m_cursor = QString();
        setCase({});
    }
    if (isOther) {
        m_drag = {};
        m_held = {};
        m_route.clear();
        m_wire.clear();
        m_trail.clear();
        m_next = 0;
        m_nextKey.clear();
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
    followNext();
    m_chipsView = {}; // parts may have moved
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
    m_trail.clear();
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
    m_wire.clear();
    m_trail.clear();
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
    m_next = 0;
    tellNext();
    emit toolChanged();
    changed();
}

void BoardPaper::hold(const QJsonObject &what) {
    giveUp();
    m_held = what;
    if (isHolding()) {
        setUnderside(false); // parts sit on the top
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

bool BoardPaper::isBusy() const { return m_drag.what != Dragged::None || isRouting() || isHolding() || isWiring() || !m_trail.isEmpty(); }

void BoardPaper::giveUp() {
    if (!isBusy())
        return;
    m_drag = {};
    m_held = {};
    m_route.clear();
    m_wire.clear();
    m_trail.clear();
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
    for (const auto list : {u"parts", u"traces", u"vias", u"jumpers", u"holes", u"keep_outs"}) {
        if (m_tool == Tool::Opening && QStringView(list) != u"parts")
            break; // only a part takes its place from the case
        const auto entries = m_board[list].toArray();
        for (const auto &one : entries)
            result << one[QStringView(list) == u"parts" ? "part"_L1 : "id"_L1].toString();
    }
    const auto wires = m_board[u"wires"].toArray();
    for (const auto &one : wires)
        result << wireId(one.toObject());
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

void BoardPaper::setGaps(const QList<Gap> &gaps) {
    m_gaps = gaps;
    update();
}

// The view --------------------------------------------------------------------------------------------------------------------------

QPointF BoardPaper::toWidget(const QPointF &at) const { return {width() / 2.0 + (at.x() - m_middle.x()) * (m_isUnderside ? -m_zoom : m_zoom), height() / 2.0 - (at.y() - m_middle.y()) * m_zoom}; }

QPointF BoardPaper::toBoard(const QPointF &at) const { return {m_middle.x() + (at.x() - width() / 2.0) / (m_isUnderside ? -m_zoom : m_zoom), m_middle.y() - (at.y() - height() / 2.0) / m_zoom}; }

void BoardPaper::fit() {
    m_isMoved = false;
    m_middle = {};
    double wide = 160, high = 100; // before there is a board
    if (const auto outline = pointsOf(m_board[u"outline"]); !outline.isEmpty()) {
        const auto box = m_isCaseShown ? outline.boundingRect().united(caseBox()) : outline.boundingRect();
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

void BoardPaper::say(const QString &words) {
    m_said = words;
    QAccessibleAnnouncementEvent event(this, words);
    QAccessible::updateAccessibility(&event);
}
