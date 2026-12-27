#include "turning_template_drawing.h"

#include "sheet_dimensions.h"
#include "sheet_drawing.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QRectF>

using Qt::StringLiterals::operator""_s;

namespace {

using sheet_colours::INK;

constexpr double NAME = 3.5, TEXT = 3, SMALL = 2.6; ///< The heights of words, in mm.
constexpr double ROUND = 2.4;                       ///< The circle around the number of a station.
constexpr double HEAD = 6;                          ///< The room for the name at the top of a page.

/** A page while it is drawn: what it is drawn on, and where a place on paper is there. */
struct Paper {
    QPainter &painter;
    double perMm, height;

    QPointF at(const QPointF &place) const { return {place.x() * perMm, (height - place.y()) * perMm}; }
    /** A rectangle from its upper left corner. */
    QRectF box(const QPointF &corner, double wide, double high) const { return {at(corner), QSizeF(wide, high) * perMm}; }
    void write(const QRectF &where, Qt::Alignment way, const QString &words, double size) const {
        setPaperFont(painter, size, perMm);
        painter.setPen(INK);
        painter.drawText(where, int(way) | Qt::AlignVCenter | Qt::TextDontClip | Qt::TextSingleLine, words);
    }
};

QPointF placeIn(const QJsonValue &value) {
    const auto n = numbersIn(value);
    return n.size() >= 2 ? QPointF(n[0], n[1]) : QPointF();
}

void drawTable(const Paper &paper, const QJsonObject &made, const QJsonObject &part) {
    const double row = made[u"rowHeight"].toDouble(), wide = made[u"rowWidth"].toDouble(), columns[] = {0.24, 0.40, 0.36};
    const auto corner = placeIn(part[u"at"]);
    const auto line = [&](int below, const QStringList &words) {
        double left = corner.x();
        for (qsizetype i = 0; i < words.size(); ++i) {
            const double room = columns[i] * wide;
            paper.write(paper.box({left, corner.y() - below * row}, room, row), Qt::AlignLeft, words[i], TEXT);
            left += room;
        }
    };
    line(0, TurningTemplateDrawing::heading(made));
    paper.painter.setPen(paperPen(made[u"styles"].toObject(), u"cross"_s, paper.perMm, INK));
    const auto under = corner - QPointF(0, row);
    paper.painter.drawLine(paper.at(under), paper.at(under + QPointF(wide - 4, 0)));
    for (int i = 0; i < part[u"count"].toInt(); ++i)
        line(i + 1, TurningTemplateDrawing::row(made, part[u"first"].toInt() + i));
}

} // namespace

QStringList TurningTemplateDrawing::heading(const QJsonObject &made) {
    const auto unit = made[u"unit"].toString();
    return {tr("Station"), tr("From the top, %1").arg(unit), tr("Diameter, %1").arg(unit)};
}

QStringList TurningTemplateDrawing::row(const QJsonObject &made, qsizetype station) {
    const auto one = made[u"stations"].toArray()[station].toObject();
    return {QString::number(station + 1), one[u"fromTopText"][u"text"].toString(), u"Ø"_s + one[u"diameterText"][u"text"].toString()};
}

// trace: R-WOOD-014.C1, C2, C3, C4, C6
QList<PaperPage> TurningTemplateDrawing::pages(const QJsonObject &made) {
    const QSizeF size(made[u"paper"][u"width"].toDouble(), made[u"paper"][u"height"].toDouble());
    const auto all = made[u"pages"].toArray();
    QList<PaperPage> pages;
    for (qsizetype i = 0; i < all.size(); ++i) {
        const auto page = all[i].toObject();
        const auto number = tr("page %1 of %2").arg(i + 1).arg(all.size());
        pages << PaperPage{.size = size, .name = made[u"size"].toString(), .draw = [made, page, number, size](QPainter &painter, double perMm) {
            const Paper paper{painter, perMm, size.height()};
            const PaperToScreen at = [&paper](const QPointF &place) { return paper.at(place); };
            const auto styles = made[u"styles"].toObject();
            const double margin = made[u"margin"].toDouble(), wide = size.width() - 2 * margin;
            painter.setBrush(Qt::NoBrush);
            for (const auto &value : page[u"marks"].toArray()) {
                const auto mark = value.toObject();
                painter.setPen(paperPen(styles, mark[u"style"].toString(), perMm, INK));
                drawPaperLine(painter, mark, at, perMm);
            }
            const auto thin = paperPen(styles, u"station"_s, perMm, INK);
            for (const auto &value : page[u"tags"].toArray()) {
                const auto tag = value.toObject();
                const auto middle = placeIn(tag[u"at"]);
                painter.setPen(thin);
                painter.drawEllipse(paper.at(middle), ROUND * perMm, ROUND * perMm);
                paper.write(paper.box(middle + QPointF(-ROUND, ROUND), 2 * ROUND, 2 * ROUND), Qt::AlignHCenter, QString::number(tag[u"station"].toInt()), SMALL);
            }
            for (const auto &value : page[u"tapes"].toArray())
                paper.write(paper.box(placeIn(value) + QPointF(-10, 2), 20, 4), Qt::AlignHCenter, tr("tape here"), SMALL);
            for (const auto &value : page[u"rows"].toArray())
                drawTable(paper, made, value.toObject());

            const auto head = paper.box({margin, size.height() - margin}, wide, HEAD);
            paper.write(head, Qt::AlignLeft, tr("%1 · turning template 1:1").arg(made[u"name"].toString()), NAME);
            paper.write(head, Qt::AlignRight, number, NAME);

            const auto check = made[u"check"].toObject();
            const double side = check[u"side"].toDouble();
            const QPointF corner(check[u"x"].toDouble(), check[u"y"].toDouble());
            const QPointF corners[] = {corner, corner + QPointF(side, 0), corner + QPointF(side, side), corner + QPointF(0, side)};
            painter.setPen(paperPen(styles, u"check"_s, perMm, INK));
            for (int k = 0; k < 4; ++k)
                painter.drawLine(paper.at(corners[k]), paper.at(corners[(k + 1) % 4]));
            paper.write(paper.box({corner.x() + side - 45, corner.y() - 1}, 45, 4), Qt::AlignRight,
                        tr("This square is %1").arg(check[u"text"].toString()), TEXT);
        }};
    }
    return pages;
}
