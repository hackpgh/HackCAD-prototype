#include "hole_tool.h"

#include "drawing_page.h"
#include "interface_scale.h"
#include "project.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>
#include <QPen>

#include <optional>

using Qt::StringLiterals::operator""_s;

HoleTool::HoleTool(Project &project, DrawingPage &page)
    : QObject(&page), m_project(project), m_page(page), m_edges(project, page, [this] {
          m_page.paper().update();
          emit changed();
      }) {
    connect(&page, &DrawingPage::sheetRead, this, [this] {
        if (m_on && isForOrigin())
            m_edges.read();
    });
    connect(&page, &DrawingPage::shownChanged, this, [this] {
        if (m_on && m_sheet != m_page.sheet())
            stop(); // another sheet, or none
    });
}

void HoleTool::turnOn(const QString &table) {
    if (m_page.sheet().isEmpty())
        return;
    m_on = true;
    m_sheet = m_page.sheet();
    m_table = table;
    m_problem.clear();
    m_pointer.reset();
    m_page.paper().setTool(this);
    m_page.paper().setFocus();
    if (isForOrigin())
        m_edges.start();
}

void HoleTool::start(const QString &view) {
    turnOn({});
    if (m_on && !view.isEmpty())
        place(view);
    emit changed();
}

void HoleTool::startOrigin(const QString &table) {
    for (const auto &one : m_page.paper().holeTables())
        if (one.toObject()[u"id"].toString() == table)
            m_view = one.toObject()[u"view"].toString();
    turnOn(table);
    emit changed();
}

void HoleTool::stop() {
    if (!m_on)
        return;
    m_on = false;
    m_table.clear();
    m_problem.clear();
    m_edges.cancel();
    m_page.paper().setTool(nullptr);
    emit changed();
}

QString HoleTool::hint() const {
    if (!m_problem.isEmpty())
        return m_problem;
    return isForOrigin() ? tr("Click a corner or a round edge of the view: the table is measured from there")
                         : tr("Click the view whose holes to list");
}

void HoleTool::say(const QString &problem) {
    m_problem = problem;
    emit changed();
}

void HoleTool::hover(const QPointF &paper) {
    m_pointer = paper;
    m_page.paper().update();
}

void HoleTool::leave() {
    m_pointer.reset();
    m_page.paper().update();
}

/** Chooses the table of a view, now or as soon as the sheet with it is read. */
void HoleTool::chooseTableOf(const QString &view) {
    auto &paper = m_page.paper();
    for (const auto &one : paper.holeTables())
        if (one.toObject()[u"view"].toString() == view)
            return paper.selectTable(one.toObject()[u"id"].toString());
}

void HoleTool::place(const QString &view) {
    if (!m_page.send(u"add_hole_table"_s, {{u"view"_s, view}}))
        return say(m_project.problem());
    stop();
    connect(&m_page, &DrawingPage::sheetRead, this, [this, view] { chooseTableOf(view); }, Qt::SingleShotConnection);
}

/** The corner a click takes in the view of the table, or the round edge that is clicked at its rim or its middle. */
std::optional<SheetEdge> HoleTool::pointAt(const QPointF &paper) const {
    if (auto point = m_edges.pointNear(paper, m_view))
        return point;
    auto edge = m_edges.at(paper);
    return edge && edge->view == m_view && edge->form != u"line"_s ? edge : std::nullopt;
}

void HoleTool::press(const QPointF &paper) {
    m_pointer = paper;
    if (!isForOrigin()) {
        const auto view = m_page.paper().viewAt(paper);
        return view.isEmpty() ? say(tr("Click on a view of the part")) : place(view);
    }
    const auto point = pointAt(paper);
    if (!point)
        return say(isReady() ? tr("Click a corner or the rim of a round edge in the %1").arg(viewInWords(m_view)) : tr("Looking for the corners of the view…"));
    const auto table = m_table;
    if (!m_page.send(u"set_hole_origin"_s, {{u"table"_s, table}, {u"of"_s, point->of}}))
        return say(m_project.problem());
    stop();
    m_page.paper().selectTable(table);
}

void HoleTool::paint(QPainter &painter, const SheetPaper &paper) const {
    if (!m_pointer)
        return;
    if (isForOrigin()) {
        if (const auto point = pointAt(*m_pointer))
            paintSheetEdge(painter, paper, {{}, u"point"_s, {point->numbers[0], point->numbers[1]}, {}}, 3);
        return;
    }
    if (const auto view = paper.viewAt(*m_pointer); !view.isEmpty()) { // the one a click takes
        painter.setPen(QPen(SHEET_PICKED, scaled(1.5), Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(rectOnScreen(paper.boxOf(view).adjusted(-2, -2, 2, 2), [&paper](const QPointF &point) { return paper.screenAt(point); }));
    }
}
