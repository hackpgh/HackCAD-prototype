#include "dimension_tool.h"

#include "drawing_page.h"
#include "interface_scale.h"
#include "project.h"
#include "sheet_dimensions.h"

#include <QJsonValue>
#include <QLineF>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

const QColor PICKED(0x1e, 0x6f, 0xd9);
constexpr double FULL = 2 * std::numbers::pi;

/** How far an arc goes from its start to its end, counter-clockwise. */
double sweepOf(const QList<double> &arc) {
    const double sweep = std::fmod(arc[4] - arc[3], FULL);
    return sweep <= 0 ? sweep + FULL : sweep;
}

} // namespace

DimensionTool::DimensionTool(Project &project, DrawingPage &page)
    : QObject(&page), m_project(project), m_page(page),
      m_edges(project, u"sheet_edges"_s, [this](const QJsonObject &answer) { takeEdges(answer); }),
      m_measuring(project, u"dimension_of"_s, [this](const QJsonObject &answer) { takeMeasured(answer); }) {
    connect(&page, &DrawingPage::sheetRead, this, [this] {
        if (!m_on)
            return;
        readEdges();
        if (m_asksAgain)
            measure();
    });
    connect(&page, &DrawingPage::shownChanged, this, [this] {
        if (m_on && m_sheet != m_page.sheet())
            stop(); // another sheet, or none
    });
}

void DimensionTool::turnOn() {
    if (m_page.sheet().isEmpty())
        return;
    m_on = true;
    m_sheet = m_page.sheet();
    m_items.clear();
    m_hasEdges = false;
    m_lit.reset();
    m_early.reset();
    drop();
    m_problem.clear();
    m_page.paper().setTool(this);
    m_page.paper().setFocus();
    readEdges();
    emit changed();
}

void DimensionTool::start() {
    m_repaired = {};
    turnOn();
}

void DimensionTool::startRepair(const QJsonObject &dimension) {
    m_repaired = dimension;
    turnOn();
}

void DimensionTool::stop() {
    if (!m_on)
        return;
    m_on = false;
    m_edges.cancel();
    drop();
    m_early.reset();
    m_problem.clear();
    m_repaired = {};
    m_page.paper().setTool(nullptr);
    emit changed();
}

void DimensionTool::stepBack() {
    if (m_picks.isEmpty())
        return stop();
    drop();
    m_problem.clear();
    emit changed();
}

/** Forgets the picks; the tool goes on. (QJsonObject::value(), as [] of an object that can change adds what is missing.) */
void DimensionTool::drop() {
    m_measuring.cancel();
    m_picks.clear();
    m_measured = m_drawn = {};
    m_label.reset();
    m_asksAgain = false;
    m_newOf = m_repaired.value(u"of").toArray();
    m_wanted.clear();
    for (const auto &index : m_repaired.value(u"gone").toArray())
        m_wanted << index.toInt();
    if (m_newOf.isEmpty()) { // of the model, which becomes a picked one
        m_newOf = {QJsonObject()};
        m_wanted = {0};
    } else if (m_wanted.isEmpty()) {
        for (int i = 0; i < m_newOf.size(); ++i)
            m_wanted << i;
    }
    m_page.paper().update();
}

QString DimensionTool::hint() const {
    if (!m_problem.isEmpty())
        return m_problem;
    if (!m_repaired.isEmpty())
        return tr("Click the edge to measure instead, in the %1 view · Esc keeps the dimension as it is")
            .arg(viewName(m_repaired.value(u"view").toString()).toLower());
    if (m_picks.isEmpty())
        return m_hasEdges ? tr("Click an edge for its length or diameter, or a corner") : tr("Reading the edges of the views…");
    if (m_picks.size() == 1)
        return tr("Click where the label goes, or a second edge or corner for the distance or the angle");
    return tr("Click where the label goes");
}

void DimensionTool::say(const QString &problem) {
    if (problem == m_problem)
        return;
    m_problem = problem;
    emit changed();
}

void DimensionTool::readEdges() {
    if (!m_page.isReading())
        m_edges.read({{u"sheet"_s, m_sheet}}); // when the core is busy the sheet is read again, and then this
}

void DimensionTool::takeEdges(const QJsonObject &answer) {
    m_items.clear();
    for (const auto &value : answer[u"views"].toArray()) {
        const auto view = value.toObject();
        for (const auto &one : view[u"items"].toArray()) {
            const auto item = one.toObject();
            m_items << Item{view[u"view"].toString(), item[u"form"].toString(), numbersIn(item[u"numbers"]), item[u"of"].toObject()};
        }
    }
    m_hasEdges = true;
    m_lit = m_pointer ? itemAt(*m_pointer) : std::nullopt;
    m_page.paper().update();
    emit changed();
    if (const auto early = std::exchange(m_early, std::nullopt))
        press(*early);
}

double DimensionTool::distance(const Item &item, const QPointF &paper) const {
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

/** The item to pick at a point: a corner before an edge, and of each the nearest. A corner is hit from less far, so that a short arc is not lost between its two ends. */
std::optional<DimensionTool::Item> DimensionTool::itemAt(const QPointF &paper) const {
    const double reach = scaled(6.0) / m_page.paper().factor();
    const Item *found = nullptr;
    double least = reach;
    bool corner = false;
    for (const auto &item : m_items) {
        const bool isCorner = item.form == u"point"_s;
        const double away = distance(item, paper);
        if (away > (isCorner ? reach * 2 / 3 : reach) || (corner && !isCorner) || (corner == isCorner && found && away >= least))
            continue;
        found = &item;
        least = away;
        corner = isCorner;
    }
    return found ? std::optional(*found) : std::nullopt;
}

void DimensionTool::hover(const QPointF &paper) {
    m_pointer = paper;
    m_lit = itemAt(paper);
    follow();
    m_page.paper().update();
}

void DimensionTool::leave() {
    m_pointer.reset();
    m_lit.reset();
    m_page.paper().update();
}

/** Draws the dimension with its label at the pointer. */
void DimensionTool::follow() {
    if (!m_pointer || !m_measured.contains(u"measured"))
        return;
    if (const auto drawn = m_page.dimensionAt(m_measured, *m_pointer); !drawn.isEmpty())
        m_drawn = drawn;
}

void DimensionTool::press(const QPointF &paper) {
    m_pointer = paper;
    const auto &sheet = m_page.paper();
    if (m_picks.isEmpty() && sheet.viewAt(paper) == u"iso"_s)
        return say(tr("Dimension a flat view instead"));
    if (!m_hasEdges) {
        m_early = paper;
        return;
    }
    const auto item = itemAt(paper);
    if (!m_repaired.isEmpty()) {
        if (item)
            pickOther(*item);
        return;
    }
    if (item && m_picks.size() < 2 && (m_picks.isEmpty() || (item->view == m_picks.first().view && item->of != m_picks.first().of))) {
        m_picks << *item;
        m_problem.clear();
        measure();
        emit changed();
        return;
    }
    if (!m_picks.isEmpty())
        place(paper);
}

void DimensionTool::measure() {
    m_measured = m_drawn = {};
    QJsonArray of;
    for (const auto &pick : m_picks)
        of << pick.of;
    m_asksAgain = !m_picks.isEmpty() && !m_measuring.read({{u"sheet"_s, m_sheet}, {u"view"_s, m_picks.first().view}, {u"of"_s, of}});
    m_page.paper().update();
}

void DimensionTool::takeMeasured(const QJsonObject &answer) {
    const auto message = answer[u"message"].toString();
    if (answer.contains(u"measured")) {
        m_measured = answer;
        follow();
        if (const auto label = std::exchange(m_label, std::nullopt))
            place(*label);
    } else if (m_picks.size() == 1 && m_picks.first().form == u"point"_s) {
        m_label.reset(); // a corner alone measures nothing: hint() asks for the second one
    } else {
        m_label.reset();
        m_picks.removeLast(); // the first one stays, for another second one
        say(message.isEmpty() ? tr("This could not be measured · Try again") : message);
        if (!m_picks.isEmpty())
            measure();
    }
    m_page.paper().update();
}

void DimensionTool::place(const QPointF &paper) {
    if (m_measuring.isRunning() || m_asksAgain) {
        m_label = paper;
        return;
    }
    if (!m_measured.contains(u"measured"))
        return; // one corner
    QJsonArray of;
    for (const auto &pick : m_picks)
        of << pick.of;
    const bool placed = m_page.send(u"add_dimension"_s, {{u"view"_s, m_picks.first().view},
                                                         {u"of"_s, of},
                                                         {u"at"_s, QJsonObject{{u"x"_s, paper.x()}, {u"y"_s, paper.y()}}}});
    if (!placed)
        return say(m_project.problem());
    drop();
    m_problem.clear();
    emit changed();
}

/** Takes an edge for the dimension that lost one, and gives it to it when it has all it needs. */
void DimensionTool::pickOther(const Item &item) {
    const auto view = m_repaired.value(u"view").toString();
    if (item.view != view)
        return say(tr("Pick an edge in the %1 view, where the dimension is").arg(viewName(view).toLower()));
    m_newOf[m_wanted.takeFirst()] = item.of;
    m_picks << item;
    m_problem.clear();
    if (m_wanted.isEmpty() && m_newOf.size() == 1 && item.form == u"point"_s) { // a corner alone measures nothing
        m_newOf << QJsonObject();
        m_wanted << 1;
        return say(tr("Pick a second corner or an edge"));
    }
    if (m_wanted.isEmpty()) {
        const auto id = m_repaired.value(u"id").toString();
        if (m_page.send(u"repair_dimension"_s, {{u"dimension"_s, id}, {u"of"_s, m_newOf}})) {
            stop();
            m_page.paper().selectDimension(id);
            return;
        }
        drop();
        return say(m_project.problem());
    }
    m_page.paper().update();
    emit changed();
}

void DimensionTool::paintItem(QPainter &painter, const SheetPaper &paper, const Item &item, double width) const {
    const auto &n = item.numbers;
    const double k = paper.factor();
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(PICKED, scaled(width), Qt::SolidLine, Qt::RoundCap));
    if (item.form == u"point"_s && n.size() >= 2) {
        painter.setBrush(PICKED);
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

void DimensionTool::paint(QPainter &painter, const SheetPaper &paper) const {
    if (m_lit)
        paintItem(painter, paper, *m_lit, 2);
    for (const auto &pick : m_picks)
        paintItem(painter, paper, pick, 3);
    if (!m_drawn.isEmpty())
        drawDimension(painter, m_drawn, [&paper](const QPointF &at) { return paper.screenAt(at); }, paper.factor(), PICKED);
}
