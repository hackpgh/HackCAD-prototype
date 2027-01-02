#include "hole_sheet.h"

#include "board_drawing.h"
#include "interface_scale.h"

#include <QCoreApplication>
#include <QFontMetricsF>
#include <QJsonArray>
#include <QPainter>
#include <QTransform>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>

using namespace Qt::StringLiterals;
using namespace board_drawing;

namespace {

struct Words {
    Q_DECLARE_TR_FUNCTIONS(HoleSheet)
};

const QColor PLASTIC(0xf6, 0xf3, 0xea), PLASTIC_EDGE(0xa9, 0xa2, 0x8e), GROOVE(0xdd, 0xd8, 0xc8), LAMINATE(0xe6, 0xcf, 0xa3), LAMINATE_EDGE(0x9a, 0x7b, 0x45), COPPER(0xd0, 0x8a, 0x48),
    OPENING(0x4a, 0x4f, 0x55), LIT(0xff, 0xd8, 0x3d), RIM(0x25, 0x2b, 0x33), GOOD(0x1b, 0x7f, 0x3a);

/** The holes of a group that lie beside each other, up to the gap between the fives of a rail. */
bool isBeside(const QPointF &a, const QPointF &b) {
    const auto by = b - a;
    const bool isInLine = std::abs(by.x()) < 0.01 || std::abs(by.y()) < 0.01;
    return isInLine && by.manhattanLength() < 2.1 * HoleSheet::PITCH;
}

} // namespace

void HoleSheet::read(const QJsonObject &board) {
    m_board = board;
    m_size = {board[u"width"].toDouble(), board[u"height"].toDouble()};
    m_holes.clear();
    const auto holes = board[u"holes"].toArray();
    m_holes.reserve(holes.size());
    for (const auto &one : holes) {
        BoardHole hole{.name = one["hole"_L1].toString(), .row = {}, .column = 0, .at = {one["x"_L1].toDouble(), one["y"_L1].toDouble()}, .group = one["group"_L1].toInt()};
        const auto colon = hole.name.indexOf(u':');
        if (colon > 0)
            hole.board = hole.name.left(colon).toInt();
        const auto digit = std::find_if(hole.name.cbegin() + colon + 1, hole.name.cend(), [](QChar letter) { return letter.isDigit(); });
        hole.row = hole.name.left(digit - hole.name.cbegin());
        hole.column = hole.name.mid(hole.row.size()).toInt();
        m_holes << hole;
    }
}

QRectF HoleSheet::edgesOf(int board) const {
    if (boards() == 1)
        return {QPointF(-m_size.width() / 2, -m_size.height() / 2), m_size};
    const auto place = [this](int of) { return std::ranges::find(m_holes, of, &BoardHole::board)->at.y(); }; // all are alike
    const double step = place(1) - place(2), height = m_size.height() - step * (boards() - 1);
    return {-m_size.width() / 2, m_size.height() / 2 - height - step * (board - 1), m_size.width(), height};
}

const BoardHole *HoleSheet::named(const QString &name) const {
    const auto found = std::ranges::find(m_holes, name, &BoardHole::name);
    return found == m_holes.cend() ? nullptr : &*found;
}

const BoardHole *HoleSheet::nearest(const QPointF &at, double reach) const {
    const BoardHole *found = nullptr;
    double least = reach * reach;
    for (const auto &hole : m_holes)
        if (const auto by = hole.at - at; QPointF::dotProduct(by, by) <= least) {
            least = QPointF::dotProduct(by, by);
            found = &hole;
        }
    return found;
}

/** Up and down may step aside, as the holes of a rail need not lie over those of the rows. */
const BoardHole *HoleSheet::next(const BoardHole &from, int right, int up) const {
    const auto *found = &from;
    double least = std::numeric_limits<double>::max();
    for (const auto &hole : m_holes) {
        const auto by = hole.at - from.at;
        const double ahead = by.x() * right + by.y() * up, aside = std::abs(by.x() * up + by.y() * right);
        if (ahead < 0.1 || aside > (up ? 2.1 : 0.4) * PITCH || ahead + 2 * aside >= least)
            continue;
        least = ahead + 2 * aside;
        found = &hole;
    }
    return found;
}

// trace: SCR-ELEC-01.E2
void HoleSheet::draw(QPainter &painter, const QTransform &view, const QFont &font) const {
    const double scale = std::abs(view.m11());
    for (int number = 1; number <= boards(); ++number) {
        const auto board = view.mapRect(edgesOf(number));
        const auto before = number == 1 ? QString() : u"%1:"_s.arg(number);
        painter.setPen(lineOf(isBreadboard() ? PLASTIC_EDGE : LAMINATE_EDGE, scaled(1.5)));
        painter.setBrush(isBreadboard() ? PLASTIC : LAMINATE);
        painter.drawRoundedRect(board, scale, scale);
        if (const auto *inner = named(before + u"e1"_s), *outer = named(before + u"f1"_s); inner && outer && std::abs(outer->at.y() - inner->at.y()) > 2 * PITCH) {
            const double middle = view.map((inner->at + outer->at) / 2).y(), half = 0.6 * PITCH * scale;
            painter.fillRect(QRectF(board.left() + 1, middle - half, board.width() - 2, 2 * half), isBreadboard() ? GROOVE : LAMINATE.darker(107));
        }
    }
    if (!isBreadboard())
        drawCopper(painter, view);
    painter.setPen(Qt::NoPen);
    painter.setBrush(OPENING);
    const double half = std::max(0.42 * scale, 0.8);
    for (const auto &hole : m_holes) {
        const auto at = view.map(hole.at);
        if (isBreadboard())
            painter.drawRect(QRectF(at.x() - half, at.y() - half, 2 * half, 2 * half));
        else
            painter.drawEllipse(at, half, half);
    }
    drawNames(painter, view, font);
}

/** The copper of a board to solder on: a pad at every hole, and along what the board itself joins. */
void HoleSheet::drawCopper(QPainter &painter, const QTransform &view) const {
    const double scale = std::abs(view.m11());
    painter.setPen(lineOf(COPPER, 1.9 * scale));
    const auto groups = m_board.value(u"joined").toArray();
    for (const auto &group : groups) {
        const auto runs = group["runs"_L1].toArray();
        for (const auto &one : runs) {
            const auto run = one.toObject();
            const auto rail = run[u"rail"].toString(), row = run[u"row"].toString();
            const auto first = run[u"column"].toInt();
            const auto *from = named((rail.isEmpty() ? row : rail) + QString::number(first));
            const auto *to = named((rail.isEmpty() ? run[u"last_row"].toString(row) : rail) + QString::number(run[u"last_column"].toInt(first)));
            if (from && to && from != to)
                painter.drawLine(view.map(from->at), view.map(to->at));
        }
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(COPPER);
    for (const auto &hole : m_holes)
        painter.drawEllipse(view.map(hole.at), 0.95 * scale, 0.95 * scale);
}

/** Every fifth column and every row of one of the boards by name. */
void HoleSheet::drawNumbers(QPainter &painter, const QTransform &view, int board) const {
    const double pitch = PITCH * std::abs(view.m11());
    const QPointF outwards(view.m11() < 0 ? -pitch : pitch, 0);
    const auto put = [&](const QPointF &at, const QString &text) { painter.drawText(QRectF(at.x() - 30, at.y() - 12, 60, 24), Qt::AlignCenter, text); };
    double left = std::numeric_limits<double>::max(), right = -left, top = right, bottom = left; // of the rows with letters
    for (const auto &hole : m_holes)
        if (hole.board == board && !hole.isRail()) {
            left = std::min(left, hole.at.x());
            right = std::max(right, hole.at.x());
            top = std::max(top, hole.at.y());
            bottom = std::min(bottom, hole.at.y());
        }
    for (const auto &hole : m_holes) {
        if (hole.board != board || hole.isRail())
            continue;
        const auto at = view.map(hole.at);
        if (hole.at.x() == left)
            put(at - outwards, hole.printedRow());
        if (hole.at.x() == right)
            put(at + outwards, hole.printedRow());
        if (hole.column != 1 && hole.column % 5 != 0)
            continue;
        if (hole.at.y() == top)
            put(at - QPointF(0, pitch), QString::number(hole.column));
        if (hole.at.y() == bottom)
            put(at + QPointF(0, pitch), QString::number(hole.column));
    }
}

/** The holes by name, and what the rails carry (S6). Nothing that is read is mirrored on the underside. */
// trace: UXR-ELEC-004
void HoleSheet::drawNames(QPainter &painter, const QTransform &view, const QFont &font) const {
    const double pitch = PITCH * std::abs(view.m11());
    const QPointF outwards(view.m11() < 0 ? -pitch : pitch, 0); // from the last column, on the screen
    auto letters = font;
    letters.setPixelSize(std::clamp(int(pitch * 0.72), 6, std::max(6, int(scaled(11.0)))));
    painter.setFont(letters);
    painter.setPen(INK);
    const auto put = [&](const QPointF &at, const QString &text) { painter.drawText(QRectF(at.x() - 30, at.y() - 12, 60, 24), Qt::AlignCenter, text); };
    const auto rails = m_board.value(u"rails").toArray();
    const double edge = view.mapRect(QRectF(QPointF(-m_size.width() / 2, 0), m_size)).left() - scaled(4.0);
    for (int board = 1; board <= boards(); ++board) {
        drawNumbers(painter, view, board);
        if (boards() > 1)
            painter.drawText(QRectF(scaled(2.0), view.map(edgesOf(board).center()).y() - 12, edge - scaled(2.0), 24), Qt::AlignRight | Qt::AlignVCenter, Words::tr("Board %1", "one of several breadboards side by side").arg(board));
    }
    for (const auto &one : rails) {
        const auto rail = one["rail"_L1].toString();
        const auto sign = rail.endsWith(u'+') ? u"+"_s : u"−"_s;
        const auto first = std::ranges::find(m_holes, rail, &BoardHole::row);
        if (first == m_holes.cend())
            continue;
        auto last = first;
        while (std::next(last) != m_holes.cend() && std::next(last)->row == rail)
            ++last;
        put(view.map(first->at) - outwards, sign);
        put(view.map(last->at) + outwards, sign);
        const auto net = one["shown"_L1].toString();
        const auto words = net.isEmpty() ? Words::tr("%1 (no net)", "%1 is + or −, a rail of the board").arg(sign) : u"%1 %2"_s.arg(sign, net);
        const QRectF room(scaled(2.0), view.map(first->at).y() - 12, edge - scaled(2.0), 24);
        painter.drawText(room, Qt::AlignRight | Qt::AlignVCenter, QFontMetricsF(letters).elidedText(words, Qt::ElideRight, room.width()));
    }
}

// trace: R-ELEC-005.C3, SCR-ELEC-01.E5, UXR-ELEC-002.C1
void HoleSheet::light(QPainter &painter, const QTransform &view, int group, bool isNext) const {
    QList<QPointF> places;
    for (const auto &hole : m_holes)
        if (hole.group == group)
            places << hole.at;
    const double pitch = PITCH * std::abs(view.m11());
    const auto rim = isNext ? AIRWIRE : RIM, band = isNext ? QColor(Qt::white) : LIT;
    for (const bool isRim : {true, false}) {
        painter.setPen(lineOf(isRim ? rim : band, (isRim ? 0.98 : isNext ? 0.98 - 0.28 : 0.98 - 0.16) * pitch));
        for (qsizetype i = 0; i < places.size(); ++i) {
            painter.drawPoint(view.map(places[i]));
            for (qsizetype k = i + 1; k < places.size(); ++k)
                if (isBeside(places[i], places[k]))
                    painter.drawLine(view.map(places[i]), view.map(places[k]));
        }
    }
    painter.setPen(QPen(rim, std::max(1.0, 0.09 * pitch)));
    painter.setBrush(OPENING);
    const double half = 0.24 * pitch;
    for (const auto &place : places) {
        const auto at = view.map(place);
        painter.drawRect(QRectF(at.x() - half, at.y() - half, 2 * half, 2 * half));
    }
}

void drawLegMark(QPainter &painter, const QPointF &at, double radius, bool isGood) {
    const auto colour = isGood ? GOOD : WRONG;
    painter.setPen(lineOf(colour, std::max(1.4, radius / 4)));
    painter.setBrush(QColor(255, 255, 255, 215));
    painter.drawEllipse(at, radius, radius);
    const double r = radius * 0.5;
    if (isGood)
        painter.drawPolyline(QPolygonF{at + QPointF(-r, 0), at + QPointF(-r * 0.25, r * 0.75), at + QPointF(r, -r * 0.75)});
    else {
        painter.drawLine(at + QPointF(-r, -r), at + QPointF(r, r));
        painter.drawLine(at + QPointF(-r, r), at + QPointF(r, -r));
    }
}
