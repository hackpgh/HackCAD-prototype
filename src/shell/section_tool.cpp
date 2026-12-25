#include "section_tool.h"

#include "drawing_page.h"
#include "interface_scale.h"
#include "project.h"
#include "sheet_cuts.h"

#include <QJsonArray>
#include <QLineF>
#include <QPainter>
#include <QPen>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr double BESIDE = 12;                  ///< How far beside a view a cutting line may begin, in mm.
constexpr double PAST = 5, ARROW = 8, OFF = 4; ///< As the core draws the line: how far past the view, its arrows, and its letters beside it, in mm.
constexpr double LEVEL = 0.035;                ///< A line that leans less than this (2 degrees) becomes level or upright.

QJsonObject pointJson(const QPointF &at) { return {{u"x"_s, at.x()}, {u"y"_s, at.y()}}; }

QPointF pointIn(const QJsonValue &value) { return {value.toObject()[u"x"].toDouble(), value.toObject()[u"y"].toDouble()}; }

} // namespace

SectionTool::SectionTool(Project &project, DrawingPage &page)
    : QObject(&page), m_project(project), m_page(page), m_edges(project, page, [this] {
          m_page.paper().update();
          emit changed();
      }) {
    connect(&page, &DrawingPage::sheetRead, this, [this] {
        if (m_on)
            m_edges.read();
    });
    connect(&page, &DrawingPage::shownChanged, this, [this] {
        if (m_on && m_edges.sheet() != m_page.sheet())
            stop(); // another sheet, or none
    });
}

void SectionTool::turnOn(Kind kind) {
    if (m_page.sheet().isEmpty())
        return;
    m_on = true;
    m_kind = kind;
    m_view.clear();
    m_points.clear();
    m_problem.clear();
    m_pointer.reset();
    m_page.paper().setTool(this);
    m_page.paper().setFocus();
    m_edges.start();
}

void SectionTool::start(Kind kind) {
    turnOn(kind);
    emit changed();
}

void SectionTool::startThrough(const QJsonObject &depth) {
    turnOn(Section);
    if (m_on) {
        m_view = depth[u"view"].toString();
        m_points = {{pointIn(depth[u"from"]), depth[u"fromOn"].toObject()}, {pointIn(depth[u"to"]), {}}};
    }
    emit changed();
}

void SectionTool::stop() {
    if (!m_on)
        return;
    m_on = false;
    m_edges.cancel();
    m_points.clear();
    m_problem.clear();
    m_page.paper().setTool(nullptr);
    emit changed();
}

void SectionTool::stepBack() {
    if (m_points.isEmpty())
        return stop();
    m_points.removeLast();
    m_problem.clear();
    m_page.paper().update();
    emit changed();
}

QList<QPointF> SectionTool::points() const {
    QList<QPointF> points;
    for (const auto &point : m_points)
        points << point.at;
    return points;
}

QString SectionTool::hint() const {
    if (!m_problem.isEmpty())
        return m_problem;
    if (m_kind == Section) {
        if (m_points.isEmpty())
            return tr("Click where the cut begins, beside or on a view");
        return m_points.size() == 1 ? tr("Click a second point across the view") : tr("Click where the section goes · The arrows show which way it looks");
    }
    if (m_points.isEmpty())
        return tr("Click the middle of what to show larger");
    return m_points.size() == 1 ? tr("Click how far around it to show") : tr("Click where the detail goes");
}

void SectionTool::say(const QString &problem) {
    if (problem == m_problem)
        return;
    m_problem = problem;
    emit changed();
}

/** The point a click puts at a place: on a corner or the middle of a round edge that is near, else in line with the first point when it nearly is. */
SectionTool::Point SectionTool::pointAt(const QPointF &paper) const {
    double least = scaled(8.0) / m_page.paper().factor();
    const SheetEdge *found = nullptr;
    for (const auto &item : m_edges.items()) {
        if (item.form == u"line"_s || item.numbers.size() < 2 || (!m_points.isEmpty() && (m_kind == Detail || item.view != m_view)))
            continue;
        const double away = QLineF(paper, {item.numbers[0], item.numbers[1]}).length();
        if (away < least) {
            least = away;
            found = &item;
        }
    }
    if (found)
        return {{found->numbers[0], found->numbers[1]}, found->of};
    if (m_kind == Section && !m_points.isEmpty()) {
        const auto first = m_points.first().at, by = paper - first;
        if (std::abs(by.y()) < std::abs(by.x()) * LEVEL)
            return {{paper.x(), first.y()}, {}};
        if (std::abs(by.x()) < std::abs(by.y()) * LEVEL)
            return {{first.x(), paper.y()}, {}};
    }
    return {paper, {}};
}

/** The view at a point, or, for a cutting line, the nearest one beside it; empty, with the reason said, when nothing can be taken there. */
QString SectionTool::flatViewAt(const QPointF &paper) {
    const auto &sheet = m_page.paper();
    auto view = sheet.viewAt(paper);
    double least = BESIDE;
    if (view.isEmpty() && m_kind == Section)
        for (const auto &kind : sheet.kinds()) {
            const auto box = sheet.boxOf(kind);
            const double away = std::hypot(std::max({box.left() - paper.x(), 0.0, paper.x() - box.right()}), std::max({box.top() - paper.y(), 0.0, paper.y() - box.bottom()}));
            if (away < least && kind != u"iso"_s && !kind.startsWith(u"detail-")) {
                least = away;
                view = kind;
            }
        }
    if (view.isEmpty())
        say(tr("Click on a view of the part"));
    else if (view == u"iso"_s || view.startsWith(u"detail-"))
        say(m_kind == Section ? tr("Take a section from a flat view instead") : tr("Take a detail from a flat view instead"));
    else
        return view;
    return {};
}

void SectionTool::hover(const QPointF &paper) {
    m_pointer = paper;
    m_page.paper().update();
}

void SectionTool::leave() {
    m_pointer.reset();
    m_page.paper().update();
}

void SectionTool::press(const QPointF &paper) {
    m_pointer = paper;
    if (m_points.size() >= 2)
        return place(paper);
    const auto point = pointAt(paper);
    if (m_points.isEmpty()) {
        m_view = flatViewAt(point.at);
        if (m_view.isEmpty())
            return;
    } else if (QLineF(point.at, m_points.first().at).length() < 1) { // a double click, or a hand that shook
        return;
    }
    m_points << point;
    m_problem.clear();
    m_page.paper().update();
    emit changed();
}

void SectionTool::place(const QPointF &paper) {
    const auto &first = m_points[0], &second = m_points[1];
    const auto letter = m_page.paper().sheet()[u"nextLetter"].toString();
    QJsonObject args{{u"view"_s, m_view}, {u"at"_s, pointJson(paper)}};
    if (m_kind == Section) {
        args[u"from"_s] = pointJson(first.at);
        args[u"to"_s] = pointJson(second.at);
        if (!second.on.isEmpty())
            args[u"toOn"_s] = second.on;
    } else {
        args[u"centre"_s] = pointJson(first.at);
        args[u"radius"_s] = QLineF(first.at, second.at).length();
    }
    if (!first.on.isEmpty())
        args[m_kind == Section ? u"fromOn"_s : u"on"_s] = first.on;
    if (!m_page.send(m_kind == Section ? u"add_section"_s : u"add_detail"_s, args)) {
        m_points.clear();
        m_page.paper().update();
        return say(m_project.problem());
    }
    const auto added = (m_kind == Section ? u"section-"_s : u"detail-"_s) + letter;
    stop();
    m_page.paper().select(added); // drawn as soon as the sheet is read
}

/** The line or the circle to a second point as a view gives it in `cuttings`, with arrows for a section that is put at a place. */
QJsonObject SectionTool::cuttingTo(const Point &end, const std::optional<QPointF> &place) const {
    const auto from = m_points.first().at;
    const auto by = end.at - from;
    const double length = std::hypot(by.x(), by.y());
    QJsonObject cutting{{u"letter"_s, m_page.paper().sheet()[u"nextLetter"]}};
    if (length < 1e-6)
        return cutting;
    if (m_kind == Detail) {
        const double off = (length + OFF) * std::numbers::sqrt2 / 2;
        cutting[u"form"_s] = u"circle"_s;
        cutting[u"numbers"_s] = QJsonArray{from.x(), from.y(), length};
        cutting[u"letters"_s] = QJsonArray{QJsonArray{from.x() + off, from.y() + off}};
        return cutting;
    }
    const auto way = by / length;
    const auto box = m_page.paper().boxOf(m_view);
    double low = 0, high = length;
    for (const auto &corner : {box.topLeft(), box.topRight(), box.bottomLeft(), box.bottomRight()}) {
        const double along = QPointF::dotProduct(corner - from, way);
        low = std::min(low, along - PAST);
        high = std::max(high, along + PAST);
    }
    const auto start = from + way * low, stop = from + way * high;
    cutting[u"form"_s] = u"line"_s;
    cutting[u"numbers"_s] = QJsonArray{start.x(), start.y(), stop.x(), stop.y()};
    if (!place)
        return cutting;
    // The section is put where one sees it from (third angle), so that the arrows point away from it, or beyond the part (first angle).
    QPointF look(-way.y(), way.x());
    const bool towards = m_page.paper().sheet()[u"projection"].toString() == u"first"_s;
    if ((QPointF::dotProduct(*place - from, look) > 0) != towards)
        look = -look;
    QJsonArray arrows, letters;
    for (const auto &[at, out] : {std::pair{start, -OFF}, std::pair{stop, OFF}}) {
        const auto tip = at + look * ARROW, middle = at + look * ARROW / 2 + way * out;
        arrows << QJsonArray{at.x(), at.y(), tip.x(), tip.y()};
        letters << QJsonArray{middle.x(), middle.y()};
    }
    cutting[u"arrows"_s] = arrows;
    cutting[u"letters"_s] = letters;
    return cutting;
}

void SectionTool::paint(QPainter &painter, const SheetPaper &paper) const {
    const double k = paper.factor();
    const auto at = [&paper](const QPointF &point) { return paper.screenAt(point); };
    const auto mark = [&](const Point &point) {
        paintSheetEdge(painter, paper, {{}, u"point"_s, {point.at.x(), point.at.y()}, {}}, point.on.isEmpty() ? 1.5 : 3); // larger when it is held
    };
    const auto next = m_pointer && m_points.size() < 2 ? std::optional(pointAt(*m_pointer)) : std::nullopt;
    if (m_points.size() >= 2 || (!m_points.isEmpty() && next)) {
        const auto &end = m_points.size() >= 2 ? m_points[1] : *next;
        QPen pen(SHEET_PICKED, std::max(1.0, 0.5 * k), Qt::DashDotLine, Qt::FlatCap);
        // While the line is drawn, as if the section went below or to the right (top is the low side, as y goes up on paper).
        const auto place = m_points.size() >= 2 && m_pointer ? *m_pointer : paper.boxOf(m_view).topRight();
        drawCutting(painter, cuttingTo(end, place), at, k, pen);
        if (m_points.size() >= 2 && m_kind == Detail && m_pointer) { // where it goes, at twice the size
            painter.setPen(QPen(SHEET_PICKED, scaled(1.0), Qt::DashLine));
            const double radius = 2 * QLineF(m_points[0].at, end.at).length() * k;
            painter.drawEllipse(at(*m_pointer), radius, radius);
        }
    }
    for (const auto &point : m_points)
        mark(point);
    if (next && (m_points.isEmpty() ? !next->on.isEmpty() : true))
        mark(*next);
}
