/**
 * @file
 * The part of BoardPaper that shows the jumpers of a board to mill (R-ELEC-018): the two pads of each, and its wire as a dashed arc.
 */
#include "board_paper.h"
#include "board_paper_shared.h"
#include "interface_scale.h"

#include <QPainter>

#include <algorithm>
#include <optional>

using namespace Qt::StringLiterals;
using namespace board_drawing;

namespace {

constexpr double REACH = 6; ///< How near to the arc a click means it, in pixels.
constexpr double BOW = 0.5; ///< How far the control point of the arc is from the straight line, as a share of its length.

/** The arc from pad to pad, which bows away from the straight line so that it cannot be taken for a connection still to make. */
QPainterPath arcOf(const QPolygonF &ends) {
    const auto along = ends[1] - ends[0];
    QPainterPath path(ends[0]);
    path.quadTo((ends[0] + ends[1]) / 2 + BOW * QPointF(-along.y(), along.x()), ends[1]);
    return path;
}

} // namespace

QString BoardPaper::jumperPadAt(const QPointF &at) const {
    const auto jumpers = m_board[u"jumpers"].toArray();
    for (const auto &one : jumpers) {
        const auto ends = pointsOf(one["points"_L1]);
        for (const auto &end : ends)
            if (distance(end, at) <= one["size"_L1].toDouble() / 2)
                return one["id"_L1].toString();
    }
    return {};
}

QString BoardPaper::jumperArcAt(const QPointF &at) const {
    constexpr int PIECES = 24;
    const auto jumpers = m_board[u"jumpers"].toArray();
    for (const auto &one : jumpers) {
        const auto arc = arcOf(pointsOf(one["points"_L1]));
        for (int piece = 0; piece < PIECES; ++piece)
            if (distance(nearestOn(arc.pointAtPercent(double(piece) / PIECES), arc.pointAtPercent(double(piece + 1) / PIECES), at), at) <= REACH * pixel())
                return one["id"_L1].toString();
    }
    return {};
}

std::optional<QPointF> BoardPaper::jumperCopperAt(const QPointF &at) const {
    const auto jumpers = m_board[u"jumpers"].toArray();
    for (const auto &one : jumpers) {
        const auto ends = pointsOf(one["points"_L1]);
        for (const auto &end : ends)
            if (distance(end, at) <= std::max(one["size"_L1].toDouble() / 2, REACH * pixel()))
                return end;
    }
    return std::nullopt;
}

bool BoardPaper::isLitJumper(const QJsonObject &jumper) const {
    return jumper[u"id"].toString() == m_selected || (!m_mark.net.isEmpty() && jumper[u"net"].toString() == m_mark.net);
}

/** The rings or the holes of the pads, with the brush that is set; they are on every side with copper. */
void BoardPaper::drawJumperPads(QPainter &painter, QStringView measure) const {
    const auto jumpers = m_board[u"jumpers"].toArray();
    const auto pen = painter.pen();
    for (const auto &value : jumpers) {
        const auto one = value.toObject();
        const double radius = one[measure].toDouble() / 2;
        painter.setPen(measure == u"size" && isLitJumper(one) ? lineOf(AIRWIRE, 4 * pixel()) : pen);
        const auto ends = pointsOf(one[u"points"]);
        for (const auto &end : ends)
            painter.drawEllipse(end, radius, radius);
    }
    painter.setPen(pen);
}

// trace: R-ELEC-018.C10
void BoardPaper::drawJumperArcs(QPainter &painter) const {
    painter.setBrush(Qt::NoBrush);
    const auto jumpers = m_board[u"jumpers"].toArray();
    for (const auto &value : jumpers) {
        const auto one = value.toObject();
        const bool isLit = isLitJumper(one);
        painter.setPen(lineOf(isLit ? AIRWIRE : INK, (isLit ? 2.5 : 1.8) * pixel(), Qt::DashLine));
        painter.drawPath(arcOf(pointsOf(one[u"points"])));
    }
}

/** The names, each at the top of its arc. */
void BoardPaper::drawJumperNames(QPainter &painter) const {
    const auto jumpers = m_board[u"jumpers"].toArray();
    for (const auto &value : jumpers) {
        const auto one = value.toObject();
        painter.setPen(isLitJumper(one) ? AIRWIRE.darker(130) : INK);
        const auto top = toWidget(arcOf(pointsOf(one[u"points"])).pointAtPercent(0.5));
        painter.drawText(QRectF(top - QPointF(30, scaled(20.0)), QSizeF(60, scaled(18.0))), Qt::AlignCenter, one[u"id"].toString());
    }
}
