#include "sheet_symbols.h"

#include "sheet_paper.h"
#include "translations.h"

#include <QCoreApplication>
#include <QJsonValue>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QStringList>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

constexpr double THIN = 0.25; ///< The width of the lines, in mm.

QString said(const char *text) { return QCoreApplication::translate("SheetSymbols", text); }

void drawTexts(QPainter &painter, const QJsonArray &texts, const PaperToScreen &at, double perMm, int alignment) {
    for (const auto &value : texts) {
        const auto one = value.toObject();
        const auto rect = paperRect(one["rect"_L1]);
        setPaperFont(painter, one["height"_L1].toDouble(), perMm);
        painter.drawText(QRectF(at(rect.bottomLeft()), at(rect.topRight())), alignment | Qt::TextDontClip, coreWords(one["text"_L1].toString()));
    }
}

} // namespace

bool isFrame(const QJsonObject &symbol) { return symbol["kind"_L1].toString() == "geometric_tolerance"_L1; }

bool isRight(const QJsonObject &symbol) { return symbol["state"_L1].toString() == "ok"_L1; }

QString missingDatum(const QJsonObject &symbol) { return symbol["missing"_L1].toString(); }

void drawInk(QPainter &painter, const QJsonObject &ink, const PaperToScreen &at, double perMm, const QPen &pen) {
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    for (const auto &line : ink["lines"_L1].toArray())
        if (const auto n = numbersIn(line); n.size() >= 4)
            painter.drawLine(at({n[0], n[1]}), at({n[2], n[3]}));
    for (const auto &circle : ink["circles"_L1].toArray())
        if (const auto n = numbersIn(circle); n.size() >= 3)
            painter.drawEllipse(at({n[0], n[1]}), n[2] * perMm, n[2] * perMm);
    painter.setPen(Qt::NoPen);
    painter.setBrush(pen.color());
    for (const auto &triangle : ink["filled"_L1].toArray())
        if (const auto n = numbersIn(triangle); n.size() >= 6)
            painter.drawPolygon(QPolygonF{at({n[0], n[1]}), at({n[2], n[3]}), at({n[4], n[5]})});
    painter.setBrush(Qt::NoBrush);
}

void drawSheetSymbol(QPainter &painter, const QJsonObject &symbol, const PaperToScreen &at, const PaperToScreen &atFace, double perMm, const QColor &colour) {
    const auto rect = paperRect(symbol["rect"_L1]);
    const auto whole = rect.adjusted(-0.01, -0.01, 0.01, 0.01);
    const auto put = [&](const QPointF &point) { return whole.contains(point) ? at(point) : atFace(point); };
    drawInk(painter, symbol, put, perMm, QPen(colour, std::max(1.0, THIN * perMm), Qt::SolidLine, Qt::RoundCap));
    painter.setPen(colour);
    drawTexts(painter, symbol["texts"_L1].toArray(), at, perMm, Qt::AlignCenter);
    if (!isRight(symbol))
        drawWarningBeside(painter, QRectF(at(rect.bottomLeft()), at(rect.topRight())), perMm, colour);
}

void drawSymbolNotes(QPainter &painter, const QJsonArray &notes, const PaperToScreen &at, double perMm) {
    painter.setPen(Qt::black);
    drawTexts(painter, notes, at, perMm, int(Qt::AlignLeft) | Qt::AlignVCenter);
}

bool isOnSymbol(const QJsonObject &symbol, const QPointF &paper, double reach) {
    if (paperRect(symbol["rect"_L1]).adjusted(-reach, -reach, reach, reach).contains(paper))
        return true;
    return std::ranges::any_of(symbol["lines"_L1].toArray(), [&](const QJsonValue &line) {
        const auto n = numbersIn(line);
        return n.size() >= 4 && distanceToLine({n[0], n[1]}, {n[2], n[3]}, paper) <= reach;
    });
}

QString characteristicName(const QString &id) { return coreWords(id.left(1).toUpper() + id.mid(1)); }

QString symbolText(const QJsonObject &symbol) {
    if (!isFrame(symbol))
        return symbol["kind"_L1].toString() == "datum"_L1
                   ? said(QT_TRANSLATE_NOOP("SheetSymbols", "Datum %1")).arg(symbol["text"_L1].toString().section(u' ', -1))
                   : symbol["text"_L1].toString();
    const auto name = characteristicName(symbol["characteristic"_L1].toString());
    QStringList words; // the value, then the letters
    for (const auto &one : symbol["texts"_L1].toArray())
        words << one.toObject()["text"_L1].toString();
    if (words.isEmpty())
        return name;
    const auto value = words.takeFirst();
    return words.isEmpty() ? u"%1 %2"_s.arg(name, value)
                           : said(QT_TRANSLATE_NOOP("SheetSymbols", "%1 %2 to %3")).arg(name, value, words.join(u", "_s));
}

QString symbolMessage(const QJsonObject &symbol) {
    const auto letter = missingDatum(symbol);
    return letter.isEmpty() ? coreWords(symbol["message"_L1].toString())
                            : said(QT_TRANSLATE_NOOP("SheetSymbols", "Datum %1 is gone")).arg(letter);
}

QString spokenSymbol(const QJsonObject &symbol) {
    QStringList words;
    if (isFrame(symbol))
        words << said(QT_TRANSLATE_NOOP("SheetSymbols", "Tolerance"));
    else if (symbol["kind"_L1].toString() == "finish"_L1)
        words << said(QT_TRANSLATE_NOOP("SheetSymbols", "Finish symbol"));
    words << symbolText(symbol) << viewInWords(symbol["view"_L1].toString());
    if (const auto message = symbolMessage(symbol); !message.isEmpty())
        words << message;
    return words.join(u", "_s);
}
