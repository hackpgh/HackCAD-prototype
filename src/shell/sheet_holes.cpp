#include "sheet_holes.h"

#include "sheet_paper.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonValue>
#include <QLineF>
#include <QPainter>
#include <QPen>
#include <QStringList>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr double THIN = 0.25, THICK = 0.5;  ///< The widths of the lines within a table and around it, in mm.
constexpr double ORIGIN = 1.5, CROSS = 3.5; ///< The radius of the mark 0,0 and how far its lines go, in mm.

QString said(const char *text) { return QCoreApplication::translate("SheetHoles", text); }

QPen penOf(const QColor &colour, double width, double perMm) { return {colour, std::max(0.6, width * perMm), Qt::SolidLine, Qt::FlatCap}; }

QColor lightOf(QColor colour) {
    colour.setAlphaF(0.18F);
    return colour;
}

} // namespace

void drawHoleTable(QPainter &painter, const QJsonObject &table, const PaperToScreen &at, double perMm, const TableLook &look) {
    const auto columns = table[u"columns"].toArray();
    const double height = table[u"height"].toDouble();
    /** One row: its rectangle divided by the columns, with a word in each. */
    const auto drawRow = [&](const QRectF &paper, const std::array<QString, 5> &words, bool isMarked) {
        const auto row = rectOnScreen(paper, at);
        if (isMarked)
            painter.fillRect(row, lightOf(look.marks));
        painter.setPen(penOf(look.colour, THIN, perMm));
        painter.drawRect(row);
        double left = row.left();
        for (qsizetype i = 0; i < columns.size() && i < static_cast<qsizetype>(words.size()); ++i) {
            const double width = columns[i].toObject()[u"width"].toDouble() * perMm;
            if (i > 0)
                painter.drawLine(QPointF(left, row.top()), QPointF(left, row.bottom()));
            painter.drawText(QRectF(left, row.top(), width, row.height()), Qt::AlignCenter | Qt::TextDontClip, words[static_cast<std::size_t>(i)]);
            left += width;
        }
    };
    painter.setBrush(Qt::NoBrush);
    setPaperFont(painter, height, perMm);
    std::array<QString, 5> names;
    for (qsizetype i = 0; i < columns.size() && i < static_cast<qsizetype>(names.size()); ++i)
        names[static_cast<std::size_t>(i)] = columns[i].toObject()[u"name"].toString();
    for (const auto &head : table[u"heads"].toArray()) {
        drawRow(paperRect(head), names, false);
        painter.setPen(penOf(look.colour, THICK, perMm));
        painter.drawRect(rectOnScreen(paperRect(head), at));
    }
    for (const auto &value : table[u"rows"].toArray()) {
        const auto row = value.toObject();
        drawRow(paperRect(row[u"row"]),
                {row[u"tag"].toString(), row[u"x"].toString(), row[u"y"].toString(), row[u"size"].toString(), row[u"depth"].toString()},
                !look.hole.isEmpty() && row[u"hole"].toString() == look.hole);
    }
    const auto whole = rectOnScreen(paperRect(table[u"rect"]), at);
    if (const auto message = table[u"message"].toString(); !message.isEmpty()) {
        painter.setPen(penOf(look.colour, THIN, perMm));
        painter.drawRect(whole);
        painter.setPen(table[u"state"].toString() == u"ok"_s ? look.colour : sheet_colours::AMBER);
        const double head = table[u"heads"].toArray().isEmpty() ? 0 : paperRect(table[u"heads"].toArray().first()).height() * perMm;
        painter.drawText(whole.adjusted(0, head, 0, 0), Qt::AlignCenter | Qt::TextDontClip, tableMessage(table));
    }
    if (look.isChosen) {
        painter.setPen(QPen(look.marks, 1.5, Qt::DashLine));
        painter.drawRect(whole.adjusted(-3, -3, 3, 3));
    }
}

void drawHoleTags(QPainter &painter, const QJsonObject &table, const PaperToScreen &at, double perMm, const TableLook &look) {
    painter.setBrush(Qt::NoBrush);
    setPaperFont(painter, table[u"height"].toDouble(), perMm);
    for (const auto &value : table[u"rows"].toArray()) {
        const auto row = value.toObject();
        const bool isMarked = !look.hole.isEmpty() && row[u"hole"].toString() == look.hole;
        if (const auto circle = numbersIn(row[u"circle"]); isMarked && circle.size() >= 3) {
            painter.setPen(QPen(look.marks, 2.5));
            painter.setBrush(lightOf(look.marks));
            const double radius = std::max(4.0, circle[2] * perMm);
            painter.drawEllipse(at({circle[0], circle[1]}), radius, radius);
            painter.setBrush(Qt::NoBrush);
        }
        painter.setPen(penOf(isMarked ? look.marks : look.colour, THIN, perMm));
        if (const auto n = numbersIn(row[u"leader"]); n.size() >= 4)
            painter.drawLine(at({n[0], n[1]}), at({n[2], n[3]}));
        painter.drawText(rectOnScreen(paperRect(row[u"rect"]), at), Qt::AlignCenter | Qt::TextDontClip, row[u"tag"].toString());
    }
    if (table[u"rows"].toArray().isEmpty())
        return;
    const auto origin = table[u"origin"].toObject();
    const QPointF zero(origin[u"x"].toDouble(), origin[u"y"].toDouble());
    painter.setPen(penOf(table[u"originGone"].toBool() ? sheet_colours::AMBER : look.colour, THIN, perMm));
    painter.drawEllipse(at(zero), ORIGIN * perMm, ORIGIN * perMm);
    painter.drawLine(at(zero - QPointF(CROSS, 0)), at(zero + QPointF(CROSS, 0)));
    painter.drawLine(at(zero - QPointF(0, CROSS)), at(zero + QPointF(0, CROSS)));
    const QRectF words(zero.x() - CROSS - 6, zero.y() - CROSS - table[u"height"].toDouble(), 8, table[u"height"].toDouble());
    painter.drawText(rectOnScreen(words, at), Qt::AlignCenter | Qt::TextDontClip, u"0,0"_s);
}

std::optional<TableHole> tableAt(const QJsonObject &table, const QPointF &paper) {
    const auto id = table[u"id"].toString();
    for (const auto &value : table[u"rows"].toArray())
        if (paperRect(value.toObject()[u"row"]).contains(paper))
            return TableHole{id, value.toObject()[u"hole"].toString()};
    for (const auto &head : table[u"heads"].toArray())
        if (paperRect(head).contains(paper))
            return TableHole{id, {}};
    if (table[u"rows"].toArray().isEmpty() && paperRect(table[u"rect"]).contains(paper))
        return TableHole{id, {}};
    return {};
}

std::optional<TableHole> holeAt(const QJsonObject &table, const QPointF &paper, double reach) {
    std::optional<TableHole> found;
    double least = 0;
    for (const auto &value : table[u"rows"].toArray()) {
        const auto row = value.toObject();
        const TableHole one{table[u"id"].toString(), row[u"hole"].toString()};
        if (paperRect(row[u"rect"]).contains(paper))
            return one;
        const auto circle = numbersIn(row[u"circle"]);
        if (circle.size() < 3)
            continue;
        const double away = QLineF(paper, {circle[0], circle[1]}).length();
        if (away <= std::max(circle[2], reach) && (!found || away < least)) {
            found = one;
            least = away;
        }
    }
    return found;
}

QJsonObject rowOf(const QJsonObject &table, const QString &hole) {
    for (const auto &value : table[u"rows"].toArray())
        if (value.toObject()[u"hole"].toString() == hole)
            return value.toObject();
    return {};
}

QString tableMessage(const QJsonObject &table) {
    // What the core says of a table without rows; named here so that it can be translated.
    [[maybe_unused]] static constexpr const char *KNOWN[] = {
        QT_TRANSLATE_NOOP("SheetHoles", "No holes face this view"),
        QT_TRANSLATE_NOOP("SheetHoles", "The part of this view could not be rebuilt"),
    };
    if (const auto message = table[u"message"].toString().toUtf8(); !message.isEmpty())
        return said(message.constData());
    return table[u"originGone"].toBool() ? said(QT_TRANSLATE_NOOP("SheetHoles", "The corner at 0,0 is gone · The table is measured from where it was")) : QString();
}

QString spokenTable(const QJsonObject &table) {
    const auto count = table[u"rows"].toArray().size(); // there are no translations, so "%n hole(s)" would be said as it stands
    QStringList words{said(QT_TRANSLATE_NOOP("SheetHoles", "Hole table")), viewInWords(table[u"view"].toString()),
                      count == 1 ? said(QT_TRANSLATE_NOOP("SheetHoles", "1 hole")) : said(QT_TRANSLATE_NOOP("SheetHoles", "%1 holes")).arg(count)};
    if (const auto message = tableMessage(table); !message.isEmpty())
        words << message;
    return words.join(u", "_s);
}

QString spokenRow(const QJsonObject &row, bool inches) {
    const auto depth = row[u"depth"].toString();
    const auto deep = inches ? said(QT_TRANSLATE_NOOP("SheetHoles", "%1 inches deep")) : said(QT_TRANSLATE_NOOP("SheetHoles", "%1 millimetres deep"));
    return said(QT_TRANSLATE_NOOP("SheetHoles", "Hole %1, x %2, y %3, %4, %5"))
        .arg(row[u"tag"].toString(), row[u"x"].toString(), row[u"y"].toString(), row[u"size"].toString(),
             depth == u"THRU"_s ? said(QT_TRANSLATE_NOOP("SheetHoles", "through")) : deep.arg(depth));
}
