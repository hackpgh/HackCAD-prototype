#include "dimension_tool.h"

#include "drawing_page.h"
#include "project.h"
#include "sheet_dimensions.h"
#include "sheet_edges.h"

#include <QJsonValue>
#include <QPainter>

#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

DimensionTool::DimensionTool(Project &project, DrawingPage &page)
    : QObject(&page), m_project(project), m_page(page),
      m_edges(project, page, [this] { takeEdges(); }),
      m_measuring(project, u"dimension_of"_s, [this](const QJsonObject &answer) { takeMeasured(answer); }) {
    connect(&page, &DrawingPage::sheetRead, this, [this] {
        if (!m_on)
            return;
        m_edges.read();
        if (m_asksAgain)
            measure();
    });
    connect(&page, &DrawingPage::shownChanged, this, [this] {
        if (m_on && m_edges.sheet() != m_page.sheet())
            stop(); // another sheet, or none
    });
}

void DimensionTool::turnOn() {
    if (m_page.sheet().isEmpty())
        return;
    m_on = true;
    m_lit.reset();
    m_early.reset();
    drop();
    m_problem.clear();
    m_page.paper().setTool(this);
    m_page.paper().setFocus();
    m_edges.start();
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
        return tr("Click the edge to measure instead, in the %1 · Esc keeps the dimension as it is")
            .arg(viewInWords(m_repaired.value(u"view").toString()));
    if (m_picks.isEmpty())
        return m_edges.areKnown() ? tr("Click an edge for its length or diameter, or a corner") : tr("Reading the edges of the views…");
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

void DimensionTool::takeEdges() {
    m_lit = m_pointer ? m_edges.at(*m_pointer) : std::nullopt;
    m_page.paper().update();
    emit changed();
    if (const auto early = std::exchange(m_early, std::nullopt))
        press(*early);
}

void DimensionTool::hover(const QPointF &paper) {
    m_pointer = paper;
    m_lit = m_edges.at(paper);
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
    if (!m_edges.areKnown()) {
        m_early = paper;
        return;
    }
    const auto item = m_edges.at(paper);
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
    m_asksAgain = !m_picks.isEmpty() && !m_measuring.read({{u"sheet"_s, m_edges.sheet()}, {u"view"_s, m_picks.first().view}, {u"of"_s, of}});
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
void DimensionTool::pickOther(const SheetEdge &item) {
    const auto view = m_repaired.value(u"view").toString();
    if (item.view != view)
        return say(tr("Pick an edge in the %1, where the dimension is").arg(viewInWords(view)));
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

void DimensionTool::paint(QPainter &painter, const SheetPaper &paper) const {
    if (m_lit)
        paintSheetEdge(painter, paper, *m_lit, 2);
    for (const auto &pick : m_picks)
        paintSheetEdge(painter, paper, pick, 3);
    if (!m_drawn.isEmpty())
        drawDimension(painter, m_drawn, [&paper](const QPointF &at) { return paper.screenAt(at); }, paper.factor(), SHEET_PICKED);
}
