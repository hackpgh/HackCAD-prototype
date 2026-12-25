#include "view_pill.h"

#include "interface_scale.h"
#include "theme.h"

#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QRegion>

#include <algorithm>

ViewPill::ViewPill(QWidget &view, bool needsWindow, const Look &look) : QAbstractButton(&view), m_isWindow(needsWindow), m_look(look) {
    if (needsWindow) { // as FloatingCard
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
    }
    setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the view
    setCursor(Qt::ArrowCursor);
}

QFont ViewPill::letters() const {
    auto letters = font();
    letters.setBold(m_look.isStrong);
    return letters;
}

QSize ViewPill::sizeHint() const {
    const auto size = QFontMetrics(letters()).size(Qt::TextSingleLine, text());
    return {size.width() + scaled(24), std::max(scaled(28), size.height() + scaled(8))};
}

void ViewPill::resizeEvent(QResizeEvent *event) {
    QAbstractButton::resizeEvent(event);
    if (!m_isWindow) // the view shines through the corners
        return;
    const int round = height();
    setMask(QRegion(0, 0, round, round, QRegion::Ellipse) + QRegion(width() - round, 0, round, round, QRegion::Ellipse) +
            QRegion(round / 2, 0, width() - round, round));
}

void ViewPill::paintEvent(QPaintEvent *) {
    const auto colours = viewColours(palette());
    QPainter painter(this);
    if (m_isWindow)
        painter.fillRect(rect(), colours.background);
    painter.setRenderHint(QPainter::Antialiasing);
    const double wide = scaled(1.6);
    QPen line(colours.*m_look.line, wide);
    if (m_look.isDashed && !hasFocus() && !underMouse()) // a whole line where the keys or the pointer are
        line.setDashPattern({5 / 1.6, 3 / 1.6});
    painter.setPen(line);
    painter.setBrush(colours.background);
    const auto around = QRectF(rect()).adjusted(wide, wide, -wide, -wide);
    painter.drawRoundedRect(around, around.height() / 2, around.height() / 2);
    if (hasFocus()) {
        painter.setBrush(Qt::NoBrush);
        const auto inner = around.adjusted(wide * 1.5, wide * 1.5, -wide * 1.5, -wide * 1.5);
        painter.drawRoundedRect(inner, inner.height() / 2, inner.height() / 2);
    }
    if (m_look.isStrong)
        painter.setPen(palette().color(QPalette::WindowText));
    painter.setFont(letters());
    painter.drawText(rect(), Qt::AlignCenter | Qt::TextSingleLine, text());
}
