#include "sheet_edges.h"

#include "drawing_page.h"
#include "interface_scale.h"
#include "project.h"
#include "sheet_dimensions.h"
#include "sheet_paper.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QLineF>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include <cmath>
#include <functional>
#include <limits>
#include <numbers>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr double FULL = 2 * std::numbers::pi;

/** How far an arc goes from its start to its end, counter-clockwise. */
double sweepOf(const QList<double> &arc) {
    const double sweep = std::fmod(arc[4] - arc[3], FULL);
    return sweep <= 0 ? sweep + FULL : sweep;
}

/** How far a point is from an item, in mm; infinite beside the ends of an arc, which are corners. */
double distanceTo(const SheetEdge &item, const QPointF &paper) {
    const auto &n = item.numbers;
    if (item.form == u"point"_s && n.size() >= 2)
        return QLineF(paper, {n[0], n[1]}).length();
    if (item.form == u"line"_s && n.size() >= 4)
        return distanceToLine({n[0], n[1]}, {n[2], n[3]}, paper);
    if (n.size() < 3)
        return std::numeric_limits<double>::infinity();
    const auto off = paper - QPointF(n[0], n[1]);
    if (item.form == u"arc"_s && n.size() >= 5) {
        const double past = std::fmod(std::fmod(std::atan2(off.y(), off.x()) - n[3], FULL) + FULL, FULL);
        if (past > sweepOf(n))
            return std::numeric_limits<double>::infinity(); // its ends are corners
    }
    return std::abs(std::hypot(off.x(), off.y()) - n[2]);
}

} // namespace

SheetEdges::SheetEdges(Project &project, DrawingPage &page, std::function<void()> taken)
    : m_page(page), m_taken(std::move(taken)), m_reading(project, u"sheet_edges"_s, [this](const QJsonObject &answer) { take(answer); }) {}

void SheetEdges::start() {
    m_sheet = m_page.sheet();
    m_items.clear();
    m_faces.clear();
    m_areKnown = false;
    read();
}

void SheetEdges::read() {
    if (!m_page.isReading())
        m_reading.read({{u"sheet"_s, m_sheet}}); // when the core is busy the sheet is read again, and then this
}

void SheetEdges::take(const QJsonObject &answer) {
    m_items.clear();
    m_faces.clear();
    for (const auto &value : answer[u"views"].toArray()) {
        const auto view = value.toObject();
        for (const auto &one : view[u"items"].toArray()) {
            const auto item = one.toObject();
            m_items << SheetEdge{view[u"view"].toString(), item[u"form"].toString(), numbersIn(item[u"numbers"]), item[u"of"].toObject()};
        }
        for (const auto &one : view[u"faces"].toArray()) {
            const auto face = one.toObject();
            m_faces << SheetEdge{view[u"view"].toString(), face[u"form"].toString(), numbersIn(face[u"numbers"]), face};
        }
    }
    m_areKnown = true;
    m_taken();
}

/** The item to pick at a point: a corner before an edge, and of each the nearest. A corner is hit from less far, so that a short arc is not lost between its two ends. */
std::optional<SheetEdge> SheetEdges::at(const QPointF &paper) const {
    const double reach = scaled(6.0) / m_page.paper().factor();
    const SheetEdge *found = nullptr;
    double least = reach;
    bool corner = false;
    for (const auto &item : m_items) {
        const bool isCorner = item.form == u"point"_s;
        const double away = distanceTo(item, paper);
        if (away > (isCorner ? reach * 2 / 3 : reach) || (corner && !isCorner) || (corner == isCorner && found && away >= least))
            continue;
        found = &item;
        least = away;
        corner = isCorner;
    }
    return found ? std::optional(*found) : std::nullopt;
}

std::optional<SheetEdge> SheetEdges::faceAt(const QPointF &paper) const {
    double least = scaled(6.0) / m_page.paper().factor();
    const SheetEdge *found = nullptr;
    for (const auto &face : m_faces)
        if (const double away = distanceTo(face, paper); away < least) {
            least = away;
            found = &face;
        }
    return found ? std::optional(*found) : std::nullopt;
}

std::optional<SheetEdge> SheetEdges::pointNear(const QPointF &paper, const QString &view) const {
    double least = scaled(8.0) / m_page.paper().factor();
    const SheetEdge *found = nullptr;
    for (const auto &item : m_items) {
        if (item.form == u"line"_s || item.numbers.size() < 2 || (!view.isEmpty() && item.view != view))
            continue;
        const double away = QLineF(paper, {item.numbers[0], item.numbers[1]}).length();
        if (away < least) {
            least = away;
            found = &item;
        }
    }
    return found ? std::optional(*found) : std::nullopt;
}

void paintSheetEdge(QPainter &painter, const SheetPaper &paper, const SheetEdge &item, double width) {
    const auto &n = item.numbers;
    const double k = paper.factor();
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(SHEET_PICKED, scaled(width), Qt::SolidLine, Qt::RoundCap));
    if (item.form == u"point"_s && n.size() >= 2) {
        painter.setBrush(SHEET_PICKED);
        painter.drawEllipse(paper.screenAt({n[0], n[1]}), scaled(width + 1), scaled(width + 1));
        painter.setBrush(Qt::NoBrush);
    } else if (item.form == u"line"_s && n.size() >= 4) {
        painter.drawLine(paper.screenAt({n[0], n[1]}), paper.screenAt({n[2], n[3]}));
    } else if (n.size() >= 3) {
        const auto middle = paper.screenAt({n[0], n[1]});
        const QRectF round(middle.x() - n[2] * k, middle.y() - n[2] * k, 2 * n[2] * k, 2 * n[2] * k);
        const bool arc = item.form == u"arc"_s && n.size() >= 5;
        QPainterPath path;
        path.arcMoveTo(round, arc ? n[3] * 360 / FULL : 0);
        path.arcTo(round, arc ? n[3] * 360 / FULL : 0, arc ? sweepOf(n) * 360 / FULL : 360);
        painter.drawPath(path);
    }
}
