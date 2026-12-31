#include "bill_pages.h"

#include "pin_words.h"
#include "sheet_dimensions.h"
#include "sheet_drawing.h"
#include "sheet_layout_drawing.h"

#include <QFontMetricsF>
#include <QImage>
#include <QJsonArray>
#include <QPainter>
#include <QPen>
#include <QRectF>

#include <algorithm>
#include <utility>

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

namespace {

/** Of a page, in mm. The text is 9 pt, and a page of Letter has room for 35 parts in all six groups. */
constexpr double MARGIN = 12, HEAD = 9, ROW = 5.1, TITLE = 4.4, TEXT = 3.2, BESIDE = 0.4, GAP = 4;
constexpr qsizetype MOST_LINES = 4; ///< Of a cell; what is longer is cut short.

/** Words at a place in a line. */
struct Cell {
    double left = 0, width = 0;
    QString words;
};
/** What is written on one line of the paper. */
struct Line {
    QList<Cell> cells;
    bool isHead = false;
};
/** Lines that stay together, and what is written over them when they begin a page. */
struct Block {
    QList<Line> lines;
    Line head;
};

/** The words in lines that fit; a word that is too long has a line of its own and is cut short when it is drawn. */
QStringList wrapped(const QString &words, double width, const QFontMetricsF &metrics) {
    QStringList lines;
    for (const auto &word : words.split(u' ', Qt::SkipEmptyParts)) {
        const auto longer = lines.isEmpty() ? word : lines.last() + u' ' + word;
        if (!lines.isEmpty() && (lines.size() == MOST_LINES || metrics.horizontalAdvance(longer) <= width))
            lines.last() = longer;
        else
            lines << word;
    }
    return lines;
}

/** A row of a table from `left` on. */
QList<Cell> cellsOf(const BillPages::Table &table, const QStringList &words, double left, double width) {
    QList<Cell> cells;
    for (qsizetype i = 0; i < words.size(); ++i) {
        const double wide = table.shares[i] * width;
        cells << Cell{.left = left, .width = wide - 2, .words = words[i]};
        left += wide;
    }
    return cells;
}

/** A row, in as many lines as its longest cell needs. */
QList<Line> linesOf(const QList<Cell> &cells, const std::pair<QFontMetricsF, double> &measure) {
    QList<Line> lines;
    for (const auto &cell : cells) {
        const auto words = wrapped(cell.words, cell.width * measure.second, measure.first);
        for (qsizetype i = 0; i < words.size(); ++i) {
            if (i == lines.size())
                lines << Line{};
            lines[i].cells << Cell{.left = cell.left, .width = cell.width, .words = words[i]};
        }
    }
    return lines;
}

QStringList headOf(const BillPages::Table &table) {
    auto heads = table.heads;
    heads[table.names] = table.title;
    return heads;
}

QList<Block> blocksOf(const QList<BillPages::Group> &groups, const QStringList &notes, double width) {
    constexpr double FINE = 20; // dots to the mm for measuring
    QImage paper(1, 1, QImage::Format_ARGB32);
    QPainter painter(&paper);
    setPaperFont(painter, TEXT, FINE);
    const std::pair measure(QFontMetricsF(painter.font(), &paper), FINE);
    QList<Block> blocks;
    for (const auto &[table, beside] : groups) {
        const bool isDouble = !beside.rows.isEmpty();
        const double right = isDouble ? BESIDE * width : 0, left = isDouble ? width - right - GAP : width;
        Line head{.cells = cellsOf(table, headOf(table), 0, left), .isHead = true};
        if (isDouble)
            head.cells << cellsOf(beside, headOf(beside), width - right, right);
        for (qsizetype i = 0; i < std::max(table.rows.size(), beside.rows.size()); ++i) {
            QList<Cell> cells;
            if (i < table.rows.size())
                cells << cellsOf(table, table.rows[i], 0, left);
            if (i < beside.rows.size())
                cells << cellsOf(beside, beside.rows[i], width - right, right);
            Block block{.lines = linesOf(cells, measure), .head = head};
            if (i == 0)
                block.lines.prepend(head);
            blocks << block;
        }
    }
    for (const auto &note : notes)
        blocks << Block{.lines = linesOf({Cell{.left = 0, .width = width, .words = note}}, measure), .head = {}};
    return blocks;
}

void drawPage(QPainter &painter, const QSizeF &size, const QString &project, const QString &corner, const QList<Line> &lines, double perMm) {
    const auto write = [&](const QRectF &where, Qt::AlignmentFlag side, const QString &words, bool isBold) {
        auto font = painter.font();
        font.setBold(isBold);
        painter.setFont(font);
        painter.drawText(where, int(side) | Qt::AlignVCenter | Qt::TextSingleLine, QFontMetricsF(font, painter.device()).elidedText(words, Qt::ElideMiddle, where.width()));
    };
    painter.setPen(sheet_colours::INK);
    const double wide = size.width() - 2 * MARGIN;
    setPaperFont(painter, TEXT, perMm);
    write({(MARGIN + wide / 2) * perMm, MARGIN * perMm, wide / 2 * perMm, HEAD * perMm}, Qt::AlignRight, corner, false);
    setPaperFont(painter, TITLE, perMm);
    write({MARGIN * perMm, MARGIN * perMm, (wide / 2 - 2) * perMm, HEAD * perMm}, Qt::AlignLeft, project, true);
    double top = MARGIN + HEAD;
    for (const auto &line : lines) {
        for (const auto &cell : line.cells) {
            setPaperFont(painter, TEXT, perMm);
            write({(MARGIN + cell.left) * perMm, top * perMm, cell.width * perMm, ROW * perMm}, Qt::AlignLeft, cell.words, line.isHead);
            if (line.isHead) {
                painter.setPen(QPen(sheet_colours::INK, 0.25 * perMm));
                painter.drawLine(QPointF(MARGIN + cell.left, top + ROW) * perMm, QPointF(MARGIN + cell.left + cell.width + 2, top + ROW) * perMm);
            }
        }
        top += ROW;
    }
}

} // namespace

// trace: R-ASM-010.C1, C3, C4
QList<BillPages::Group> BillPages::groups(const QJsonObject &partsList) {
    const QList<std::pair<QString, QString>> titles{{u"print"_s, tr("Print")}, {u"cut"_s, tr("Cut")},   {u"laser"_s, tr("Laser")},
                                                    {u"cnc"_s, tr("CNC")},     {u"cast"_s, tr("Cast")}, {u"bought"_s, tr("Buy")}};
    const auto rows = partsList["rows"_L1].toArray();
    QList<Group> groups;
    Table byLength{.process = {}, .title = tr("Cables and belts"), .heads = {tr("Qty"), tr("Name"), tr("Length to buy"), tr("Spare included")}, .shares = {0.07, 0.45, 0.25, 0.23}, .rows = {}};
    for (const auto &[process, title] : titles) {
        const bool isCut = process == "cut"_L1;
        Table table{.process = process, .title = title, .heads = {tr("Qty"), tr("Name"), tr("Size"), tr("Material")}, .shares = {}, .rows = {}};
        bool areLengths = isCut;
        for (const auto &value : rows) {
            const auto row = value.toObject();
            if (row["process"_L1].toString() != process)
                continue;
            const auto count = QString::number(row["count"_L1].toInteger());
            const auto note = row["note"_L1].toString();
            const auto name = note.isEmpty() ? row["name"_L1].toString() : tr("%1 (%2)").arg(row["name"_L1].toString(), note);
            if (const auto buy = row["buy"_L1].toObject(); !buy.isEmpty()) {
                byLength.rows << QStringList{count, name, buy["shown"_L1].toString(), tr("%1%").arg(buy["spare"_L1].toDouble())};
                continue;
            }
            areLengths = areLengths && row.contains("length"_L1);
            QStringList cells{count, name, row["shown"_L1].toString(), row["material"_L1].toString()};
            if (!isCut)
                cells << row["supplier"_L1].toString();
            table.rows << cells;
        }
        if (table.rows.isEmpty())
            continue;
        Table beside;
        if (isCut) {
            table.shares = {0.12, 0.37, 0.26, 0.25};
            if (areLengths)
                table.heads[2] = tr("Cut length");
            beside = {.process = {}, .title = tr("Cut list"), .heads = {tr("Stock"), tr("Length"), tr("Pieces")}, .shares = {0.48, 0.34, 0.18}, .rows = {}, .names = 0};
            for (const auto &value : partsList["cuts"_L1].toArray()) {
                const auto cut = value.toObject();
                const auto stock = cut["name"_L1].toString();
                beside.rows << QStringList{stock.isEmpty() ? tr("No stock chosen") : stock, cut["shown"_L1].toString(), QString::number(cut["count"_L1].toInteger())};
            }
        } else {
            table.heads << tr("Supplier part");
            table.shares = {0.07, 0.33, 0.25, 0.15, 0.2};
        }
        groups << Group{.table = table, .beside = beside};
    }
    for (const auto &value : partsList["wires"_L1].toArray()) { // R-ELEC-031.C6
        const auto wires = value.toObject();
        const auto length = wires["shown"_L1].toString();
        byLength.rows << QStringList{QString::number(wires["count"_L1].toInteger()), pin_words::wireName(wires["colour"_L1].toString()), length.isEmpty() ? tr("Not known") : length,
                                     length.isEmpty() ? QString() : tr("%1%").arg(wires["spare"_L1].toDouble())};
    }
    for (const auto &value : partsList["cables"_L1].toArray()) { // R-ELEC-037; the wires in it stand above
        const auto cable = value.toObject();
        const auto length = cable["shown"_L1].toString();
        byLength.rows << QStringList{u"1"_s, cable["name"_L1].toString(), length.isEmpty() ? tr("Not known") : length, length.isEmpty() ? QString() : tr("%1%").arg(cable["spare"_L1].toDouble())};
    }
    for (const auto &value : partsList["chains"_L1].toArray()) {
        const auto chain = value.toObject();
        byLength.rows << QStringList{u"1"_s, tr("Cable chain for %1, %2 links").arg(chain["joint"_L1].toString(), QString::number(chain["links"_L1].toInteger())), chain["shown"_L1].toString(), {}};
    }
    if (!byLength.rows.isEmpty())
        groups << Group{.table = byLength, .beside = {}};
    return groups;
}

QStringList BillPages::notes(const QJsonObject &partsList) {
    const auto names = [&](QLatin1StringView key) {
        QStringList all;
        for (const auto &one : partsList[key].toArray())
            all << one.toString();
        return all.join(u", "_s);
    };
    QStringList notes;
    if (const auto left = names("notPlaced"_L1); !left.isEmpty())
        notes << tr("Not counted, as it is not placed in the assembly: %1").arg(left);
    if (const auto left = names("unfinished"_L1); !left.isEmpty())
        notes << tr("Without a size, as it has no shape now: %1").arg(left);
    qint64 unknown = 0;
    for (const auto &wires : partsList["wires"_L1].toArray())
        unknown += wires.toObject()["unknown"_L1].toInteger();
    if (unknown > 0)
        notes << tr("Wires without a length, as a pin is not in the model: %1").arg(unknown);
    if (const auto left = names("wiredOnce"_L1); !left.isEmpty())
        notes << tr("Placed more than once, with wires counted for one: %1").arg(left);
    return notes;
}

// trace: R-ASM-010.C5, C6
QList<PaperPage> BillPages::pages(const QList<Group> &groups, const QStringList &notes, const QString &project, bool onLetter) {
    if (groups.isEmpty())
        return {};
    const auto size = SheetLayoutDrawing::paperSize(onLetter).transposed(); // upright, as a list is read
    const auto most = qsizetype((size.height() - 2 * MARGIN - HEAD) / ROW);
    QList<QList<Line>> sheets(1);
    for (const auto &block : blocksOf(groups, notes, size.width() - 2 * MARGIN)) {
        if (!sheets.last().isEmpty() && sheets.last().size() + block.lines.size() > most) {
            sheets << QList<Line>();
            if (!block.lines.first().isHead && block.head.isHead)
                sheets.last() << block.head;
        }
        sheets.last() << block.lines;
    }
    QList<PaperPage> pages;
    for (qsizetype i = 0; i < sheets.size(); ++i) {
        const auto corner = tr("Bill of materials · Page %1 of %2").arg(QString::number(i + 1), QString::number(sheets.size()));
        pages << PaperPage{.size = size, .name = SheetLayoutDrawing::paperName(onLetter), .draw = [size, project, corner, lines = sheets[i]](QPainter &painter, double perMm) {
                               drawPage(painter, size, project, corner, lines, perMm);
                           }};
    }
    return pages;
}
