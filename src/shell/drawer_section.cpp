#include "drawer_section.h"

#include "interface_scale.h"

#include <QPainter>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

constexpr QSize SHEET{240, 150};
constexpr QRgb GROUND = 0xf1f3f5, LINE = 0x6b7278, WORDS = 0x212529, WOOD = 0xd8cdb8, BOX = 0xf3ead6, SLIDE = 0xb8c0c7, FRONT = 0x8db9ec, SIZE = 0x1864ab;

} // namespace

DrawerSection::DrawerSection(QWidget *parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    whenScaled(*this, [this] {
        setMinimumWidth(scaled(SHEET.width() * 3 / 4));
        updateGeometry();
    });
}

QSize DrawerSection::sizeHint() const { return scaled(SHEET); }

void DrawerSection::show(bool overlay, const QString &gap, const QString &reach) {
    m_overlay = overlay;
    m_gap = gap;
    m_reach = reach;
    setAccessibleName(tr("Section of a drawer in its cabinet: %1, %2").arg(gap, reach));
    update();
}

void DrawerSection::paintEvent(QPaintEvent * /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(GROUND));
    const double scale = std::min(width() / double(SHEET.width()), height() / double(SHEET.height()));
    painter.translate((width() - SHEET.width() * scale) / 2, (height() - SHEET.height() * scale) / 2);
    const auto box = [&](QRgb fill, double x, double y, double w, double h) {
        painter.setPen(QPen(QColor(LINE), 1));
        painter.setBrush(QColor(fill));
        painter.drawRect(QRectF(x * scale, y * scale, w * scale, h * scale));
    };
    // An inset front takes the room at the front edge, so that the box starts behind it.
    const double boxEnd = m_overlay ? 104 : 90;
    for (const double x : {14.0, 212.0})
        box(WOOD, x, 28, 14, 78);
    for (const double x : {28.0, 200.0})
        box(SLIDE, x, 38, 12, boxEnd - 44);
    for (const double x : {40.0, 192.0})
        box(BOX, x, 32, 8, boxEnd - 32);
    box(BOX, 48, 32, 144, 8);
    box(BOX, 48, boxEnd - 8, 144, 8);
    if (m_overlay)
        box(FRONT, 21, 107, 198, 14);
    else
        box(FRONT, 32, 92, 176, 14);

    painter.setPen(QPen(QColor(SIZE), 1.4));
    const auto dimension = [&](double from, double to, double y, double reach) {
        for (const double x : {from, to})
            painter.drawLine(QPointF(x * scale, (y - 3) * scale), QPointF(x * scale, reach * scale));
        painter.drawLine(QPointF(from * scale, y * scale), QPointF(to * scale, y * scale));
    };
    dimension(28, 40, 21, 36);
    if (m_overlay)
        dimension(21, 28, 127, 108);
    else
        dimension(28, 32, 112, 98);

    // The words stay as large as those of the panel, whatever the picture is scaled to.
    const auto write = [&](const QString &words, const QRectF &where, int how, QRgb colour) {
        painter.setPen(QColor(colour));
        const QRectF room(where.x() * scale, where.y() * scale, where.width() * scale, where.height() * scale);
        painter.drawText(room, how | Qt::TextDontClip | Qt::TextSingleLine, words);
    };
    write(m_gap, {14, 0, 212, 17}, Qt::AlignLeft | Qt::AlignVCenter, SIZE);
    write(m_reach, {14, 131, 212, 17}, Qt::AlignLeft | Qt::AlignVCenter, SIZE);
    write(tr("Drawer box"), {48, 42, 144, boxEnd - 52}, Qt::AlignCenter, WORDS);
}
