#include "board_ends.h"

#include "interface_scale.h"

#include <QFontMetricsF>
#include <QPainter>

#include <algorithm>
#include <numeric>

namespace {

constexpr QSize SHEET{244, 72};
constexpr double EDGE = 8, TOP = 12, THICK = 32; ///< At 100 %.
constexpr QRgb GROUND = 0xf1f3f5, LINE = 0x6b7278, WORDS = 0x212529, WOOD = 0xc8ac8b, RING = 0x8a6b4b;

} // namespace

BoardEnds::BoardEnds(QWidget *parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    whenScaled(*this, [this] {
        setMinimumWidth(scaled(SHEET.width() / 2));
        updateGeometry();
    });
}

QSize BoardEnds::sizeHint() const { return scaled(SHEET); }

void BoardEnds::show(const QList<BoardEnd> &boards) {
    m_boards = boards;
    const auto count = int(boards.size());
    setAccessibleName(count == 0   ? tr("Board ends")
                      : count == 1 ? tr("Board ends: one board")
                                   : tr("Board ends: %n boards, their rings up and down in turn", nullptr, count));
    update();
}

void BoardEnds::paintEvent(QPaintEvent * /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(GROUND));
    const double all = std::accumulate(m_boards.begin(), m_boards.end(), 0.0, [](double sum, const BoardEnd &one) { return sum + one.width; });
    if (!(all > 0))
        return;
    const double scale = scaled(1.0), thick = THICK * scale, top = TOP * scale;
    // One narrow board does not fill the picture: it would look like a wide one.
    const double room = std::min(width() - 2 * EDGE * scale, m_boards.size() == 1 ? 3 * thick : double(width()));
    double x = (width() - room) / 2;
    const QFontMetricsF words(font());
    const auto isShown = std::ranges::all_of(m_boards, [&](const auto &one) { return words.horizontalAdvance(tr("down")) + 4 < room * one.width / all; });
    for (const auto &one : m_boards) {
        const QRectF board(x, top, room * one.width / all, thick);
        x += board.width();
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(WOOD));
        painter.drawRect(board);
        painter.setBrush(Qt::NoBrush);
        painter.save();
        painter.setClipRect(board);
        painter.setPen(QPen(QColor(RING), 1.2 * scale));
        const QPointF heart(board.center().x(), one.ringsUp ? board.bottom() + 6 * scale : board.top() - 6 * scale);
        for (double radius = 14 * scale; radius < board.width() + thick; radius += 8 * scale)
            painter.drawEllipse(heart, radius, radius);
        painter.restore();
        painter.setPen(QPen(QColor(LINE), 1.4 * scale));
        painter.drawRect(board);
        if (isShown) {
            painter.setPen(QColor(WORDS));
            painter.drawText(QRectF(board.left(), board.bottom(), board.width(), height() - board.bottom()), Qt::AlignCenter, one.ringsUp ? tr("up") : tr("down"));
        }
    }
}
