#include "sheet_layout_drawing.h"

#include "sheet_dimensions.h"
#include "sheet_drawing.h"

#include <QFontMetricsF>
#include <QJsonArray>
#include <QJsonObject>
#include <QLineF>
#include <QPainter>
#include <QPen>
#include <QRectF>
#include <QTransform>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr double MARGIN = 10, HEAD = 7, LINE = 4.4, NAME = 3.8, TEXT = 2.9; ///< Of a printed page, in mm.
constexpr double LEAST_DRAWING = 80;                                        ///< What the list leaves for the sheet, in mm.
constexpr int COLUMNS = 3;                                                  ///< Of the printed list.

/** Where a place on the sheet is drawn; its length runs to the right and its width up. */
struct Scale {
    QRectF sheet;
    double factor = 1;

    QPointF at(double x, double y) const { return {sheet.left() + x * factor, sheet.bottom() - y * factor}; }
    QRectF box(const QJsonObject &part) const {
        const double x = part["x"_L1].toDouble(), y = part["y"_L1].toDouble();
        return QRectF(at(x, y + part["across"_L1].toDouble()), at(x + part["along"_L1].toDouble(), y));
    }
};

Scale fitted(const QRectF &into, const QJsonObject &stock) {
    const QSizeF size(stock["length"_L1].toDouble(), stock["width"_L1].toDouble());
    if (size.isEmpty() || into.isEmpty())
        return {};
    const double factor = std::min(into.width() / size.width(), into.height() / size.height());
    QRectF sheet(QPointF(), size * factor);
    sheet.moveCenter(into.center());
    return {.sheet = sheet, .factor = factor};
}

/** Lines along the grain, of the sheet and so of its parts. */
void drawGrain(QPainter &painter, const QRectF &box, double apart) {
    const double inset = std::min(box.width() * 0.04, apart / 2);
    for (double y = box.top() + apart / 2; y < box.bottom(); y += apart)
        painter.drawLine(QPointF(box.left() + inset, y), QPointF(box.right() - inset, y));
}

/**
 * The name and the size on one line or two, along the part's longer side when they fit nowhere else, or else its number. Returns where
 * they are, empty for none.
 */
QRectF drawWords(QPainter &painter, const QRectF &box, const QString &name, const QString &size, const QString &number, const QColor &behind) {
    const QFontMetricsF metrics(painter.font(), painter.device());
    const double high = metrics.height(), gap = high * 0.3;
    const auto draw = [&](const QStringList &lines, bool upright) {
        double wide = 0;
        QRectF taken;
        for (const auto &line : lines)
            wide = std::max(wide, metrics.horizontalAdvance(line));
        const double room = upright ? box.height() : box.width(), across = upright ? box.width() : box.height();
        if (wide + 2 * gap > room || high * double(lines.size()) > across)
            return taken;
        painter.save();
        painter.translate(box.center());
        if (upright)
            painter.rotate(-90);
        const QRectF words(-wide / 2, -high * double(lines.size()) / 2, wide, high * double(lines.size()));
        painter.fillRect(words.adjusted(-gap, 0, gap, 0), behind);
        for (qsizetype i = 0; i < lines.size(); ++i)
            painter.drawText(QRectF(words.left(), words.top() + high * double(i), wide, high), Qt::AlignCenter | Qt::TextDontClip | Qt::TextSingleLine, lines[i]);
        painter.restore();
        taken.setSize(upright ? words.size().transposed() : words.size());
        taken.moveCenter(box.center());
        return taken;
    };
    const auto both = u"%1 · %2"_s.arg(name, size);
    const QList<std::pair<QStringList, bool>> ways{{{both}, false}, {{name, size}, false}, {{both}, true}, {{name, size}, true}, {{number}, false}};
    for (const auto &[lines, upright] : ways)
        if (const auto taken = draw(lines, upright); !taken.isEmpty())
            return taken;
    return {};
}

/** The dashed lines of the cuts from edge to edge. */
void drawCuts(QPainter &painter, const QList<QLineF> &cuts, const SheetLayoutDrawing::Look &look) {
    painter.setPen(QPen(look.cut, look.line * 2, Qt::DashLine));
    painter.drawLines(cuts);
}

/** The numbers of the cuts in circles, each near the start of its line where it hides neither words nor another number. */
void drawNumbers(QPainter &painter, const QList<QLineF> &cuts, QList<QRectF> taken, const SheetLayoutDrawing::Look &look) {
    const double radius = QFontMetricsF(painter.font(), painter.device()).height() * 0.6;
    painter.setPen(QPen(look.cut, look.line));
    painter.setBrush(look.sheet);
    for (qsizetype i = 0; i < cuts.size(); ++i) {
        const double length = std::max(cuts[i].length(), 1e-6);
        const auto circle = [&](double along) {
            const auto middle = cuts[i].pointAt(std::min(0.5, along / length));
            return QRectF(middle.x() - radius, middle.y() - radius, 2 * radius, 2 * radius);
        };
        auto place = circle(radius * 1.4);
        for (double along = radius * 1.4; along < length / 2; along += radius / 2)
            if (std::ranges::none_of(taken, [&](const QRectF &one) { return one.intersects(circle(along)); })) {
                place = circle(along);
                break;
            }
        taken << place;
        painter.drawEllipse(place);
        painter.drawText(place, Qt::AlignCenter | Qt::TextDontClip, QString::number(i + 1));
    }
    painter.setBrush(Qt::NoBrush);
}

QJsonObject sheetOf(const QJsonObject &stock, qsizetype sheet) { return stock["sheets"_L1].toArray()[sheet].toObject(); }

} // namespace

// trace: R-WOOD-018.C5
QString SheetLayoutDrawing::heading(const QJsonObject &stock, qsizetype sheet) {
    return tr("%1 · sheet %2 of %3 · %4 % used")
        .arg(stock["stock"_L1]["name"_L1].toString())
        .arg(sheet + 1)
        .arg(stock["sheets"_L1].toArray().size())
        .arg(std::lround(sheetOf(stock, sheet)["used"_L1].toDouble()));
}

QStringList SheetLayoutDrawing::parts(const QJsonObject &stock, qsizetype sheet) {
    QStringList all;
    for (const auto &part : sheetOf(stock, sheet)["parts"_L1].toArray()) {
        const auto grain = !part["grain"_L1].toBool()   ? tr("no grain")
                           : part["turned"_L1].toBool() ? tr("grain across it")
                                                        : tr("grain along it");
        all << tr("%1 · %2 · %3 · %4").arg(QString::number(all.size() + 1), part["name"_L1].toString(), part["size"_L1].toString(), grain);
    }
    return all;
}

// trace: R-WOOD-018.C3, C4
void SheetLayoutDrawing::paint(QPainter &painter, const QRectF &into, const QJsonObject &stock, qsizetype sheet, const Look &look) {
    const auto scale = fitted(into, stock);
    if (scale.sheet.isEmpty())
        return;
    const auto drawn = sheetOf(stock, sheet);
    painter.setPen(QPen(look.ink, look.line));
    painter.setBrush(look.sheet);
    painter.drawRect(scale.sheet);
    const double apart = QFontMetricsF(painter.font(), painter.device()).height();
    const auto parts = drawn["parts"_L1].toArray();
    for (const auto &value : parts) {
        const auto part = value.toObject();
        const auto box = scale.box(part);
        painter.setPen(Qt::NoPen);
        painter.setBrush(look.part);
        painter.drawRect(box);
        painter.setBrush(Qt::NoBrush);
        if (part["grain"_L1].toBool()) {
            painter.setPen(QPen(look.quiet, look.line * 0.6));
            drawGrain(painter, box, apart);
        }
        painter.setPen(QPen(look.ink, look.line));
        painter.drawRect(box);
    }
    QList<QLineF> cuts;
    for (const auto &cut : drawn["cuts"_L1].toArray())
        cuts << QLineF(scale.at(cut[0].toDouble(), cut[1].toDouble()), scale.at(cut[2].toDouble(), cut[3].toDouble()));
    drawCuts(painter, cuts, look);
    painter.setPen(look.ink);
    QList<QRectF> words;
    for (qsizetype i = 0; i < parts.size(); ++i)
        words << drawWords(painter, scale.box(parts[i].toObject()), parts[i]["name"_L1].toString(), parts[i]["size"_L1].toString(), QString::number(i + 1), look.part);
    drawNumbers(painter, cuts, words, look);
}

// trace: R-WOOD-018.C8
QList<PaperPage> SheetLayoutDrawing::pages(const QJsonObject &layout, const QString &project, bool onLetter) {
    const auto size = paperSize(onLetter);
    const auto kerf = layout["settings"_L1]["kerfShown"_L1]["text"_L1].toString();
    QList<PaperPage> pages;
    for (const auto &value : layout["stocks"_L1].toArray()) {
        const auto stock = value.toObject();
        const auto count = stock["sheets"_L1].toArray().size();
        for (qsizetype sheet = 0; sheet < count; ++sheet)
            pages << PaperPage{.size = size, .name = paperName(onLetter), .draw = [=](QPainter &painter, double perMm) {
                const QRectF page(MARGIN * perMm, MARGIN * perMm, (size.width() - 2 * MARGIN) * perMm, (size.height() - 2 * MARGIN) * perMm);
                const Look look{.ink = sheet_colours::INK, .quiet = QColor(0xb8, 0xb8, 0xb8), .sheet = Qt::white, .part = QColor(0xf1, 0xe9, 0xdb), .cut = QColor(0xc0, 0x39, 0x1b), .line = 0.25 * perMm};
                const auto write = [&](const QRectF &where, Qt::Alignment way, const QString &words) {
                    painter.setPen(look.ink);
                    painter.drawText(where, int(way) | Qt::AlignVCenter | Qt::TextSingleLine,
                                     QFontMetricsF(painter.font(), painter.device()).elidedText(words, Qt::ElideMiddle, where.width()));
                };
                setPaperFont(painter, NAME, perMm);
                write({page.left(), page.top(), page.width() * 0.7, HEAD * perMm}, Qt::AlignLeft, heading(stock, sheet));
                write({page.left() + page.width() * 0.72, page.top(), page.width() * 0.28, HEAD * perMm}, Qt::AlignRight, project);

                const auto list = parts(stock, sheet);
                const auto rows = (list.size() + COLUMNS - 1) / COLUMNS;
                const double line = std::min(LINE * perMm, (page.height() - (HEAD + LINE + LEAST_DRAWING) * perMm) / double(std::max<qsizetype>(rows, 1)));
                const double top = page.bottom() - line * double(rows);
                setPaperFont(painter, TEXT * line / (LINE * perMm), perMm);
                for (qsizetype i = 0; i < list.size(); ++i) {
                    const double column = page.width() / COLUMNS;
                    write({page.left() + column * double(i / rows), top + line * double(i % rows), column - 2 * perMm, line}, Qt::AlignLeft, list[i]);
                }
                setPaperFont(painter, TEXT, perMm);
                const double legend = top - LINE * perMm;
                write({page.left(), legend, page.width(), LINE * perMm}, Qt::AlignLeft,
                      tr("Sheet %1 × %2 · the cuts take %3 each · dashed lines: make these cuts first, in the order of their numbers")
                          .arg(stock["shown"_L1]["length"_L1]["text"_L1].toString(), stock["shown"_L1]["width"_L1]["text"_L1].toString(), kerf));
                paint(painter, {page.left(), page.top() + HEAD * perMm, page.width(), legend - page.top() - (HEAD + 2) * perMm}, stock, sheet, look);
            }};
    }
    return pages;
}
