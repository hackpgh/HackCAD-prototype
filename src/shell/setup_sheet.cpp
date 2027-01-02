#include "setup_sheet.h"

#include "sheet_dimensions.h"
#include "sheet_drawing.h"
#include "sheet_layout_drawing.h"
#include "turn_picture.h"

#include <QFontMetricsF>
#include <QImage>
#include <QJsonArray>
#include <QLocale>
#include <QMap>
#include <QPainter>
#include <QPen>
#include <QRectF>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** Of a page, in mm. No words are smaller than 9 pt, which is 3.175 mm (R-CAM-028 C7). */
constexpr double MARGIN = 11, TITLE = 4.6, BANNER = 6.5, TEXT = 3.2, GAP = 2.5;

/** How large the pictures are, in mm. */
struct Pictures {
    double plan, stills; ///< The height of the blank from above, and of the pictures of the turn.
};
constexpr std::array SIZES{Pictures{.plan = 75, .stills = 44}, Pictures{.plan = 56, .stills = 36}, Pictures{.plan = 44, .stills = 28}, Pictures{.plan = 34, .stills = 22}};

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
    const double height = needed.height() / FINE + 0.7;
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
    setFont(painter, TEXT, false, perMm);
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
    setFont(painter, TEXT, true, perMm);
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

Piece gap() {
    return {.height = GAP, .draw = [](QPainter &, double) {}};
}

/** Words in columns, each as wide as `widths` says. */
Piece rowPiece(const QStringList &cells, const QList<double> &widths, bool isBold = false) {
    QList<Piece> pieces;
    double height = 0;
    for (qsizetype i = 0; i < cells.size(); ++i) {
        pieces << wordsPiece(cells[i], widths[i] - 1.5, TEXT, isBold);
        height = std::max(height, pieces.last().height);
    }
    return {.height = height, .draw = [pieces, widths](QPainter &painter, double perMm) {
                for (qsizetype i = 0; i < pieces.size(); ++i) {
                    pieces[i].draw(painter, perMm);
                    painter.translate(widths[i] * perMm, 0);
                }
            }};
}

// trace: SCR-CAM-04.E4, R-CAM-018.C5
QList<Piece> turnPieces(const CamSetup &setup, double width, double stills) {
    const auto picture = TurnPicture::from(setup.turn);
    if (!picture || !picture->isTurned())
        return {};
    QList<Piece> pieces{{.height = stills, .draw = [picture = *picture, width, stills](QPainter &painter, double perMm) {
                             setFont(painter, TEXT, false, perMm);
                             painter.setPen(sheet_colours::INK);
                             const std::array names{SetupSheet::tr("1 Before"), SetupSheet::tr("2 Halfway"), SetupSheet::tr("3 After")};
                             for (int i = 0; i < 3; ++i) {
                                 const QRectF place(i * width / 3 * perMm, 0, (width / 3 - 3) * perMm, stills * perMm);
                                 painter.drawText(place, Qt::AlignTop | Qt::AlignLeft, names[std::size_t(i)]);
                                 drawTurn(painter, place.adjusted(0, 4 * perMm, 0, 0), picture, i * 90);
                             }
                         }},
                        wordsPiece(picture->sentence, width, TEXT + 0.4, true)};
    const auto check = setup.turn["check"_L1].toString(), problem = setup.turn["problem"_L1].toString();
    if (!check.isEmpty())
        pieces << wordsPiece(check, width);
    if (!problem.isEmpty() && problem != check)
        pieces << wordsPiece(problem, width, TEXT, true);
    pieces << gap();
    return pieces;
}

/** Each bit once, by its number. Before the core has said what the files need, only what the job itself has. */
// trace: SCR-CAM-04.E5, R-CAM-028.C1
QList<Piece> bitPieces(const CamJob &job, const PostReport &report, double width) {
    QMap<int, QStringList> rows;
    for (const auto &file : report.files)
        for (const auto &bit : file.bits)
            rows.insert(bit.number, {SetupSheet::tr("T%1").arg(bit.number), bit.name, bit.drawer, SetupSheet::tr("%1 rpm").arg(QLocale().toString(bit.speed, 'f', 0)), bit.out});
    if (rows.isEmpty())
        for (const auto &tool : job.tools)
            rows.insert(tool.number, {SetupSheet::tr("T%1").arg(tool.number), tool.name, tool.drawer, QString(), QString()});
    if (rows.isEmpty())
        return {};
    const QList<double> widths{0.09 * width, 0.4 * width, 0.14 * width, 0.19 * width, 0.18 * width};
    QList<Piece> pieces{rowPiece({SetupSheet::tr("Bit"), SetupSheet::tr("Name"), SetupSheet::tr("Drawer"), SetupSheet::tr("Speed"), SetupSheet::tr("Sticks out")}, widths, true)};
    for (const auto &row : std::as_const(rows))
        pieces << rowPiece(row, widths);
    return pieces;
}

// trace: SCR-CAM-04.E6
Piece checkPiece(const QString &title, const QStringList &lines, double width) {
    constexpr double EDGE = 2;
    QList<Piece> pieces{wordsPiece(title, width - 2 * EDGE, TEXT, true)};
    for (const auto &line : lines)
        pieces << rowPiece({u"☐"_s, line}, {6, width - 2 * EDGE - 6});
    const auto all = column(pieces);
    return {.height = all.height + 2 * EDGE, .draw = [all, width](QPainter &painter, double perMm) {
                painter.setPen(QPen(sheet_colours::INK, 0.5 * perMm));
                painter.setBrush(Qt::NoBrush);
                painter.drawRect(QRectF(0, 0, width * perMm, (all.height + 2 * EDGE) * perMm));
                painter.translate(EDGE * perMm, EDGE * perMm);
                all.draw(painter, perMm);
            }};
}

QString nameOf(const SetupSheet::Run &run, qsizetype file) { return file < run.saved.size() ? run.saved[file] : run.report.files[file].name; }

/** What to do with the bits of one file: `file` is its place in the list, -1 while there are no files. */
struct FileBits {
    qsizetype file = -1;
    QList<PostBit> bits;
};

/** The files of a setup with their bits; before there are files, the bits as the operations follow each other. */
QList<FileBits> filesOf(const CamSetup &setup, const PostReport &report) {
    QList<FileBits> files;
    for (qsizetype i = 0; i < report.files.size(); ++i)
        if (report.files[i].setup == setup.id)
            files << FileBits{.file = i, .bits = report.files[i].bits};
    if (!files.isEmpty())
        return files;
    FileBits all;
    for (const auto &operation : setup.operations)
        if (operation.state != OperationState::Off && !operation.tool.isEmpty() && (all.bits.isEmpty() || all.bits.last().number != operation.toolNumber))
            all.bits << PostBit{.number = operation.toolNumber, .name = operation.toolName, .drawer = {}, .out = {}};
    return {all};
}

/** Where Z is set, in words. */
QString heightOf(const CamSetup &setup) {
    if (!setup.place)
        return SetupSheet::tr("at the zero");
    const auto up = cross(setup.place->x, setup.place->y);
    const double one = dot(up, setup.place->low - setup.place->origin), other = dot(up, setup.place->high - setup.place->origin);
    constexpr double SAME = 0.01;
    return std::abs(std::max(one, other)) < SAME   ? SetupSheet::tr("on the top of the blank")
           : std::abs(std::min(one, other)) < SAME ? SetupSheet::tr("on the board under the blank")
                                                   : SetupSheet::tr("at the height of the zero point");
}

/** What the sheet is of, and whether it can be run. */
// trace: SCR-CAM-04.E1, SCR-CAM-04.S2, R-CAM-028.C1, R-CAM-028.C5
QList<Piece> headPieces(const CamJob &job, const SetupSheet::Run &run, double width) {
    const auto &report = run.report;
    QList<Piece> pieces{wordsPiece(run.project == job.name ? SetupSheet::tr("Setup sheet · %1").arg(job.name) : SetupSheet::tr("Setup sheet · %1 · %2").arg(run.project, job.name), width, TITLE, true),
                        wordsPiece(SetupSheet::tr("%1 · %2 · Blank %3 · Member: ____________________").arg(job.machineName, run.date, job.size), width)};
    if (!run.isReady()) {
        pieces << wordsPiece(SetupSheet::tr("NOT READY TO RUN"), width, BANNER, true)
               << wordsPiece(SetupSheet::tr("There are no files for the machine yet. This sheet shows how the blank lies, how it is turned and where the pins are."), width);
        for (const auto &reason : report.reasons)
            pieces << wordsPiece(reason.text, width, TEXT, true);
        return pieces << gap();
    }
    if (report.isDryRun)
        pieces << wordsPiece(SetupSheet::tr("DRY RUN"), width, BANNER, true) << wordsPiece(SetupSheet::tr("These files run in air above the blank, with the spindle off. They cut nothing."), width);
    if (!report.untested.isEmpty())
        pieces << wordsPiece(report.untested, width, TEXT, true);
    QList<Piece> sides[2]; // two columns, as there may be a file for each bit
    const double half = width / 2;
    for (qsizetype i = 0; i < report.files.size(); ++i) {
        const auto words = SetupSheet::tr("%1. %2 · %3").arg(QString::number(i + 1), nameOf(run, i), report.files[i].time);
        sides[report.files.size() > 2 && i >= (report.files.size() + 1) / 2] << wordsPiece(words, report.files.size() > 2 ? half - GAP : width);
    }
    pieces << wordsPiece(run.saved.isEmpty() ? SetupSheet::tr("Files, not saved yet: post them before you go to the machine") : SetupSheet::tr("Files, in this order"), width, TEXT, true)
           << sideBySide(column(sides[0]), column(sides[1]), half) << gap();
    return pieces;
}

/** A setup: its zero in a picture with the steps beside it, and the turn. */
QList<Piece> setupPieces(const CamJob &job, qsizetype index, const SetupSheet::Run &run, double width, const Pictures &pictures) {
    const auto &setup = job.setups[index];
    const double left = setup.place ? pictures.plan * 1.05 : 0, right = width - left;
    QList<Piece> list, more; // more is below the picture, over the whole width
    const auto words = SetupSheet::steps(job, index, run);
    double height = 0;
    for (qsizetype step = 0; step < words.size(); ++step) {
        const auto text = SetupSheet::tr("%1. %2").arg(step + 1).arg(words[step]);
        const auto piece = wordsPiece(text, right);
        if (setup.place && more.isEmpty() && height + piece.height <= pictures.plan) {
            list << piece;
            height += piece.height;
        } else
            more << wordsPiece(text, width);
    }
    QList<Piece> pieces{wordsPiece(SetupSheet::tr("Setup %1").arg(setup.name), width, TEXT + 0.6, true)};
    pieces << turnPieces(setup, width, pictures.stills);
    if (setup.place)
        pieces << sideBySide({.height = pictures.plan, .draw = [setup, left, plan = pictures.plan](QPainter &painter, double perMm) { drawPlan(painter, QRectF(0, 0, (left - GAP) * perMm, plan * perMm), setup, perMm); }},
                             column(list), left);
    pieces << more;
    if (const auto space = SetupSheet::freeSpace(run.report, setup.id); !space.isEmpty())
        pieces << wordsPiece(space, width);
    return pieces << gap();
}

/** The pieces on pages, as many as they need. */
QList<QList<Piece>> flow(const QList<Piece> &pieces, double room) {
    QList<QList<Piece>> sheets{{}};
    double used = 0;
    for (const auto &piece : pieces) {
        if (used + piece.height > room && !sheets.last().isEmpty()) {
            sheets << QList<Piece>();
            used = 0;
        }
        sheets.last() << piece;
        used += piece.height;
    }
    return sheets;
}

} // namespace

// trace: R-CAM-028.C2, SCR-CAM-04.E2
QString SetupSheet::freeSpace(const PostReport &report, const QString &setup) {
    const auto found = std::ranges::find(report.room, setup, &PostRoom::setup);
    if (found == report.room.end())
        return {};
    return tr("Free space needed from the zero: %1 to the right (+X), %2 to the left (-X), %3 to the back (+Y), %4 to the front (-Y), %5 up (+Z), %6 down (-Z).")
        .arg(found->right, found->left, found->back, found->front, found->up, found->down);
}

// trace: R-CAM-028.C3, SCR-CAM-04.E6
QStringList SetupSheet::checks(const PostReport &report) {
    QStringList lines{tr("Eye and ear protection on"), tr("Clamps and screws clear of the path"), tr("Emergency stop within reach, and somebody at it for the whole run"), tr("Another person present for a first run")};
    if (report.isDryRun)
        lines << tr("Spindle switched off, and left off for the whole dry run");
    else if (report.isByHand)
        lines << tr("Switch the spindle on by hand only when the file stops and asks for it, and off again before you reach in");
    return lines << tr("HackCAD cannot see where the blank lies on the machine, or the clamps: look before you start");
}

// trace: R-CAM-028.C9, SCR-CAM-04.E6
QStringList SetupSheet::boardChecks(const CamJob &job) {
    const bool isBoard = std::ranges::any_of(job.setups, [](const CamSetup &setup) {
        return std::ranges::any_of(setup.operations, [](const CamOperation &one) { return one.type == "isolation"_L1 && one.state != OperationState::Off; });
    });
    if (!isBoard)
        return {};
    return {tr("The blank lies flat, and its thickness is measured if Z is not zeroed on the copper"), tr("Glass dust: extraction on and a fitting dust mask; do not blow or sweep it off"),
            tr("Afterwards: test with a meter that no nets touch before you put power on the board")};
}

// trace: SCR-CAM-04.E3, R-CAM-018.C5, R-CAM-028.C4
QStringList SetupSheet::steps(const CamJob &job, qsizetype setup, const Run &run) {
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
    // trace: R-CAM-037.C21
    const bool hasHeights = !shown.heightZero.isEmpty();
    if (hasHeights)
        steps << tr("The isolation follows measured heights. %1").arg(shown.heightZero);
    const auto height = hasHeights ? heightOf(shown) + u' ' + tr("at the spot where it was set for measuring") : heightOf(shown);
    const auto &report = run.report;
    auto next = shown.operations.begin();
    bool isFirst = true;
    for (const auto &file : filesOf(shown, report))
        for (qsizetype i = 0; i < file.bits.size(); ++i) {
            const auto &bit = file.bits[i];
            const auto fit = bit.drawer.isEmpty() ? tr("fit T%1, %2").arg(bit.number).arg(bit.name) : tr("fit T%1, %2, from drawer %3").arg(QString::number(bit.number), bit.name, bit.drawer);
            const auto touch = isFirst           ? tr("touch off X and Y at the zero in the picture, then touch off Z %1").arg(height)
                               : report.measures ? tr("the machine measures each bit")
                                                 : tr("touch off Z %1 again, and leave X and Y").arg(height);
            QStringList cuts;
            while (next != shown.operations.end() && (next->state == OperationState::Off || next->toolNumber != bit.number))
                ++next;
            for (; next != shown.operations.end() && (next->state == OperationState::Off || next->toolNumber == bit.number); ++next)
                if (next->state != OperationState::Off)
                    cuts << next->name;
            auto text = i == 0 ? tr("With the spindle off, %1; %2.").arg(fit, touch) : tr("When the file stops for the bit: with the spindle off, %1; %2. Then go on.").arg(fit, touch);
            if (isFirst && report.measures)
                text += u' ' + tr("After that the machine measures each bit.");
            if (i == 0 && file.file >= 0)
                text += u' ' + tr("Run %1.").arg(nameOf(run, file.file));
            if (!cuts.isEmpty())
                text += u' ' + tr("It runs: %1.").arg(cuts.join(u", "_s));
            steps << text;
            isFirst = false;
        }
    for (const auto &operation : shown.operations)
        if (operation.state != OperationState::Off && operation.tool.isEmpty())
            steps << tr("%1: no bit is chosen yet").arg(operation.name);
    return steps;
}

// trace: R-CAM-028.C7, R-CAM-028.C8, SCR-CAM-04.S1
QList<PaperPage> SetupSheet::pages(const CamJob &job, const Run &run, bool onLetter) {
    const auto size = SheetLayoutDrawing::paperSize(onLetter).transposed();
    const double width = size.width() - 2 * MARGIN, number = TEXT + 2, room = size.height() - 2 * MARGIN;
    const auto made = [&](const Pictures &pictures) {
        auto pieces = headPieces(job, run, width);
        for (qsizetype i = 0; i < job.setups.size(); ++i)
            pieces << setupPieces(job, i, run, width, pictures);
        const double bits = width * 0.6;
        pieces << sideBySide(column(bitPieces(job, run.report, bits - GAP)), checkPiece(tr("Safety check"), checks(run.report), width - bits), bits);
        if (const auto lines = boardChecks(job); !lines.isEmpty())
            pieces << gap() << checkPiece(tr("For a circuit board"), lines, width);
        return pieces;
    };
    QList<QList<Piece>> sheets;
    for (const auto &pictures : SIZES)
        if (sheets = flow(made(pictures), room); sheets.size() == 1)
            break;
    if (sheets.size() > 1)
        sheets = flow(made(SIZES.front()), room - number);
    QList<PaperPage> pages;
    for (qsizetype i = 0; i < sheets.size(); ++i) {
        const auto below = sheets.size() > 1 ? tr("Page %1 of %2 · %3").arg(QString::number(i + 1), QString::number(sheets.size()), job.name) : QString();
        pages << PaperPage{.size = size, .name = SheetLayoutDrawing::paperName(onLetter), .draw = [all = column(sheets[i]), below, width, room, number](QPainter &painter, double perMm) {
                               painter.save();
                               painter.translate(MARGIN * perMm, MARGIN * perMm);
                               painter.save();
                               all.draw(painter, perMm);
                               painter.restore();
                               if (!below.isEmpty()) {
                                   setFont(painter, TEXT, false, perMm);
                                   painter.setPen(sheet_colours::INK);
                                   painter.drawText(QRectF(0, (room - number) * perMm, width * perMm, number * perMm), Qt::AlignRight | Qt::AlignBottom, below);
                               }
                               painter.restore();
                           }};
    }
    return pages;
}
