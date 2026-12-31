/**
 * @file
 * The part of BoardPaper that is about boards with holes (SCR-ELEC-01): holes that glow, parts that snap to them, leads that stretch
 * and the hole cursor of the keyboard.
 */
#include "board_drawing.h"
#include "board_paper.h"
#include "board_words.h"
#include "interface_scale.h"
#include "theme.h"

#include <QKeyEvent>
#include <QLineF>
#include <QPainter>
#include <QTransform>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;
using namespace board_drawing;

namespace {

constexpr double HOVER = 0.6 * HoleSheet::PITCH; ///< How far beside a hole the pointer still means it, in mm.
constexpr double ANYWHERE = 1e6;                 ///< The nearest hole, however far it is, in mm.

/** The ends of a part with two leads, by their holes; empty for other parts. */
QStringList leadsOf(const QJsonObject &part) {
    QStringList result;
    if (!part[u"span"].isDouble())
        return result;
    const auto legs = part[u"legs"].toArray();
    for (const auto &leg : legs)
        result << leg["hole"_L1].toString();
    return result;
}

} // namespace

void BoardPaper::readSheet() {
    m_background = {};
    m_sheet.read(m_board.contains(u"joined") ? m_board : QJsonObject());
    if (!m_board.value(u"underside").toBool())
        setUnderside(false);
    if (!isProto())
        return;
    m_board.remove(u"holes"); // on a milled board these are mounting holes, which can be selected
    if (!m_sheet.named(m_cursor))
        m_cursor.clear();
    if (std::ranges::any_of(std::as_const(m_wire), [&](const QString &hole) { return !m_sheet.named(hole); }))
        m_wire.clear();
    const auto over = std::exchange(m_over, {}); // what is in the hole may be new
    if (const auto *hole = m_sheet.named(over); hole && !isBusy())
        lightHole(hole);
}

QString BoardPaper::note() const {
    if (!isProto())
        return {};
    if (isMoving()) {
        const auto text = m_preview.value(u"text").toString();
        return board_words::withoutCode(text.isEmpty() ? m_preview.value(u"problem").toString() : text);
    }
    const auto *hole = m_sheet.named(m_over);
    return hole ? board_words::joinedText(m_sheet.joined(hole->group)) : QString();
}

/** Whether a part or a lead follows the pointer. */
bool BoardPaper::isMoving() const { return isHolding() || (m_drag.started && (m_drag.what == Dragged::Part || m_drag.what == Dragged::Lead)); }

int BoardPaper::litGroup() const {
    const auto *hole = m_sheet.named(m_over);
    return hole ? hole->group : -1;
}

// trace: R-ELEC-005.C3
void BoardPaper::lightHole(const BoardHole *hole) {
    const auto name = hole ? hole->name : QString();
    if (name == m_over)
        return;
    m_over = name;
    update();
}

void BoardPaper::hoverHoles(const QPointF &at) {
    m_isByKeys = false;
    lightHole(m_sheet.nearest(at, HOVER));
}

/** The lead of a part at a point: dragging it stretches the part (I3). */
std::optional<BoardPaper::Hit> BoardPaper::leadAt(const QPointF &at) const {
    const auto parts = m_board.value(u"parts").toArray();
    for (const auto &one : parts) {
        const auto leads = leadsOf(one.toObject());
        for (int i = 0; i < leads.size(); ++i)
            if (const auto *hole = m_sheet.named(leads[i]); hole && QLineF(hole->at, at).length() <= HOVER)
                return Hit{.id = one["part"_L1].toString(), .drags = Dragged::Lead, .index = i};
    }
    return {};
}

/** The part with a leg in a hole, else the smallest one that covers it; empty when there is none. */
QString BoardPaper::partAt(const BoardHole &hole) const {
    const auto parts = m_board.value(u"parts").toArray();
    for (const auto &one : parts) {
        const auto legs = one["legs"_L1].toArray();
        if (std::ranges::any_of(legs, [&](const QJsonValue &leg) { return leg["hole"_L1].toString() == hole.name; }))
            return one["part"_L1].toString();
    }
    return hitAt(hole.at).id;
}

// trace: R-ELEC-004.C1, C4
void BoardPaper::askHoles() {
    if (isHolding()) {
        auto args = m_held;
        if (m_isByKeys && !m_cursor.isEmpty()) {
            args[u"hole"_s] = m_cursor;
        } else {
            args[u"x"_s] = exact(m_pointer.x());
            args[u"y"_s] = exact(m_pointer.y());
        }
        emit previewWanted(u"hole_preview"_s, args);
    } else if (m_drag.what == Dragged::Part) {
        emit previewWanted(u"hole_preview"_s, dragArgs());
    } else if (m_drag.what == Dragged::Lead) {
        auto leads = leadsOf(part(m_drag.id));
        const auto *to = m_sheet.nearest(m_drag.now, ANYWHERE);
        if (leads.size() != 2 || !to)
            return;
        leads[m_drag.index] = to->name;
        emit previewWanted(u"hole_preview"_s, {{u"part"_s, m_drag.id}, {u"hole"_s, leads[0]}, {u"to_hole"_s, leads[1]}});
    }
}

/** Puts the part into the holes that the preview shows; one that does not fit there stays where it was, or at the pointer. */
// trace: R-ELEC-004.C3, C5
void BoardPaper::dropInHoles() {
    const auto legs = m_preview.value(u"legs").toArray();
    if (legs.isEmpty() || !m_preview.value(u"reason").toString().isEmpty()) {
        emit told(note());
        if (!isHolding())
            refused();
        return;
    }
    auto args = isHolding() ? m_held : QJsonObject{{u"part"_s, m_drag.id}};
    args[u"hole"_s] = legs[0]["hole"_L1];
    args[u"rotation"_s] = m_preview.value(u"rotation");
    if (m_preview.value(u"span").isDouble() && legs.size() == 2)
        args[u"to_hole"_s] = legs[1]["hole"_L1];
    const auto name = args.value(u"part").toString();
    emit commandWanted(u"place_in_holes"_s, args);
    if (!name.isEmpty() && !isHolding())
        select(name);
}

void BoardPaper::turnInHoles() {
    const auto from = isHolding() ? m_preview.value(u"rotation").toDouble(m_held.value(u"rotation").toDouble()) : part(m_selected)[u"rotation"].toDouble();
    const double to = std::fmod(from + 90, 360);
    if (!isHolding()) {
        emit commandWanted(u"place_in_holes"_s, {{u"part"_s, m_selected}, {u"rotation"_s, to}});
        return;
    }
    m_held[u"rotation"_s] = to;
    ask();
}

bool BoardPaper::wantsHoleKey(const QKeyEvent &event) const {
    switch (event.key()) {
    case Qt::Key_R:
        return isHolding() || !part(m_selected).isEmpty();
    case Qt::Key_Backspace:
    case Qt::Key_Delete:
        return isWiring() || (!isHolding() && (!part(m_selected).isEmpty() || !wire(m_selected).isEmpty()));
    case Qt::Key_Left:
    case Qt::Key_Right:
    case Qt::Key_Up:
    case Qt::Key_Down:
        return true;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return isHolding() || !m_cursor.isEmpty();
    default:
        return false;
    }
}

// trace: SCR-ELEC-01.A1, R-ELEC-005.C5
void BoardPaper::pressHoleKey(const QKeyEvent &event) {
    switch (event.key()) {
    case Qt::Key_R:
        turnInHoles();
        return;
    case Qt::Key_Backspace:
    case Qt::Key_Delete:
        if (isWiring())
            takeWireBack();
        else
            removeSelected();
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (isHolding()) {
            putDown();
        } else if (const auto *hole = m_sheet.named(m_cursor)) {
            if (isLinkTool()) {
                m_isByKeys = true;
                pressLinkKey(*hole);
            } else if (const auto id = partAt(*hole); !id.isEmpty()) {
                m_isByKeys = true;
                hold({{u"part"_s, id}});
                say(tr("%1 is picked up. Move it with the arrow keys, R turns it, Enter puts it down.").arg(id));
            }
        }
        return;
    default:
        break;
    }
    const int turned = m_isUnderside ? -1 : 1; // the first column is on the right there
    const int right = event.key() == Qt::Key_Right ? turned : event.key() == Qt::Key_Left ? -turned : 0;
    const int up = event.key() == Qt::Key_Up ? 1 : event.key() == Qt::Key_Down ? -1 : 0;
    const auto *from = m_sheet.named(m_cursor);
    if (from) {
        moveCursor(*m_sheet.next(*from, right, up));
        return;
    }
    const auto legs = part(m_selected)[u"legs"].toArray(); // the first key only shows the cursor
    const auto *start = legs.isEmpty() ? m_sheet.named(u"a1"_s) : m_sheet.named(legs[0]["hole"_L1].toString());
    moveCursor(start ? *start : m_sheet.holes().first());
}

void BoardPaper::moveCursor(const BoardHole &hole) {
    m_cursor = hole.name;
    m_isByKeys = true;
    if (const auto at = toWidget(hole.at); !rect().contains(at.toPoint())) {
        m_middle = hole.at;
        m_isMoved = true;
    }
    if (isHolding()) {
        m_pointer = hole.at;
        ask();
    } else {
        lightHole(&hole);
        say(note());
    }
    update();
}

// Drawing -----------------------------------------------------------------------------------------------------------------------------

/** The board with all its holes is drawn once and kept: the pointer lights other holes many times a second. */
void BoardPaper::paintHoles(QPainter &painter) {
    const auto view = QTransform::fromTranslate(toWidget({}).x(), toWidget({}).y()).scale(m_isUnderside ? -m_zoom : m_zoom, -m_zoom);
    const double ratio = devicePixelRatioF();
    if (m_background.isNull() || m_backgroundView != view || m_background.size() != size() * ratio) {
        m_background = QPixmap(size() * ratio);
        m_background.setDevicePixelRatio(ratio);
        m_background.fill(viewColours(palette()).background);
        m_backgroundView = view;
        QPainter drawing(&m_background);
        drawing.setRenderHint(QPainter::Antialiasing);
        m_sheet.draw(drawing, view, font());
    }
    painter.drawPixmap(0, 0, m_background);
    const bool movesPart = isMoving();
    lightNext(painter, view);
    lightNet(painter, view);
    if (const int lit = litGroup(); lit >= 0 && !movesPart)
        m_sheet.light(painter, view, lit);

    const auto moved = isHolding() ? m_held.value(u"part").toString() : movesPart ? m_drag.id : QString();
    const auto ghost = movesPart ? m_preview.value(u"drawing").toObject() : QJsonObject();
    const auto parts = m_board.value(u"parts").toArray();
    painter.save();
    painter.setTransform(view, true);
    for (const auto &one : parts) {
        if (!ghost.isEmpty() && one["part"_L1].toString() == moved)
            continue;
        auto part = one.toObject();
        if (m_isUnderside) { // seen through the board: dashed and pale
            part[u"side"_s] = u"bottom"_s;
            painter.setOpacity(0.55);
        }
        drawPart(painter, part, false);
    }
    if (!ghost.isEmpty())
        drawPart(painter, ghost, true);
    painter.restore();
    painter.setPen(Qt::NoPen);
    painter.setBrush(INK);
    for (const auto &one : parts) {
        if (!ghost.isEmpty() && one["part"_L1].toString() == moved)
            continue;
        const auto legs = one["legs"_L1].toArray();
        for (const auto &leg : legs)
            if (const auto *hole = m_sheet.named(leg["hole"_L1].toString()))
                painter.drawEllipse(view.map(hole->at), 0.55 * m_zoom, 0.55 * m_zoom);
    }
    drawLinks(painter, view);
    drawLabels(painter);
    if (movesPart) {
        const auto legs = m_preview.value(u"legs").toArray();
        for (const auto &leg : legs)
            drawLegMark(painter, view.map(QPointF(leg["x"_L1].toDouble(), leg["y"_L1].toDouble())), 0.42 * HoleSheet::PITCH * m_zoom, leg["good"_L1].toBool());
    }
    if (const auto *hole = m_sheet.named(m_cursor); hole && hasFocus() && m_isByKeys) {
        const double half = 0.55 * HoleSheet::PITCH * m_zoom;
        const auto at = view.map(hole->at);
        painter.setPen(lineOf(AIRWIRE, scaled(2.0), Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(at.x() - half, at.y() - half, 2 * half, 2 * half));
    }
    drawNote(painter);
}

/** The words at the pointer: why the part does not fit here, or what the lit holes join (E4, E5). */
void BoardPaper::drawNote(QPainter &painter) const {
    auto text = note();
    if (text.isEmpty())
        return;
    const auto *over = m_sheet.named(m_over);
    const bool isReason = isMoving();
    const auto at = toWidget(isReason || !over ? (m_drag.what == Dragged::None ? m_pointer : m_drag.now) : over->at);
    if (isReason)
        text.prepend(u"⚠ "_s);
    const double margin = scaled(7.0);
    painter.setFont(font());
    painter.setPen(INK); // first: without a pen Qt measures nothing
    const auto size = painter.boundingRect(QRectF(0, 0, std::min(scaled(340.0), width() - 4 * margin), 1000), Qt::TextWordWrap, text).size() + QSizeF(2 * margin, 2 * margin);
    QRectF box(at + QPointF(scaled(16.0), scaled(18.0)), size);
    if (box.right() > width() - 2)
        box.moveRight(width() - 2);
    if (box.bottom() > height() - 2)
        box.moveBottom(at.y() - scaled(16.0));
    box.moveTopLeft({std::max(box.left(), 2.0), std::max(box.top(), 2.0)});
    painter.setPen(QPen(isReason ? WRONG : INK, scaled(1.5)));
    painter.setBrush(isReason ? QColor(0xff, 0xef, 0xee) : QColor(0xff, 0xfc, 0xe8));
    painter.drawRoundedRect(box, scaled(4.0), scaled(4.0));
    painter.setPen(isReason ? WRONG.darker(125) : INK);
    painter.drawText(box.adjusted(margin, margin, -margin, -margin), Qt::TextWordWrap, text);
}
