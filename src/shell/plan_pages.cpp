#include "plan_pages.h"

#include "cut_tables.h"
#include "sheet_dimensions.h"
#include "sheet_drawing.h"
#include "sheet_layout_drawing.h"
#include "turning_template_drawing.h"

#include <QFontMetricsF>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>
#include <QPen>
#include <QRectF>

using Qt::StringLiterals::operator""_s;

namespace {

using sheet_colours::INK;

constexpr double THIN = 0.25;                       ///< The width of a leader and of the ring round a number, in mm.
constexpr double TOP = 6.5, LINE = 4.5, SMALL = 3; ///< Where the name and number stand on a page without a title block, in mm.
constexpr double EDGE = 12, LAYOUT_EDGE = 10;      ///< From the side, as what is drawn under them.

/** Words on paper; they stand on their place. */
void drawText(QPainter &painter, const QJsonObject &text, const PaperToScreen &at, double perMm) {
    setPaperFont(painter, text[u"height"].toDouble(), perMm);
    auto font = painter.font();
    font.setBold(text[u"bold"].toBool());
    painter.setFont(font);
    painter.setPen(INK);
    auto place = at({text[u"x"].toDouble(), text[u"y"].toDouble()});
    const auto words = text[u"text"].toString(), align = text[u"align"].toString();
    const double wide = QFontMetricsF(font, painter.device()).horizontalAdvance(words);
    place.rx() -= align == u"right"_s ? wide : align == u"middle"_s ? wide / 2 : 0;
    painter.drawText(place, words);
}

/** A page that the core laid out: a drawing with its frame, or a page of a template without one. */
void drawPlan(QPainter &painter, const QJsonObject &page, double perMm) {
    const auto size = paperSize(page);
    const PaperToScreen at = [&](const QPointF &paper) { return QPointF(paper.x() * perMm, (size.height() - paper.y()) * perMm); };
    if (page.contains(u"border"))
        drawSheetFrame(painter, page, at, perMm);
    painter.save();
    if (page.contains(u"clip"))
        painter.setClipRect(rectOnScreen(paperRect(page[u"clip"]), at));
    for (const auto &value : page[u"views"].toArray())
        drawSheetView(painter, page, value.toObject(), viewLines(value.toObject()), at, perMm);
    painter.restore();
    for (const auto &value : page[u"dimensions"].toArray())
        drawDimension(painter, value.toObject(), at, perMm, INK);
    painter.setPen(QPen(INK, THIN * perMm));
    for (const auto &value : page[u"leaders"].toArray())
        if (const auto n = numbersIn(value); n.size() >= 4)
            painter.drawLine(at({n[0], n[1]}), at({n[2], n[3]}));
    for (const auto &value : page[u"rings"].toArray()) {
        const auto ring = value.toObject();
        const auto middle = at({ring[u"x"].toDouble(), ring[u"y"].toDouble()});
        const double radius = ring[u"radius"].toDouble() * perMm;
        painter.setPen(QPen(INK, THIN * perMm));
        painter.setBrush(Qt::white);
        painter.drawEllipse(middle, radius, radius);
        painter.setBrush(Qt::NoBrush);
        setPaperFont(painter, ring[u"radius"].toDouble(), perMm);
        painter.drawText(QRectF(middle.x() - 2 * radius, middle.y() - radius, 4 * radius, 2 * radius), Qt::AlignCenter, ring[u"text"].toString());
    }
    for (const auto &value : page[u"texts"].toArray())
        drawText(painter, value.toObject(), at, perMm);
}

QStringList wordsIn(const QJsonValue &list) {
    QStringList words;
    for (const auto &value : list.toArray())
        words << value.toString();
    return words;
}

CutTables::Page tableOf(const QJsonObject &page, const QString &title) {
    CutTables::Page table{.size = paperSize(page), .title = title, .corner = {}, .heads = wordsIn(page[u"heads"]), .shares = {}, .lines = {}};
    for (const auto &value : page[u"shares"].toArray())
        table.shares << value.toDouble();
    for (const auto &value : page[u"rows"].toArray())
        table.lines << CutTables::Line{.cells = wordsIn(value[u"cells"]), .isBold = value[u"heading"].toBool()};
    return table;
}

} // namespace

QString PlanPages::title(const QString &project) { return tr("%1 plans").arg(project); }

// trace: R-WOOD-019.C5
QList<PaperPage> PlanPages::of(const QJsonObject &plans, const QString &project) {
    const auto paper = plans[u"paper"].toString();
    const auto layout = plans[u"layout"].toObject();
    const auto stocks = layout[u"stocks"].toArray();
    const auto turned = plans[u"turned"].toObject();
    QHash<QString, QList<PaperPage>> templates;
    for (auto body = turned.begin(); body != turned.end(); ++body)
        templates.insert(body.key(), TurningTemplateDrawing::pages(body.value().toObject()));

    // A page that is drawn as elsewhere in the program gets the name of the project and its number above it.
    const auto numbered = [&](const PaperPage &page, const QJsonObject &of, double edge = EDGE) {
        const auto number = tr("Sheet %1 of %2").arg(of[u"sheet"].toInt()).arg(of[u"of"].toInt());
        return PaperPage{.size = page.size, .name = paper, .draw = [page, number, project, edge](QPainter &painter, double perMm) {
                             painter.save();
                             page.draw(painter, perMm);
                             painter.restore();
                             const QRectF line(edge * perMm, TOP * perMm, (page.size.width() - 2 * edge) * perMm, LINE * perMm);
                             setPaperFont(painter, SMALL, perMm);
                             painter.setPen(INK);
                             painter.drawText(line, int(Qt::AlignLeft) | Qt::AlignVCenter | Qt::TextSingleLine, project);
                             painter.drawText(line, int(Qt::AlignRight) | Qt::AlignVCenter | Qt::TextSingleLine, number);
                         }};
    };
    QList<PaperPage> pages;
    for (const auto &value : plans[u"pages"].toArray()) {
        const auto page = value.toObject();
        const auto form = page[u"form"].toString();
        if (form == u"table"_s) {
            const auto table = tableOf(page, tr("Cut list"));
            pages << numbered({.size = table.size, .name = paper, .draw = [table](QPainter &painter, double perMm) { CutTables::draw(painter, table, perMm); }}, page);
        } else if (form == u"layout"_s) {
            const auto stock = stocks[page[u"stock"].toInt()].toObject();
            pages << numbered(SheetLayoutDrawing::page(stock, page[u"index"].toInt(), layout[u"settings"][u"kerfShown"][u"text"].toString(), {}, {paperSize(page), paper}), page, LAYOUT_EDGE);
        } else if (form == u"turning"_s) {
            pages << numbered(templates.value(page[u"body"].toString()).value(page[u"index"].toInt()), page);
        } else {
            pages << PaperPage{.size = paperSize(page), .name = paper, .draw = [page](QPainter &painter, double perMm) { drawPlan(painter, page, perMm); }};
        }
    }
    return pages;
}
