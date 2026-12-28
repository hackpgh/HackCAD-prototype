#include "cut_tables.h"

#include "screen_part.h"
#include "sheet_dimensions.h"
#include "sheet_drawing.h"
#include "sheet_layout_drawing.h"
#include "translations.h"

#include <QFontMetricsF>
#include <QHeaderView>
#include <QPainter>
#include <QPen>
#include <QRectF>
#include <QTableWidget>

#include <algorithm>

namespace {

constexpr double MARGIN = 12, HEAD = 9, ROW = 5.6, TITLE = 4.2, TEXT = 3.1; ///< Of a printed page, in mm.

using Line = CutTables::Line;

QList<Line> linesOf(const QTableWidget &table, const QStringList &below) {
    QList<Line> lines;
    for (int row = 0; row < table.rowCount(); ++row) {
        if (CutTables::isHeading(table, row)) {
            lines << Line{.cells = {table.item(row, 0)->text()}, .isBold = true};
            continue;
        }
        Line line;
        for (int column = 0; column < table.columnCount(); ++column)
            line.cells << table.item(row, column)->text();
        lines << line;
    }
    for (const auto &words : below)
        lines << Line{.cells = {words}};
    return lines;
}

void drawLine(QPainter &painter, const QRectF &where, const Line &line, const QList<double> &shares, double perMm) {
    double left = where.left();
    for (qsizetype i = 0; i < line.cells.size(); ++i) {
        const double wide = line.cells.size() == 1 ? where.width() : shares[i] * where.width();
        const double room = wide - 2 * perMm;
        setPaperFont(painter, TEXT, perMm);
        auto font = painter.font();
        font.setBold(line.isBold);
        // A long name becomes smaller before it is cut short.
        if (const double needs = QFontMetricsF(font, painter.device()).horizontalAdvance(line.cells[i]); needs > room)
            font.setPixelSize(std::max(int(font.pixelSize() * 0.65), int(font.pixelSize() * room / needs)));
        painter.setFont(font);
        painter.drawText(QRectF(left, where.top(), room, where.height()), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                         QFontMetricsF(font, painter.device()).elidedText(line.cells[i], Qt::ElideMiddle, room));
        left += wide;
    }
}

} // namespace

QTableWidget *CutTables::make(const QString &name, const QString &accessibleName, const QStringList &heads) {
    auto *table = new QTableWidget(0, int(heads.size()));
    table->setObjectName(name);
    table->setAccessibleName(accessibleName);
    showsWordsFrom(*table, WordsFrom::data);
    table->setHorizontalHeaderLabels(heads);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->verticalHeader()->hide();
    table->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setTabKeyNavigation(false);
    table->setShowGrid(false);
    table->setFrameShape(QFrame::NoFrame);
    table->setWordWrap(false);
    return table;
}

int CutTables::addRow(QTableWidget &table, const QStringList &cells, const QString &tip) {
    const int row = table.rowCount();
    table.insertRow(row);
    for (int column = 0; column < cells.size(); ++column) {
        auto *cell = new QTableWidgetItem(cells[column]);
        cell->setToolTip(tip);
        table.setItem(row, column, cell);
    }
    return row;
}

int CutTables::addHeading(QTableWidget &table, const QString &words) {
    const int row = addRow(table, {words});
    table.setSpan(row, 0, 1, table.columnCount());
    auto *cell = table.item(row, 0);
    auto font = table.font();
    font.setBold(true);
    cell->setFont(font);
    cell->setFlags(Qt::ItemIsEnabled);
    return row;
}

bool CutTables::isHeading(const QTableWidget &table, int row) { return table.columnSpan(row, 0) > 1; }

QList<PaperPage> CutTables::pages(const QTableWidget &table, const QString &title, const QList<double> &shares, const QStringList &below, bool onLetter) {
    const auto size = SheetLayoutDrawing::paperSize(onLetter);
    QStringList heads;
    for (int column = 0; column < table.columnCount(); ++column)
        heads << table.horizontalHeaderItem(column)->text();
    const auto lines = linesOf(table, below);
    const auto each = qsizetype((size.height() - 2 * MARGIN - HEAD) / ROW) - 1;
    const auto count = std::max<qsizetype>(1, (lines.size() + each - 1) / each);
    QList<PaperPage> pages;
    for (qsizetype i = 0; i < count; ++i) {
        const Page page{.size = size, .title = title, .corner = count > 1 ? tr("page %1 of %2").arg(i + 1).arg(count) : QString(), .heads = heads, .shares = shares, .lines = lines.mid(i * each, each)};
        pages << PaperPage{.size = size, .name = SheetLayoutDrawing::paperName(onLetter), .draw = [page](QPainter &painter, double perMm) { draw(painter, page, perMm); }};
    }
    return pages;
}

void CutTables::draw(QPainter &painter, const Page &page, double perMm) {
    const double left = MARGIN * perMm, wide = (page.size.width() - 2 * MARGIN) * perMm, row = ROW * perMm;
    painter.setPen(sheet_colours::INK);
    setPaperFont(painter, TITLE, perMm);
    const QRectF head(left, MARGIN * perMm, wide, HEAD * perMm);
    painter.drawText(head, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, page.title);
    painter.drawText(head, Qt::AlignRight | Qt::AlignVCenter | Qt::TextSingleLine, page.corner);
    double top = head.bottom();
    drawLine(painter, {left, top, wide, row}, {.cells = page.heads, .isBold = true}, page.shares, perMm);
    painter.setPen(QPen(sheet_colours::INK, 0.3 * perMm));
    painter.drawLine(QPointF(left, top + row), QPointF(left + wide, top + row));
    for (const auto &line : page.lines)
        drawLine(painter, {left, top += row, wide, row}, line, page.shares, perMm);
}
