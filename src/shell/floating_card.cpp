#include "floating_card.h"

#include "interface_scale.h"

#include <QAbstractButton>
#include <QEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QPen>
#include <QRect>
#include <QRectF>

#include <algorithm>

FloatingCard::FloatingCard(QWidget &view, bool needsWindow, Edge edge) : QFrame(&view), m_edge(edge) {
    if (needsWindow) { // over a picture that the graphics card draws into the view's own window
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
    }
    if (edge == Edge::Frame)
        setFrameShape(QFrame::StyledPanel);
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    setCursor(Qt::ArrowCursor);
}

bool FloatingCard::isEntered() const {
    const auto *focus = window()->focusWidget();
    return focus && isAncestorOf(focus);
}

void FloatingCard::keepClearOf(QWidget &other) {
    m_clearOf = &other;
    other.installEventFilter(this); // the corner grows with the scale, a moment after the card
}

bool FloatingCard::isAroundIt(const QObject *watched) const { return watched == parentWidget() || watched == m_clearOf; }

QPoint FloatingCard::farthestPlace(int edge) const {
    const auto *view = parentWidget();
    return {std::max(edge, view->width() - width() - edge), std::max(edge, view->height() - height() - edge)};
}

void FloatingCard::moveClearOfCorner(QPoint place, int edge) {
    if (m_clearOf && m_clearOf->isVisible()) {
        const auto busy = m_clearOf->geometry().adjusted(-edge, -edge, edge, edge);
        if (QRect(place, size()).intersects(busy)) {
            if (busy.bottom() + 1 <= farthestPlace(edge).y())
                place.setY(busy.bottom() + 1);
            else if (busy.left() - width() >= edge)
                place.setX(busy.left() - width());
        }
    }
    move(place);
}

/** A Mac leaves buttons out when Tab and the arrow keys look for the next control. */
void FloatingCard::step(int by) {
    const auto all = buttons();
    if (all.isEmpty())
        return;
    const auto i = all.indexOf(qobject_cast<QAbstractButton *>(window()->focusWidget()));
    all[i < 0 ? 0 : (i + by + all.size()) % all.size()]->setFocus(Qt::TabFocusReason);
}

bool FloatingCard::arrowKey(int key) {
    if (buttons().isEmpty())
        return false;
    step(key == Qt::Key_Down || key == Qt::Key_Right ? 1 : -1);
    return true;
}

bool FloatingCard::focusNextPrevChild(bool next) {
    if (buttons().isEmpty())
        return QFrame::focusNextPrevChild(next);
    step(next ? 1 : -1);
    return true;
}

bool FloatingCard::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        const bool isArrow = key == Qt::Key_Down || key == Qt::Key_Right || key == Qt::Key_Up || key == Qt::Key_Left;
        if (isArrow && arrowKey(key))
            return true;
    }
    return QFrame::eventFilter(watched, event);
}

void FloatingCard::paintEvent(QPaintEvent *event) {
    if (m_edge == Edge::Frame)
        return QFrame::paintEvent(event);
    QPainter painter(this);
    const int wide = scaled(2);
    painter.setPen(QPen(lineColour(), wide, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    painter.drawRect(QRectF(rect()).adjusted(wide / 2.0, wide / 2.0, -wide / 2.0, -wide / 2.0));
}
