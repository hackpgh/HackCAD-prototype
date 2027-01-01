/**
 * @file
 * The part of BoardPaper that paints the board that is milled (SCR-ELEC-02): copper, holes, parts and what lies over them.
 */
#include "board_paper.h"
#include "board_paper_shared.h"
#include "interface_scale.h"
#include "theme.h"

#include <QFontMetricsF>
#include <QPainter>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <iterator>
#include <utility>

using namespace Qt::StringLiterals;
using namespace board_drawing;

namespace {

const QColor BOARD(0xbf, 0xe3, 0xcb), BOARD_EDGE(0x3f, 0x8f, 0x5d), TOP(0xc4, 0x78, 0x2f), BOTTOM(0x8a, 0x4a, 0x6b), OTHER_SIDE(0x4a, 0x50, 0x58),
    HOLE(0xf7, 0xf8, 0xfa), HOLE_EDGE(0x6b, 0x4a, 0x20), GUIDE(0xb0, 0x20, 0x90);

} // namespace

// Drawing -----------------------------------------------------------------------------------------------------------------------------

void BoardPaper::paintEvent(QPaintEvent *) {
    placeChips();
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
    drawCase(painter);
    painter.restore();
    drawCaseTag(painter);
    drawLabels(painter);
    drawGapTexts(painter);
    drawExtras(painter);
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

/** The parts that are not being dragged, whose pads and holes are drawn where they are. */
QJsonArray BoardPaper::restingParts() const {
    QJsonArray result;
    const auto parts = m_board[u"parts"].toArray();
    for (const auto &part : parts)
        if (m_drag.what != Dragged::Part || !m_drag.started || part["part"_L1].toString() != m_drag.id)
            result.append(part);
    return result;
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
        if (one[u"id"].toString() == m_selected || (!m_mark.net.isEmpty() && one[u"net"].toString() == m_mark.net))
            drawTrace(painter, points, one[u"width"].toDouble() + 4 * pixel(), AIRWIRE);
        drawTrace(painter, points, one[u"width"].toDouble(), isMoving && !m_preview[u"faults"].toArray().isEmpty() ? WRONG : colour);
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(colour);
    const auto parts = restingParts();
    for (const auto &part : parts) {
        const auto pads = part["pads"_L1].toArray();
        for (const auto &pad : pads)
            if (pad[top ? "top"_L1 : "bottom"_L1].toBool()) {
                const bool lit = !m_mark.net.isEmpty() && pad["net"_L1].toString() == m_mark.net;
                painter.setPen(lit ? lineOf(AIRWIRE, 4 * pixel()) : QPen(Qt::NoPen));
                painter.drawPath(flatPath(pad["copper"_L1]));
            }
    }
    const auto vias = m_board[u"vias"].toArray();
    for (const auto &via : vias) {
        const double radius = via["size"_L1].toDouble() / 2;
        painter.setPen(via["id"_L1].toString() == m_selected || (!m_mark.net.isEmpty() && via["net"_L1].toString() == m_mark.net) ? lineOf(AIRWIRE, 2 * pixel()) : QPen(Qt::NoPen));
        painter.drawEllipse(QPointF(via["x"_L1].toDouble(), via["y"_L1].toDouble()), radius, radius);
    }
    painter.setPen(Qt::NoPen);
    drawJumperPads(painter, u"size");
}

void BoardPaper::drawHoles(QPainter &painter) const {
    if (!isShown(Drill))
        return;
    painter.setPen(lineOf(HOLE_EDGE, pixel()));
    painter.setBrush(HOLE);
    const auto parts = restingParts();
    for (const auto &part : parts) {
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
    drawJumperPads(painter, u"drill");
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
    const bool top = isTop(part, u"side"), isChosen = !isGhost && isLit(part[u"part"].toString());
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
    drawJumperArcs(painter);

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
    painter.setPen(lineOf(DOUBT, 2 * pixel()));
    for (const auto &gap : m_gaps)
        painter.drawEllipse(gap.at, 11 * pixel(), 11 * pixel());
}

/** What is wrong at each narrow gap, while there are few enough to read. */
// trace: R-ELEC-016.C7, SCR-ELEC-02.E18
void BoardPaper::drawGapTexts(QPainter &painter) const {
    constexpr int MOST = 8;
    QList<Gap> seen;
    std::ranges::copy_if(m_gaps, std::back_inserter(seen), [this](const Gap &gap) { return rect().contains(toWidget(gap.at).toPoint()); });
    if (seen.size() > MOST)
        return;
    painter.setFont(smallFont(font()));
    for (const auto &gap : std::as_const(seen)) {
        auto box = QRectF(QFontMetricsF(painter.font()).boundingRect(gap.text)).adjusted(-4, -2, 4, 2);
        box.moveTopLeft(toWidget(gap.at) + QPointF(14, -box.height() / 2));
        box.moveRight(std::min(box.right(), width() - 4.0));
        painter.fillRect(box, palette().color(QPalette::ToolTipBase));
        painter.setPen(palette().color(QPalette::ToolTipText));
        painter.drawText(box, Qt::AlignCenter, gap.text);
    }
}

void BoardPaper::drawLabels(QPainter &painter) const {
    if (!isShown(Silkscreen))
        return;
    painter.setFont(smallFont(font()));
    const auto parts = m_board[u"parts"].toArray();
    for (const auto &part : parts) {
        const auto box = pointsOf(part["outline"_L1]).boundingRect();
        painter.setPen(isLit(part["part"_L1].toString()) ? AIRWIRE.darker(130) : INK);
        painter.drawText(QRectF(toWidget(box.center()) - QPointF(60, 12), QSizeF(120, 24)), Qt::AlignCenter, part["part"_L1].toString());
    }
    drawJumperNames(painter);
}
