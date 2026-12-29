#include "sheet_drawing.h"

#include "sheet_cuts.h"
#include "sheet_holes.h"
#include "sheet_paper.h"
#include "sheet_symbols.h"

#include <QFontMetrics>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <numbers>

using Qt::StringLiterals::operator""_s;

namespace {

using sheet_colours::AMBER, sheet_colours::GONE, sheet_colours::INK;
constexpr double LABEL = 2.2; ///< The height of the words of a title cell's label, in mm.
constexpr double TEXT = 3.5;  ///< That of its text.

} // namespace

QPen paperPen(const QJsonObject &styles, const QString &style, double k, const QColor &colour) {
    const auto look = styles[style].toObject();
    const double width = std::max(0.6, look[u"width"].toDouble(0.5) * k);
    QPen pen(colour, width, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin);
    if (look.contains(u"dash")) {
        const double dash = look[u"dash"].toDouble() * k / width, gap = look[u"gap"].toDouble() * k / width;
        QList<qreal> pattern{dash, gap};
        if (look.contains(u"dot"))
            pattern << look[u"dot"].toDouble() * k / width << gap;
        pen.setDashPattern(pattern);
    }
    return pen;
}

void drawPaperLine(QPainter &painter, const QJsonObject &line, const PaperToScreen &toScreen, double k) {
    const auto at = [&](double x, double y) { return toScreen({x, y}); };
    const auto n = numbersIn(line[u"numbers"]);
    const auto form = line[u"form"].toString();
    if (form == u"line"_s && n.size() >= 4) {
        painter.drawLine(at(n[0], n[1]), at(n[2], n[3]));
    } else if (form == u"circle"_s && n.size() >= 3) {
        painter.drawEllipse(at(n[0], n[1]), n[2] * k, n[2] * k);
    } else if (form == u"arc"_s && n.size() >= 5) {
        const auto middle = at(n[0], n[1]);
        const double r = n[2] * k;
        double sweep = n[4] - n[3];
        while (sweep <= 0)
            sweep += 2 * std::numbers::pi;
        QPainterPath path;
        const QRectF round(middle.x() - r, middle.y() - r, 2 * r, 2 * r);
        path.arcMoveTo(round, n[3] * 180 / std::numbers::pi);
        path.arcTo(round, n[3] * 180 / std::numbers::pi, sweep * 180 / std::numbers::pi);
        painter.drawPath(path);
    } else if (form == u"ellipse"_s && n.size() >= 5) {
        const double c = std::hypot(n[2] - n[0], n[3] - n[1]), b = n[4], a = std::hypot(b, c);
        painter.save();
        painter.translate(at(n[0], n[1]));
        painter.rotate(-std::atan2(n[3] - n[1], n[2] - n[0]) * 180 / std::numbers::pi);
        painter.drawEllipse(QPointF(), a * k, b * k);
        painter.restore();
    } else if (n.size() >= 4) { // a curve through points
        QPolygonF points;
        for (qsizetype i = 0; i + 1 < n.size(); i += 2)
            points << at(n[i], n[i + 1]);
        painter.drawPolyline(points);
    }
}

ViewLines viewLines(const QJsonObject &view) {
    return {view[u"lines"].toArray(), view[u"centres"].toArray(), view[u"cuts"].toArray(), view[u"cuttings"].toArray(), view[u"threads"].toArray()};
}

QRectF viewBox(const QJsonObject &view) {
    if (view.contains(u"box"))
        return paperRect(view[u"box"]);
    return {view[u"x"].toDouble() - 10, view[u"y"].toDouble() - 10, 20, 20};
}

QRectF rectOnScreen(const QRectF &paper, const PaperToScreen &at) {
    return {at(paper.topLeft() + QPointF(0, paper.height())), at(paper.topLeft() + QPointF(paper.width(), 0))};
}

QSizeF paperSize(const QJsonObject &sheet) {
    const auto paper = sheet[u"paper"].toObject();
    return {paper[u"width"].toDouble(), paper[u"height"].toDouble()};
}

void drawSheetFrame(QPainter &painter, const QJsonObject &sheet, const PaperToScreen &at, double k) {
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(INK, std::max(1.0, 0.7 * k)));
    painter.drawRect(rectOnScreen(paperRect(sheet[u"border"]), at));
    for (const auto &value : sheet[u"titleBlock"].toObject()[u"cells"].toArray()) {
        const auto cell = value.toObject();
        const auto place = rectOnScreen(paperRect(cell[u"rect"]), at);
        painter.setPen(QPen(INK, std::max(1.0, 0.35 * k)));
        painter.drawRect(place);
        const auto inside = place.adjusted(1.2 * k, 0.8 * k, -1.2 * k, -0.8 * k);
        setPaperFont(painter, LABEL, k);
        painter.setPen(GONE);
        painter.drawText(inside, Qt::AlignLeft | Qt::AlignTop, cell[u"label"].toString());
        const auto text = cell[u"text"].toString();
        painter.setPen(INK);
        for (double height = TEXT; height >= LABEL; height -= 0.25) { // a long one is written smaller, and cut only below that
            setPaperFont(painter, height, k);
            if (painter.fontMetrics().horizontalAdvance(text) <= inside.width())
                break;
        }
        painter.drawText(inside, Qt::AlignLeft | Qt::AlignBottom,
                         painter.fontMetrics().elidedText(text, Qt::ElideRight, static_cast<int>(inside.width())));
    }
}

void drawSheetView(QPainter &painter, const QJsonObject &sheet, const QJsonObject &view, const ViewLines &drawn, const PaperToScreen &toScreen,
                   double k) {
    const auto kind = view[u"kind"].toString();
    const auto at = [&](double x, double y) { return toScreen({x, y}); };
    const auto state = view[u"state"].toString();
    const auto colour = state == u"deleted"_s ? GONE : INK;
    const auto styles = sheet[u"styles"].toObject();
    drawHatching(painter, drawn.cuts, toScreen, paperPen(styles, u"hatch"_s, k, colour)); // under the lines
    const auto drawLine = [&](const QJsonObject &line) {
        painter.setPen(paperPen(styles, line[u"style"].toString(), k, colour));
        drawPaperLine(painter, line, toScreen, k);
    };
    for (const auto &lines : {drawn.lines, drawn.threads}) // the simplified threads over the lines of their holes (R-DRW-009 C4)
        for (const auto &line : lines)
            drawLine(line.toObject());
    painter.setPen(paperPen(styles, u"centre"_s, k, colour));
    for (const auto &value : drawn.centres) {
        const auto n = numbersIn(value.toObject()[u"numbers"]);
        if (value.toObject()[u"form"].toString() == u"mark"_s && n.size() >= 3) {
            painter.drawLine(at(n[0] - n[2], n[1]), at(n[0] + n[2], n[1]));
            painter.drawLine(at(n[0], n[1] - n[2]), at(n[0], n[1] + n[2]));
        } else if (n.size() >= 4) {
            painter.drawLine(at(n[0], n[1]), at(n[2], n[3]));
        }
    }
    for (const auto &cutting : drawn.cuttings)
        drawCutting(painter, cutting.toObject(), toScreen, k, paperPen(styles, u"cutting"_s, k, colour));
    const auto onScreen = rectOnScreen(viewBox(view), toScreen);
    painter.setBrush(Qt::NoBrush);
    setPaperFont(painter, TEXT, k);
    QStringList under;
    if (kind.startsWith(u"section-"))
        under << viewName(kind);
    if (kind.startsWith(u"detail-")) {
        painter.setPen(paperPen(styles, u"hatch"_s, k, colour)); // thin: where it was cut out of its view
        painter.drawEllipse(onScreen);
        under << view[u"title"].toString(); // with its scale
    } else if (view.contains(u"scaleText")) {
        under << SheetPaper::tr("Scale %1").arg(view[u"scaleText"].toString());
    }
    if (!view[u"message"].toString().isEmpty())
        under << view[u"message"].toString();
    if (!under.isEmpty()) {
        painter.setPen(state == u"ok"_s ? INK : state == u"deleted"_s ? GONE : AMBER);
        const QRectF words(onScreen.left() - 40 * k, onScreen.bottom() + 1.5 * k, onScreen.width() + 80 * k, 12 * k);
        painter.drawText(words, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, under.join(u'\n'));
    }
}

void drawSheet(QPainter &painter, const QJsonObject &sheet, double perMm) {
    const auto size = paperSize(sheet);
    const auto at = [&](const QPointF &paper) { return QPointF(paper.x() * perMm, (size.height() - paper.y()) * perMm); };
    drawSheetFrame(painter, sheet, at, perMm);
    for (const auto &value : sheet[u"views"].toArray())
        drawSheetView(painter, sheet, value.toObject(), viewLines(value.toObject()), at, perMm);
    for (const auto &value : sheet[u"dimensions"].toArray())
        drawDimension(painter, value.toObject(), at, perMm, INK);
    for (const auto &value : sheet[u"holeTables"].toArray()) {
        drawHoleTable(painter, value.toObject(), at, perMm, {.colour = INK});
        drawHoleTags(painter, value.toObject(), at, perMm, {.colour = INK});
    }
    for (const auto &value : sheet[u"symbols"].toArray())
        drawSheetSymbol(painter, value.toObject(), at, at, perMm, INK);
    drawSymbolNotes(painter, sheet[u"notes"].toArray(), at, perMm);
}
