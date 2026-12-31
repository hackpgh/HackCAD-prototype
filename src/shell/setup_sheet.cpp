#include "setup_sheet.h"

#include "sheet_dimensions.h"
#include "sheet_drawing.h"
#include "sheet_layout_drawing.h"
#include "turn_picture.h"

#include <QFontMetricsF>
#include <QImage>
#include <QJsonArray>
#include <QPainter>
#include <QPen>
#include <QRectF>
#include <QSet>

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** Of a page, in mm. */
constexpr double MARGIN = 14, TITLE = 5, BANNER = 7, TEXT = 3.6, SMALL = 3, GAP = 5, PLAN = 85, STILLS = 48;

/** A piece of a page: it draws itself `width` mm wide at the origin. */
struct Piece {
    double height = 0; ///< In mm.
    std::function<void(QPainter &painter, double perMm)> draw;
};

void setFont(QPainter &painter, double size, bool isBold, double perMm) {
    setPaperFont(painter, size, perMm);
    auto font = painter.font();
    font.setBold(isBold);
    painter.setFont(font);
}

/** Words in as many lines as they need. */
Piece wordsPiece(const QString &words, double width, double size = TEXT, bool isBold = false) {
    constexpr double FINE = 20; // dots to the mm for measuring
    QImage paper(1, 1, QImage::Format_ARGB32);
    QPainter painter(&paper);
    setFont(painter, size, isBold, FINE);
    const auto needed = QFontMetricsF(painter.font(), &paper).boundingRect(QRectF(0, 0, width * FINE * 0.98, 1e6), int(Qt::TextWordWrap), words); // a little less, as fonts are not exactly to scale
    const double height = needed.height() / FINE + 1.2;
    return {.height = height, .draw = [=](QPainter &on, double perMm) {
                setFont(on, size, isBold, perMm);
                on.setPen(sheet_colours::INK);
                on.drawText(QRectF(0, 0, width * perMm, (height + 1) * perMm), int(Qt::TextWordWrap), words);
            }};
}

/** The blank as the machine sees it from above: X to the right, Y to the back, 0, 0 at the zero. */
QRectF blankFrom(const BlankPlace &place) {
    const auto low = place.low - place.origin, high = place.high - place.origin;
    const double x1 = dot(place.x, low), x2 = dot(place.x, high), y1 = dot(place.y, low), y2 = dot(place.y, high);
    return {QPointF(std::min(x1, x2), std::min(y1, y2)), QPointF(std::max(x1, x2), std::max(y1, y2))};
}

// trace: SCR-CAM-04.E2
void drawPlan(QPainter &painter, const QRectF &where, const CamSetup &setup, double perMm) {
    const auto blank = blankFrom(*setup.place);
    setFont(painter, SMALL, false, perMm);
    const QFontMetricsF metrics(painter.font(), painter.device());
    const double line = metrics.height();
    const auto room = where.adjusted(line * 1.5, line * 1.5, -line * 1.5, -line * 1.5);
    const double scale = std::min(room.width() / blank.width(), room.height() / blank.height());
    const auto at = [&](double x, double y) { return QPointF(room.center().x() + (x - blank.center().x()) * scale, room.center().y() - (y - blank.center().y()) * scale); };
    const QRectF drawn(at(blank.left(), blank.bottom()), at(blank.right(), blank.top()));
    painter.setPen(QPen(sheet_colours::INK, 0.4 * perMm));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(drawn);
    painter.drawText(QRectF(where.left(), drawn.bottom() + 0.1 * line, where.width(), line), Qt::AlignCenter, SetupSheet::tr("Front of the machine"));
    painter.drawText(QRectF(where.left(), drawn.top() - 1.2 * line, where.width(), line), Qt::AlignCenter, SetupSheet::tr("Back"));
    const auto beside = [&](double x, const QString &words, double turn) {
        painter.save();
        painter.translate(x, drawn.center().y());
        painter.rotate(turn);
        painter.drawText(QRectF(-where.height() / 2, -line / 2, where.height(), line), Qt::AlignCenter, words);
        painter.restore();
    };
    beside(drawn.left() - 0.7 * line, SetupSheet::tr("Left"), -90);
    beside(drawn.right() + 0.7 * line, SetupSheet::tr("Right"), 90);
    for (const auto &pin : setup.turn["pins"_L1].toArray()) { // counted from this zero
        const double radius = std::max(pin["diameter"_L1].toDouble() / 2 * scale, 0.8 * perMm);
        painter.setBrush(sheet_colours::INK);
        painter.drawEllipse(at(pin["x"_L1].toDouble(), pin["y"_L1].toDouble()), radius, radius);
    }
    painter.setBrush(Qt::NoBrush);
    const auto zero = at(0, 0);
    const double arm = 3 * perMm;
    painter.setPen(QPen(sheet_colours::INK, 0.7 * perMm));
    painter.drawEllipse(zero, arm * 0.6, arm * 0.6);
    painter.drawLine(zero - QPointF(arm, 0), zero + QPointF(arm, 0));
    painter.drawLine(zero - QPointF(0, arm), zero + QPointF(0, arm));
    const bool isRight = zero.x() > drawn.center().x() + 1, isTop = zero.y() < drawn.center().y() - 1; // the word stands inside the blank
    setFont(painter, SMALL, true, perMm);
    painter.drawText(QRectF(isRight ? zero.x() - arm - 100 * perMm : zero.x() + arm * 0.7, isTop ? zero.y() + arm * 0.5 : zero.y() - arm * 0.5 - line, 100 * perMm, line),
                     int(isRight ? Qt::AlignRight : Qt::AlignLeft) | int(Qt::AlignVCenter), SetupSheet::tr("Zero"));
}

/** Pieces beside each other. */
Piece sideBySide(const Piece &left, const Piece &right, double from) {
    return {.height = std::max(left.height, right.height), .draw = [=](QPainter &painter, double perMm) {
                left.draw(painter, perMm);
                painter.translate(from * perMm, 0);
                right.draw(painter, perMm);
            }};
}

/** Pieces below each other. */
Piece column(const QList<Piece> &pieces) {
    double height = 0;
    for (const auto &piece : pieces)
        height += piece.height;
    return {.height = height, .draw = [pieces](QPainter &painter, double perMm) {
                for (const auto &piece : pieces) {
                    painter.save();
                    piece.draw(painter, perMm);
                    painter.restore();
                    painter.translate(0, piece.height * perMm);
                }
            }};
}

// trace: SCR-CAM-04.E4, R-CAM-018.C5
QList<Piece> turnPieces(const CamSetup &setup, double width) {
    const auto picture = TurnPicture::from(setup.turn);
    if (!picture || !picture->isTurned())
        return {};
    QList<Piece> pieces{wordsPiece(SetupSheet::tr("How to turn the blank"), width, TEXT, true),
                        {.height = STILLS, .draw = [picture = *picture, width](QPainter &painter, double perMm) {
                             setFont(painter, SMALL, false, perMm);
                             painter.setPen(sheet_colours::INK);
                             const std::array names{SetupSheet::tr("1 Before"), SetupSheet::tr("2 Halfway"), SetupSheet::tr("3 After")};
                             for (int i = 0; i < 3; ++i) {
                                 const QRectF place(i * width / 3 * perMm, 0, (width / 3 - 3) * perMm, STILLS * perMm);
                                 painter.drawText(place, Qt::AlignTop | Qt::AlignLeft, names[std::size_t(i)]);
                                 drawTurn(painter, place.adjusted(0, 5 * perMm, 0, 0), picture, i * 90);
                             }
                         }},
                        wordsPiece(picture->sentence, width, TEXT + 0.6, true)};
    const auto check = setup.turn["check"_L1].toString(), problem = setup.turn["problem"_L1].toString();
    if (!check.isEmpty())
        pieces << wordsPiece(check, width);
    if (!problem.isEmpty() && problem != check)
        pieces << wordsPiece(problem, width, TEXT, true);
    pieces << Piece{.height = GAP, .draw = [](QPainter &, double) {}};
    return pieces;
}

// trace: SCR-CAM-04.E5
QList<Piece> bitPieces(const CamJob &job, const CamSetup &setup, double width) {
    QSet<QString> used;
    for (const auto &operation : setup.operations)
        if (operation.state != OperationState::Off)
            used << operation.tool;
    QList<Piece> pieces;
    for (const auto &tool : job.tools)
        if (used.contains(tool.id))
            pieces << wordsPiece(tool.drawer.isEmpty() ? SetupSheet::tr("T%1  %2").arg(tool.number).arg(tool.name) : SetupSheet::tr("T%1  %2, drawer %3").arg(tool.number).arg(tool.name, tool.drawer),
                                 width);
    if (!pieces.isEmpty())
        pieces.prepend(wordsPiece(SetupSheet::tr("Bits"), width, TEXT, true));
    return pieces;
}

} // namespace

// trace: SCR-CAM-04.E3, R-CAM-018.C5
QStringList SetupSheet::steps(const CamJob &job, qsizetype setup) {
    const auto &shown = job.setups[setup];
    const auto sentence = shown.turn["sentence"_L1].toString();
    const auto pins = shown.turn["pins"_L1].toArray().size();
    QStringList steps;
    if (setup > 0) {
        if (pins > 0)
            steps << tr("Take the blank off the board and put the pins into their holes in the board. %1").arg(shown.turn["pinLength"_L1].toString()).trimmed();
        steps << (pins == 2 ? tr("%1 Put it on the two pins.").arg(sentence) : sentence);
        steps << tr("Fix the blank to the board. Keep clamps and screws away from what is cut.");
    } else {
        steps << tr("Fix the blank to the board. Keep clamps and screws away from what is cut and from the pin holes.");
        if (shown.turn["kind"_L1].toString() != "stays"_L1 && !sentence.isEmpty())
            steps.prepend(sentence);
    }
    steps << tr("Touch off the bit at the zero that the picture shows.");
    for (const auto &operation : shown.operations)
        if (operation.state != OperationState::Off)
            steps << (operation.tool.isEmpty() ? tr("%1: no bit is chosen yet").arg(operation.name)
                                               : tr("%1 with T%2, %3").arg(operation.name, QString::number(operation.toolNumber), operation.toolName));
    return steps;
}

QList<PaperPage> SetupSheet::pages(const CamJob &job, const QString &project, const QString &date, bool onLetter) {
    const auto size = SheetLayoutDrawing::paperSize(onLetter).transposed();
    const double width = size.width() - 2 * MARGIN, room = size.height() - 2 * MARGIN;
    QList<QList<Piece>> sheets;
    for (qsizetype i = 0; i < job.setups.size(); ++i) {
        const auto &setup = job.setups[i];
        QList<Piece> pieces{wordsPiece(project == job.name ? tr("Setup sheet · %1 · %2").arg(job.name, setup.name) : tr("Setup sheet · %1 · %2 · %3").arg(project, job.name, setup.name), width, TITLE, true),
                            wordsPiece(tr("%1 · %2 · Member: ____________________").arg(job.machineName, date), width),
                            wordsPiece(tr("NOT READY TO RUN"), width, BANNER, true),
                            wordsPiece(tr("There are no files for the machine yet. This sheet shows how the blank lies, how it is turned and where the pins are."), width)};
        if (!job.noPost.isEmpty())
            pieces << wordsPiece(job.noPost, width, TEXT, true);
        pieces << Piece{.height = GAP, .draw = [](QPainter &, double) {}};
        const double half = width / 2;
        QList<Piece> list{wordsPiece(tr("Steps"), half, TEXT, true)};
        QList<Piece> more; // below the picture, over the whole width
        const auto words = steps(job, i);
        double height = list.first().height;
        for (qsizetype step = 0; step < words.size(); ++step) {
            const auto text = tr("%1. %2").arg(step + 1).arg(words[step]);
            const auto piece = wordsPiece(text, setup.place ? half : width);
            if (setup.place && more.isEmpty() && height + piece.height <= PLAN) {
                list << piece;
                height += piece.height;
            } else
                more << wordsPiece(text, width);
        }
        if (setup.place)
            pieces << sideBySide({.height = PLAN, .draw = [setup, half](QPainter &painter, double perMm) { drawPlan(painter, QRectF(0, 0, (half - GAP) * perMm, PLAN * perMm), setup, perMm); }},
                                 column(list), half);
        else
            pieces << list;
        pieces << more << Piece{.height = GAP, .draw = [](QPainter &, double) {}} << turnPieces(setup, width) << bitPieces(job, setup, width);
        double used = room; // a setup begins a page
        for (const auto &piece : pieces) {
            if (used + piece.height > room) {
                sheets << QList<Piece>();
                used = 0;
            }
            sheets.last() << piece;
            used += piece.height;
        }
    }
    QList<PaperPage> pages;
    for (const auto &sheet : sheets)
        pages << PaperPage{.size = size, .name = SheetLayoutDrawing::paperName(onLetter), .draw = [all = column(sheet)](QPainter &painter, double perMm) {
                               painter.save();
                               painter.translate(MARGIN * perMm, MARGIN * perMm);
                               all.draw(painter, perMm);
                               painter.restore();
                           }};
    return pages;
}
