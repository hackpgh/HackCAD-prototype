/**
 * @file
 * The part of BoardPaper that connects on a board with holes (SCR-ELEC-01): wires, solder bridges and cuts in strips, the connections
 * still to make with the next one, and the board turned over.
 */
#include "board_paper.h"
#include "board_paper_shared.h"
#include "board_words.h"
#include "interface_scale.h"

#include <QHash>
#include <QPainter>
#include <QSet>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;
using namespace board_drawing;

namespace {

constexpr double PITCH = HoleSheet::PITCH;
constexpr double ON_HOLE = 0.6 * PITCH; ///< How far beside a hole a click still means it, in mm.
constexpr double WIRE = 0.9;            ///< The width of a wire as it is drawn, in mm.
constexpr double BOW = 0.14;            ///< How far a flexible wire leaves the straight line, as a part of its length.
const QColor SOLDER(0xc3, 0xc9, 0xd0), BARE(0xf4, 0xe6, 0xca);

/** The colour of a wire by the name that the core gives it (R-ELEC-006 C5). */
QColor colourOf(const QString &name) {
    static const QHash<QString, QColor> colours{{u"red"_s, {0xd9, 0x2b, 0x2b}},    {u"black"_s, {0x20, 0x20, 0x22}}, {u"yellow"_s, {0xf2, 0xc4, 0x1d}}, {u"green"_s, {0x2e, 0x9e, 0x48}},
                                                {u"orange"_s, {0xee, 0x82, 0x1b}}, {u"white"_s, {0xfa, 0xfa, 0xfa}}, {u"purple"_s, {0x8a, 0x45, 0xc0}}, {u"brown"_s, {0x8a, 0x55, 0x2c}},
                                                {u"pink"_s, {0xf0, 0x86, 0xb4}},   {u"turquoise"_s, {0x20, 0xb3, 0xb3}}};
    return colours.value(name, QColor(0x8c, 0x92, 0x99));
}

/** What a connection is called while the list of them changes: by its two ends. */
QString keyOf(const QJsonObject &connection) { return board_words::endOf(connection[u"from"].toObject()) + u'|' + board_words::endOf(connection[u"to"].toObject()); }

QPointF placeOf(const QJsonValue &end) { return {end["x"_L1].toDouble(), end["y"_L1].toDouble()}; }

/** A line through these points, each part of it a little bowed. */
QPolygonF bowed(const QPolygonF &points) {
    constexpr int PARTS = 12;
    QPolygonF result{points.first()};
    for (qsizetype i = 1; i < points.size(); ++i) {
        const auto from = points[i - 1], along = points[i] - from;
        const QPointF aside(-along.y() * BOW, along.x() * BOW);
        for (int k = 1; k <= PARTS; ++k) {
            const double share = double(k) / PARTS;
            result << from + along * share + aside * (4 * share * (1 - share));
        }
    }
    return result;
}

} // namespace

// What there is -----------------------------------------------------------------------------------------------------------------------

QString BoardPaper::wireId(const QJsonObject &wire) { return wire[u"from"].toString() + u" → "_s + wire[u"to"].toString(); }

QJsonObject BoardPaper::wire(const QString &id) const {
    const auto wires = m_board[u"wires"].toArray();
    const auto found = std::ranges::find_if(wires, [&](const QJsonValue &one) { return wireId(one.toObject()) == id; });
    return found == wires.end() ? QJsonObject() : found->toObject();
}

QPolygonF BoardPaper::holesAt(const QStringList &names) const {
    QPolygonF result;
    for (const auto &name : names)
        if (const auto *hole = m_sheet.named(name))
            result << hole->at;
    return result;
}

/** The line of a wire in mm, as it is drawn and as it is clicked. */
QPolygonF BoardPaper::lineOfWire(const QJsonObject &wire) const {
    QStringList names{wire[u"from"].toString()};
    const auto bends = wire[u"bends"].toArray();
    for (const auto &bend : bends)
        names << bend.toString();
    names << wire[u"to"].toString();
    const auto points = holesAt(names);
    return points.size() > 1 && wire[u"style"].toString() == "flexible"_L1 ? bowed(points) : points;
}

/** The wire at a point, on the side that is shown; empty when there is none. */
QString BoardPaper::wireAt(const QPointF &at) const {
    QString found;
    double least = std::max(0.3 * PITCH, 3 * pixel());
    const auto wires = m_board[u"wires"].toArray();
    for (const auto &one : wires) {
        const auto wire = one.toObject();
        if (isTop(wire, u"side") == m_isUnderside)
            continue;
        const auto line = lineOfWire(wire);
        for (qsizetype i = 1; i < line.size(); ++i)
            if (const double by = distance(nearestOn(line[i - 1], line[i], at), at); by <= least) {
                least = by;
                found = wireId(wire);
            }
    }
    return found;
}

QList<QJsonObject> BoardPaper::unmade() const {
    QList<QJsonObject> result;
    const auto connections = m_board[u"connections"].toArray();
    for (const auto &one : connections)
        if (!one["made"_L1].toBool())
            result << one.toObject();
    return result;
}

QJsonObject BoardPaper::connectionAt(const QPointF &at) const {
    QJsonObject found;
    double least = std::max(0.3 * PITCH, 5 * pixel());
    const auto open = unmade();
    for (const auto &one : open)
        if (const double by = distance(nearestOn(placeOf(one[u"from"]), placeOf(one[u"to"]), at), at); by <= least) {
            least = by;
            found = one;
        }
    return found;
}

QJsonObject BoardPaper::nextConnection() const {
    if (m_tool != Tool::Wire)
        return {};
    const auto open = unmade();
    return open.isEmpty() ? QJsonObject() : open[std::clamp<qsizetype>(m_next, 0, open.size() - 1)];
}

/** After the board changed: the connection that was next stays it, or the one that is now in its place is. */
// trace: R-ELEC-007.C4
void BoardPaper::followNext() {
    const auto open = unmade();
    const auto same = std::ranges::find(open, m_nextKey, &keyOf);
    if (same != open.end())
        m_next = int(same - open.begin());
    else if (m_next >= open.size())
        m_next = 0;
    tellNext();
}

/** Remembers which one is next, and says it when it is another. */
void BoardPaper::tellNext() {
    const auto next = nextConnection();
    const auto key = next.isEmpty() ? QString() : keyOf(next);
    if (key == m_nextKey)
        return;
    m_nextKey = key;
    if (!key.isEmpty())
        say(tr("Next: %1").arg(board_words::connectionText(next)));
    emit nextChanged();
    update();
}

// trace: R-ELEC-007.C5
bool BoardPaper::skipNext(bool forward) {
    const auto count = int(unmade().size());
    if (m_tool != Tool::Wire || count == 0)
        return false;
    m_next = (m_next + (forward ? 1 : count - 1)) % count;
    tellNext();
    return true;
}

void BoardPaper::setNext(int place) {
    m_next = place;
    tellNext();
}

/** Whether something is in a hole, so that no wire can end there. The pad of a leg can take one more on the underside. */
bool BoardPaper::isTaken(const QString &hole) const {
    const auto holds = [&](const QJsonValue &one, QLatin1StringView key) { return one[key].toString() == hole; };
    if (m_board[u"cuts"].toArray().contains(hole))
        return true;
    const auto wires = m_board[u"wires"].toArray(), parts = m_board[u"parts"].toArray();
    if (std::ranges::any_of(wires, [&](const QJsonValue &wire) { return holds(wire, "from"_L1) || holds(wire, "to"_L1); }))
        return true;
    return !m_isUnderside && std::ranges::any_of(parts, [&](const QJsonValue &part) {
        const auto legs = part["legs"_L1].toArray();
        return std::ranges::any_of(legs, [&](const QJsonValue &leg) { return holds(leg, "hole"_L1); });
    });
}

// trace: R-ELEC-006.C9, UXR-ELEC-004.C1
void BoardPaper::setUnderside(bool underside) {
    if (underside == m_isUnderside)
        return;
    giveUp();
    m_isUnderside = underside;
    m_middle = {-m_middle.x(), m_middle.y()}; // what was in the middle of the view is not, but the board is where it was
    say(underside ? tr("Underside (flipped on X)") : tr("The top of the board"));
    emit layersChanged();
    update();
}

// Connecting -------------------------------------------------------------------------------------------------------------------------

/** A click on a hole with the Wire tool; `bends` goes round it instead of ending there. */
// trace: R-ELEC-006.C1, SCR-ELEC-01.I4
void BoardPaper::clickWire(const BoardHole &hole, bool bends) {
    if (m_wire.isEmpty()) {
        if (isTaken(hole.name)) {
            emit told(tr("%1 is not free. Start in a free hole that is joined to it.").arg(hole.name));
            return;
        }
        m_wire = {hole.name};
        say(tr("The wire starts in %1").arg(hole.name));
        changed();
        return;
    }
    if (m_wire.contains(hole.name))
        return;
    if (bends) {
        m_wire << hole.name;
        changed();
        return;
    }
    emit commandWanted(u"add_wire"_s, {{u"from"_s, m_wire.first()},
                                       {u"to"_s, hole.name},
                                       {u"bends"_s, QJsonArray::fromStringList(m_wire.mid(1))},
                                       {u"style"_s, m_isFlexible ? u"flexible"_s : u"flat"_s},
                                       {u"side"_s, m_isUnderside ? u"bottom"_s : u"top"_s}});
}

/** Takes the trail of solder on to the pad under the pointer, pad by pad; back over the last pad it gets shorter. */
// trace: SCR-ELEC-01.I5
void BoardPaper::trailTo(const QPointF &at) {
    const auto *to = m_sheet.nearest(at, 0.45 * PITCH);
    if (!to || m_trail.isEmpty())
        return;
    constexpr int MOST = 200; // pads that one movement of the pointer goes over
    for (int step = 0; step < MOST && m_trail.last() != to->name; ++step) {
        const auto *last = m_sheet.named(m_trail.last());
        const auto by = to->at - last->at;
        const bool isAcross = std::abs(by.x()) >= std::abs(by.y());
        const auto *next = m_sheet.next(*last, isAcross ? (by.x() > 0 ? 1 : -1) : 0, isAcross ? 0 : (by.y() > 0 ? 1 : -1));
        if (next == last)
            break;
        if (m_trail.size() > 1 && m_trail[m_trail.size() - 2] == next->name)
            m_trail.removeLast();
        else
            m_trail << next->name;
    }
    update();
}

/** The pointer went up: a trail over several pads, or a click between two of them. */
// trace: R-ELEC-006.C6
void BoardPaper::endTrail(const QPointF &at) {
    auto pads = std::exchange(m_trail, {});
    if (pads.size() == 1) {
        const auto *one = m_sheet.named(pads.first());
        const auto by = at - one->at;
        const bool isAcross = std::abs(by.x()) >= std::abs(by.y());
        const auto *other = m_sheet.next(*one, isAcross ? (by.x() > 0 ? 1 : -1) : 0, isAcross ? 0 : (by.y() > 0 ? 1 : -1));
        if (std::hypot(by.x(), by.y()) < 0.2 * PITCH || other == one) {
            changed();
            emit told(tr("Click between two pads, or drag over several."));
            return;
        }
        pads << other->name;
    } else if (pads.size() == 2 && isBridged(pads[0], pads[1])) { // dragged over solder that is there; only a click takes it away
        changed();
        return;
    }
    emit commandWanted(u"solder_bridge"_s, {{u"holes"_s, QJsonArray::fromStringList(pads)}});
    changed();
}

bool BoardPaper::isBridged(const QString &one, const QString &other) const {
    const auto bridges = m_board[u"bridges"].toArray();
    return std::ranges::any_of(bridges, [&](const QJsonValue &bridge) {
        const auto from = bridge["from"_L1].toString(), to = bridge["to"_L1].toString();
        return (from == one && to == other) || (from == other && to == one);
    });
}

void BoardPaper::pressLinks(const QPointF &at, bool shift) {
    m_isByKeys = false;
    m_pointer = at;
    const auto *hole = m_sheet.nearest(at, ON_HOLE);
    if (!hole)
        return;
    if (m_tool == Tool::Wire) {
        clickWire(*hole, shift);
    } else if (m_tool == Tool::CutStrip) {
        emit commandWanted(u"cut_strip"_s, {{u"hole"_s, hole->name}});
    } else {
        m_trail = {hole->name};
        m_isTrailing = true;
        changed();
    }
}

/** Enter at the cursor of the arrow keys, which does what a click does. */
// trace: SCR-ELEC-01.A1
void BoardPaper::pressLinkKey(const BoardHole &hole) {
    if (m_tool == Tool::Wire) {
        clickWire(hole, false);
    } else if (m_tool == Tool::CutStrip) {
        emit commandWanted(u"cut_strip"_s, {{u"hole"_s, hole.name}});
    } else if (m_trail.isEmpty() || m_trail.first() == hole.name) {
        m_trail = m_trail.isEmpty() ? QStringList{hole.name} : QStringList();
        if (!m_trail.isEmpty())
            say(tr("From %1. Go to a pad beside it and press Enter.").arg(hole.name));
        changed();
    } else {
        emit commandWanted(u"solder_bridge"_s, {{u"holes"_s, QJsonArray{std::exchange(m_trail, {}).first(), hole.name}}});
        changed();
    }
}

void BoardPaper::takeWireBack() {
    if (m_wire.size() < 2) {
        giveUp();
        return;
    }
    m_wire.removeLast();
    changed();
}

// Drawing ----------------------------------------------------------------------------------------------------------------------------

/** Lights all that is joined to both ends of the next connection. */
// trace: UXR-ELEC-002.C1
void BoardPaper::lightNext(QPainter &painter, const QTransform &view) const {
    const auto next = nextConnection();
    if (next.isEmpty())
        return;
    QSet<int> ends;
    for (const auto end : {u"from", u"to"})
        if (const auto *hole = m_sheet.named(next[end]["hole"_L1].toString()))
            ends << m_sheet.joined(hole->group)[u"conductor"].toInt();
    const auto groups = m_board[u"joined"].toArray();
    for (qsizetype i = 0; i < groups.size(); ++i)
        if (ends.contains(groups[i]["conductor"_L1].toInt()))
            m_sheet.light(painter, view, int(i), true);
}

/** Solder over two pads, or over a trail of them that is drawn. */
void BoardPaper::drawSolder(QPainter &painter, const QPolygonF &points, bool isDrawn) const {
    painter.setPen(lineOf(isDrawn ? AIRWIRE : INK, 1.3 * m_zoom + scaled(2.0)));
    painter.drawPolyline(points);
    painter.setPen(lineOf(SOLDER, 1.3 * m_zoom));
    painter.drawPolyline(points);
}

/** A strip that is cut: a bare disc over the hole, with a cross. */
void BoardPaper::drawCut(QPainter &painter, const QPointF &at) const {
    const double radius = 0.46 * PITCH * m_zoom, arm = 0.6 * radius;
    painter.setPen(lineOf(INK, scaled(1.2)));
    painter.setBrush(BARE);
    painter.drawEllipse(at, radius, radius);
    painter.setPen(lineOf(INK, scaled(1.8)));
    painter.drawLine(at + QPointF(-arm, -arm), at + QPointF(arm, arm));
    painter.drawLine(at + QPointF(-arm, arm), at + QPointF(arm, -arm));
    painter.setBrush(Qt::NoBrush);
}

/** One wire: with a dark rim, or dashed when it is on the other side of the board. */
// trace: R-ELEC-006.C5
void BoardPaper::drawWire(QPainter &painter, const QTransform &view, const QJsonObject &wire, bool isExtra) const {
    const auto line = view.map(lineOfWire(wire));
    if (line.size() < 2)
        return;
    const double width = std::max(WIRE * m_zoom, scaled(2.0));
    if (wireId(wire) == m_selected) {
        painter.setPen(lineOf(AIRWIRE, width + scaled(8.0)));
        painter.drawPolyline(line);
    }
    if (isExtra) {
        painter.setPen(lineOf(WRONG, width + scaled(5.0)));
        painter.drawPolyline(line);
    }
    const auto colour = colourOf(wire[u"colour"].toString());
    if (isTop(wire, u"side") == m_isUnderside) {
        painter.setPen(lineOf(INK, scaled(2.0), Qt::DashLine));
        painter.drawPolyline(line);
        return;
    }
    painter.setPen(lineOf(INK, width + scaled(1.6)));
    painter.drawPolyline(line);
    painter.setPen(lineOf(colour, width));
    painter.drawPolyline(line);
    painter.setPen(Qt::NoPen);
    painter.setBrush(INK);
    for (const auto &end : {line.first(), line.last()})
        painter.drawEllipse(end, 0.5 * width, 0.5 * width);
    painter.setBrush(Qt::NoBrush);
}

/** Bridges, cuts, wires and what is not joined yet, over the parts. */
// trace: R-ELEC-007.C2, C4, SCR-ELEC-01.S4
void BoardPaper::drawLinks(QPainter &painter, const QTransform &view) const {
    painter.setBrush(Qt::NoBrush);
    const auto bridges = m_board[u"bridges"].toArray(), cuts = m_board[u"cuts"].toArray(), wires = m_board[u"wires"].toArray(), extras = m_board[u"extras"].toArray();
    QSet<int> extraWires;
    QPolygonF marks;
    for (const auto &extra : extras) {
        const auto kind = extra["kind"_L1].toString();
        const int place = extra["place"_L1].toInt();
        if (kind == "wire"_L1) {
            extraWires << place;
            const auto line = lineOfWire(wires[place].toObject());
            if (!line.isEmpty())
                marks << (line.size() == 2 ? (line[0] + line[1]) / 2 : line[line.size() / 2]);
        } else {
            marks << holesAt({extra["hole"_L1].toString()});
        }
    }
    for (const auto &bridge : bridges)
        drawSolder(painter, view.map(holesAt({bridge["from"_L1].toString(), bridge["to"_L1].toString()})), false);
    if (!m_trail.isEmpty())
        drawSolder(painter, view.map(holesAt(m_trail)), true);
    for (const auto &cut : cuts)
        if (const auto *hole = m_sheet.named(cut.toString()))
            drawCut(painter, view.map(hole->at));
    for (const bool isShownSide : {false, true}) // those of the other side lie below
        for (qsizetype i = 0; i < wires.size(); ++i)
            if (const auto wire = wires[i].toObject(); (isTop(wire, u"side") != m_isUnderside) == isShownSide)
                drawWire(painter, view, wire, extraWires.contains(int(i)));

    const auto next = nextConnection();
    const auto open = unmade();
    for (const auto &one : open) {
        const bool isNext = !next.isEmpty() && one == next;
        painter.setPen(lineOf(AIRWIRE, scaled(isNext ? 3.5 : 1.3), Qt::DashLine));
        painter.drawLine(view.map(placeOf(one[u"from"])), view.map(placeOf(one[u"to"])));
    }
    if (!m_wire.isEmpty()) {
        auto points = holesAt(m_wire);
        const auto *cursor = m_isByKeys ? m_sheet.named(m_cursor) : m_sheet.nearest(m_pointer, ON_HOLE);
        points << (cursor ? cursor->at : m_pointer);
        painter.setPen(lineOf(AIRWIRE, std::max(WIRE * m_zoom, scaled(2.0))));
        painter.drawPolyline(view.map(m_isFlexible ? bowed(points) : points));
    }
    for (const auto &mark : std::as_const(marks))
        drawTag(painter, view.map(mark) + QPointF(scaled(8.0), -scaled(24.0)), u"⚠ "_s + tr("Extra connection"), WRONG);
    if (m_isUnderside)
        drawTag(painter, {scaled(10.0), scaled(10.0)}, tr("Underside (flipped on X)"), INK);
}

/** Words in a small box, whose corner is at `at`. */
void BoardPaper::drawTag(QPainter &painter, const QPointF &at, const QString &words, const QColor &colour) const {
    const double margin = scaled(4.0);
    painter.setFont(font());
    painter.setPen(lineOf(colour, scaled(1.5))); // first: without a pen Qt measures nothing
    const auto size = painter.boundingRect(QRectF(0, 0, 1000, 1000), 0, words).size() + QSizeF(2 * margin, 2 * margin);
    QRectF box(at, size);
    box.moveLeft(std::clamp(box.left(), 0.0, std::max(0.0, width() - size.width())));
    box.moveTop(std::max(box.top(), 0.0));
    painter.setBrush(Qt::white);
    painter.drawRoundedRect(box, scaled(3.0), scaled(3.0));
    painter.drawText(box, Qt::AlignCenter, words);
    painter.setBrush(Qt::NoBrush);
}
