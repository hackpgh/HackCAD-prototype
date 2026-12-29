#include "sheet_dimensions.h"

#include "sheet_paper.h"

#include <QCoreApplication>
#include <QFont>
#include <QFontMetricsF>
#include <QJsonArray>
#include <QJsonValue>
#include <QLineF>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QRegularExpression>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr double THIN = 0.25;                  ///< The width of the lines of a dimension, in mm.
constexpr double ARROW = 3, ARROW_WIDTH = 1;   ///< The length and the width of an arrow, in mm.
constexpr double DEGREES = 180 / std::numbers::pi;

QString said(const char *text) { return QCoreApplication::translate("SheetDimensions", text); }

} // namespace

void drawWarningBeside(QPainter &painter, const QRectF &place, double perMm, const QColor &colour) {
    const double radius = std::max(5.0, place.height() / 2);
    const QPointF middle(place.left() - radius * 1.3, place.center().y());
    painter.setPen(QPen(colour, std::max(1.2, 0.4 * perMm), Qt::SolidLine, Qt::RoundCap));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(middle, radius, radius);
    painter.drawLine(middle - QPointF(0, radius * 0.55), middle + QPointF(0, radius * 0.1));
    painter.drawPoint(middle + QPointF(0, radius * 0.5));
}

QList<double> numbersIn(const QJsonValue &value) {
    QList<double> numbers;
    for (const auto &n : value.toArray())
        numbers << n.toDouble();
    return numbers;
}

double distanceToLine(const QPointF &from, const QPointF &to, const QPointF &point) {
    const auto along = to - from, off = point - from;
    const double length = QPointF::dotProduct(along, along);
    const double share = length > 0 ? std::clamp(QPointF::dotProduct(off, along) / length, 0.0, 1.0) : 0.0;
    return QLineF(from + along * share, point).length();
}

QRectF paperRect(const QJsonValue &value) {
    const auto rect = value.toObject();
    return {rect[u"x"].toDouble(), rect[u"y"].toDouble(), rect[u"width"].toDouble(), rect[u"height"].toDouble()};
}

void setPaperFont(QPainter &painter, double height, double perMm) {
    auto font = painter.font();
    font.setPixelSize(std::max(8, static_cast<int>(std::lround(height * perMm))));
    for (const char *change : {"calt", "clig", "liga"}) // a sign for two letters, or another colon between figures, has no name in a PDF
        font.setFeature(QFont::Tag::fromString(QLatin1StringView(change)).value(), 0);
    painter.setFont(font);
}

namespace {

/** The sign of the core between two values that stand one above the other. */
constexpr QChar OVER(0x2044);

/** A piece of a line of a label: words, or two values one above the other. */
struct LabelPiece {
    QString text, below;
    double width = 0;
};

/** Splits a line as the core does when it makes room for it: what stands before the first figure or sign of a word stays before both values. */
QList<LabelPiece> piecesOf(const QString &line, const QFontMetricsF &metrics) {
    QList<LabelPiece> pieces;
    const auto add = [&](const QString &text, const QString &below = {}) {
        pieces << LabelPiece{text, below, std::max(metrics.horizontalAdvance(text), metrics.horizontalAdvance(below))};
    };
    static const QRegularExpression first(u"[+0-9.\u2212]"_s);
    QString plain;
    for (const auto &word : line.split(u' ')) {
        const auto over = word.indexOf(OVER);
        if (over >= 0) {
            const auto begin = std::clamp<qsizetype>(word.indexOf(first), 0, over);
            add(plain + word.first(begin));
            add(word.sliced(begin, over - begin), word.sliced(over + 1));
            plain.clear();
        } else {
            plain += word;
        }
        plain += u' ';
    }
    plain.chop(1);
    add(plain);
    return pieces;
}

/** Draws the text of a label in the middle of its place, with the values of a tolerance one above the other (R-MACH-002 C6). */
void drawLabel(QPainter &painter, const QRectF &place, const QString &text) {
    if (!text.contains(OVER)) {
        painter.drawText(place, Qt::AlignCenter | Qt::TextDontClip, text);
        return;
    }
    const auto lines = text.split(u'\n');
    const QFontMetricsF metrics(painter.font(), painter.device());
    const double one = metrics.height();
    const auto rows = static_cast<double>(lines.size() + std::ranges::count_if(lines, [](const QString &line) { return line.contains(OVER); }));
    double top = place.center().y() - rows * one / 2;
    for (const auto &line : lines) {
        const auto pieces = piecesOf(line, metrics);
        const double high = line.contains(OVER) ? 2 * one : one;
        const double wide = std::accumulate(pieces.begin(), pieces.end(), 0.0, [](double sum, const LabelPiece &piece) { return sum + piece.width; });
        double left = place.center().x() - wide / 2;
        for (const auto &piece : pieces) {
            const auto put = [&](const QString &words, double from, double height) {
                painter.drawText(QRectF(left, from, piece.width, height), int(Qt::AlignLeft) | Qt::AlignVCenter | Qt::TextDontClip | Qt::TextSingleLine, words);
            };
            if (piece.below.isEmpty()) {
                put(piece.text, top, high);
            } else {
                put(piece.text, top, one);
                put(piece.below, top + one, one);
            }
            left += piece.width;
        }
        top += high;
    }
}

} // namespace

void drawArrowHead(QPainter &painter, const QPointF &tip, const QPointF &way, const PaperToScreen &at) {
    const QPointF side(-way.y() * ARROW_WIDTH / 2, way.x() * ARROW_WIDTH / 2);
    painter.drawPolygon(QPolygonF{at(tip), at(tip - way * ARROW + side), at(tip - way * ARROW - side)});
}

void drawDimension(QPainter &painter, const QJsonObject &drawn, const PaperToScreen &at, double perMm, const QColor &colour, bool marked) {
    const QPen pen(colour, std::max(0.6, THIN * perMm), Qt::SolidLine, Qt::FlatCap);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    for (const auto &strokes : {drawn[u"extensions"].toArray(), drawn[u"dimensionLines"].toArray()})
        for (const auto &stroke : strokes)
            if (const auto n = numbersIn(stroke); n.size() >= 4)
                painter.drawLine(at({n[0], n[1]}), at({n[2], n[3]}));
    for (const auto &bow : drawn[u"bows"].toArray())
        if (const auto n = numbersIn(bow); n.size() >= 5) {
            const auto middle = at({n[0], n[1]});
            const double r = n[2] * perMm;
            const QRectF round(middle.x() - r, middle.y() - r, 2 * r, 2 * r);
            QPainterPath path;
            path.arcMoveTo(round, n[3] * DEGREES);
            path.arcTo(round, n[3] * DEGREES, n[4] * DEGREES);
            painter.drawPath(path);
        }
    painter.setPen(Qt::NoPen);
    painter.setBrush(colour);
    for (const auto &arrow : drawn[u"arrows"].toArray())
        if (const auto n = numbersIn(arrow); n.size() >= 4) {
            drawArrowHead(painter, {n[0], n[1]}, {n[2], n[3]}, at);
        }
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    const auto rect = paperRect(drawn[u"rect"]);
    const QRectF label(at(rect.topLeft() + QPointF(0, rect.height())), at(rect.topLeft() + QPointF(rect.width(), 0)));
    setPaperFont(painter, drawn[u"height"].toDouble(), perMm);
    drawLabel(painter, label, drawn[u"text"].toString());
    if (marked)
        drawWarningBeside(painter, label, perMm, colour);
}

bool isOnDimension(const QJsonObject &drawn, const QPointF &paper, double reach) {
    if (paperRect(drawn[u"rect"]).adjusted(-reach, -reach, reach, reach).contains(paper))
        return true;
    for (const auto &line : drawn[u"dimensionLines"].toArray())
        if (const auto n = numbersIn(line); n.size() >= 4 && distanceToLine({n[0], n[1]}, {n[2], n[3]}, paper) <= reach)
            return true;
    for (const auto &bow : drawn[u"bows"].toArray())
        if (const auto n = numbersIn(bow); n.size() >= 5) {
            const QPointF off = paper - QPointF(n[0], n[1]);
            const double start = n[4] < 0 ? n[3] + n[4] : n[3];
            const double turn = std::remainder(std::atan2(off.y(), off.x()) - start, 2 * std::numbers::pi);
            const double past = turn < 0 ? turn + 2 * std::numbers::pi : turn;
            if (past <= std::abs(n[4]) && std::abs(std::hypot(off.x(), off.y()) - n[2]) <= reach)
                return true;
        }
    return false;
}

QString dimensionKind(const QJsonObject &dimension) {
    const auto measured = dimension[u"measured"].toObject();
    const auto form = measured[u"form"].toString();
    if (form == u"diameter"_s)
        return said(QT_TRANSLATE_NOOP("SheetDimensions", "diameter"));
    if (form == u"radius"_s)
        return said(QT_TRANSLATE_NOOP("SheetDimensions", "radius"));
    if (form == u"angle"_s)
        return said(QT_TRANSLATE_NOOP("SheetDimensions", "angle"));
    const auto way = numbersIn(measured[u"way"]);
    const auto view = dimension[u"view"].toString();
    constexpr double LEVEL = 1e-6;
    if (way.size() >= 2 && std::abs(way[1]) < LEVEL)
        return view == u"right"_s ? said(QT_TRANSLATE_NOOP("SheetDimensions", "depth")) : said(QT_TRANSLATE_NOOP("SheetDimensions", "width"));
    if (way.size() >= 2 && std::abs(way[0]) < LEVEL)
        return view == u"top"_s || view == u"bottom"_s ? said(QT_TRANSLATE_NOOP("SheetDimensions", "depth"))
                                                       : said(QT_TRANSLATE_NOOP("SheetDimensions", "height"));
    return said(QT_TRANSLATE_NOOP("SheetDimensions", "length"));
}

QString dimensionText(const QJsonObject &dimension) { return dimension[u"text"].toString().replace(OVER, u" / "_s); }

QString dimensionMessage(const QJsonObject &dimension) {
    // What the core says of one that was not found again; named here so that it can be translated.
    [[maybe_unused]] static constexpr const char *KNOWN[] = {
        QT_TRANSLATE_NOOP("SheetDimensions", "The edge this measured is gone"),
        QT_TRANSLATE_NOOP("SheetDimensions", "The size this showed is gone"),
        QT_TRANSLATE_NOOP("SheetDimensions", "The edge this measured has changed · Is this still the one?"),
    };
    const auto message = dimension[u"message"].toString().toUtf8();
    return message.isEmpty() ? QString() : said(message.constData());
}

QString spokenDimension(const QJsonObject &dimension, bool inches) {
    const auto measured = dimension[u"measured"].toObject();
    auto value = dimensionText(dimension);
    if (measured[u"form"].toString() == u"angle"_s)
        value.replace(u"°"_s, said(QT_TRANSLATE_NOOP("SheetDimensions", " degrees")));
    else if (inches)
        value = said(QT_TRANSLATE_NOOP("SheetDimensions", "%1 inches")).arg(value);
    else
        value = said(QT_TRANSLATE_NOOP("SheetDimensions", "%1 millimetres")).arg(value);
    QStringList words{said(QT_TRANSLATE_NOOP("SheetDimensions", "Dimension")), value, dimensionKind(dimension),
                      viewInWords(dimension[u"view"].toString())};
    if (const auto message = dimensionMessage(dimension); !message.isEmpty())
        words << message;
    return words.join(u", "_s);
}
