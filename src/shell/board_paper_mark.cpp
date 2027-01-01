/**
 * @file
 * The part of BoardPaper that says what of the circuit is chosen on a board, and lights what is chosen in another view (UXR-ELEC-001).
 */
#include "board_paper.h"
#include "board_paper_shared.h"
#include "interface_scale.h"

#include <QPainter>

#include <algorithm>
#include <limits>

using namespace Qt::StringLiterals;
using namespace board_drawing;

namespace {

constexpr double ON_HOLE = 1.0; ///< How far from a hole a click still means it, in mm.
constexpr double REACH = 6;     ///< The same for a dashed line, in pixels.

} // namespace

/** What the selected thing is in the circuit: a part, or the net of a trace, a via or a wire. Mounting holes and areas are nothing in it. */
CircuitMark BoardPaper::markOfSelected() const {
    if (m_selected.isEmpty())
        return {};
    if (!part(m_selected).isEmpty())
        return {.part = m_selected};
    for (const auto &found : {trace(m_selected), entry(u"vias", m_selected), jumper(m_selected), wire(m_selected)})
        if (const auto net = found[u"net"].toString(); !net.isEmpty())
            return {.net = net};
    return {};
}

/** What of the circuit is at a point where nothing can be selected: a connection still to make, or the net of a hole. */
// trace: R-ELEC-014.C3
CircuitMark BoardPaper::markAt(const QPointF &at) const {
    if (isProto()) {
        const auto open = connectionAt(at);
        const auto *hole = m_sheet.nearest(at, ON_HOLE);
        if (!open.isEmpty() && !hole) {
            CircuitMark mark{.net = open[u"net"].toString()};
            for (const auto end : {u"from", u"to"})
                if (const auto pin = open[end][u"pin"].toString(); !pin.isEmpty())
                    mark.pins << pin;
            return mark;
        }
        if (hole)
            if (const auto nets = m_sheet.joined(hole->group)[u"nets"].toArray(); !nets.isEmpty())
                return {.net = nets.first()["id"_L1].toString()};
        return {};
    }
    const auto wires = m_board[u"airwires"].toArray();
    double least = REACH * pixel();
    CircuitMark mark;
    for (const auto &wire : wires) {
        if (!wire["start"_L1].isArray() || !wire["end"_L1].isArray())
            continue;
        if (const double away = distance(nearestOn(pointOf(wire["start"_L1]), pointOf(wire["end"_L1]), at), at); away <= least) {
            least = away;
            mark = {.net = wire["net"_L1].toString(), .pins = {wire["from"_L1].toString(), wire["to"_L1].toString()}};
        }
    }
    return mark;
}

/** Lights what is chosen in the circuit. A part of it is selected here too; what was selected and is something else no longer is. */
// trace: UXR-ELEC-001.C1
void BoardPaper::setMark(const CircuitMark &mark) {
    m_mark = mark;
    const auto here = markOfSelected();
    if (!mark.part.isEmpty())
        select(part(mark.part).isEmpty() ? QString() : mark.part);
    else if (!here.isEmpty() && here.net != mark.net)
        select({});
    update();
}

QStringList BoardPaper::litParts() const {
    QStringList lit;
    const auto parts = m_board[u"parts"].toArray();
    for (const auto &one : parts)
        if (const auto name = one["part"_L1].toString(); m_mark.parts.contains(name))
            lit << name;
    return lit;
}

/** The holes of the lit net. */
void BoardPaper::lightNet(QPainter &painter, const QTransform &view) const {
    if (m_mark.net.isEmpty())
        return;
    const auto joined = m_board[u"joined"].toArray();
    for (int group = 0; group < joined.size(); ++group) {
        const auto nets = joined[group]["nets"_L1].toArray();
        if (std::ranges::any_of(nets, [this](const auto &net) { return net["id"_L1].toString() == m_mark.net; }))
            m_sheet.light(painter, view, group);
    }
}

/** Marks copper that joins nets which the circuit keeps apart: with a red line around it, and in words, as colour alone says nothing to some. */
// trace: R-ELEC-014.C6
void BoardPaper::drawExtras(QPainter &painter) const {
    const auto extras = m_board[u"extras"].toArray();
    painter.setBrush(Qt::NoBrush);
    for (const auto &extra : extras) {
        const auto item = extra["item"_L1].toString();
        const auto found = trace(item);
        if (const auto points = pointsOf(found[u"points"]); points.size() > 1) {
            QPolygonF line;
            for (const auto &point : points)
                line << toWidget(point);
            painter.setPen(lineOf(WRONG, scaled(1.5)));
            painter.drawPath(pathOf(line, found[u"width"].toDouble() / 2 * m_zoom + scaled(3.0)));
        }
    }
    for (const auto &extra : extras) {
        const auto at = toWidget({extra["x"_L1].toDouble(), extra["y"_L1].toDouble()});
        painter.setPen(lineOf(WRONG, scaled(2.0)));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(at, scaled(7.0), scaled(7.0));
        drawTag(painter, at + QPointF(scaled(8.0), -scaled(28.0)), extraWords(), WRONG);
    }
}

QString BoardPaper::extraWords() { return u"⚠ "_s + tr("Extra connection"); }
