#include "click_label.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionFocusRect>

#include <utility>

void ClickLabel::setUse(const QString &use) {
    if (std::exchange(m_use, use) == use)
        return;
    const bool isUseful = !use.isEmpty();
    auto shown = font();
    shown.setUnderline(isUseful);
    setFont(shown);
    if (isUseful) {
        setCursor(Qt::PointingHandCursor);
    } else {
        unsetCursor();
        m_isPressed = false;
        if (hasFocus() && focusPolicy() != Qt::NoFocus)
            clearFocus();
    }
    setFocusPolicy(isUseful ? Qt::TabFocus : Qt::NoFocus);
    showTip();
}

QString ClickLabel::tip() const {
    const auto whole = ShortLabel::tip();
    return whole.isEmpty() || m_use.isEmpty() ? whole + m_use : whole + QLatin1Char('\n') + m_use;
}

void ClickLabel::paintEvent(QPaintEvent *event) {
    ShortLabel::paintEvent(event);
    if (!hasFocus() || m_use.isEmpty())
        return;
    QStyleOptionFocusRect option;
    option.initFrom(this);
    option.backgroundColor = palette().color(backgroundRole());
    QPainter painter(this);
    style()->drawPrimitive(QStyle::PE_FrameFocusRect, &option, &painter, this);
}

void ClickLabel::mousePressEvent(QMouseEvent *event) {
    m_isPressed = event->button() == Qt::LeftButton && !m_use.isEmpty();
    if (!m_isPressed)
        ShortLabel::mousePressEvent(event);
}

void ClickLabel::mouseReleaseEvent(QMouseEvent *event) {
    if (!std::exchange(m_isPressed, false))
        ShortLabel::mouseReleaseEvent(event);
    else if (rect().contains(event->position().toPoint()))
        emit used();
}

void ClickLabel::keyPressEvent(QKeyEvent *event) {
    const bool isForUse = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space;
    if (m_use.isEmpty() || !isForUse || event->modifiers() & ~Qt::KeypadModifier)
        ShortLabel::keyPressEvent(event);
    else if (!event->isAutoRepeat())
        emit used();
}

void ClickLabel::focusInEvent(QFocusEvent *event) {
    ShortLabel::focusInEvent(event);
    update();
}

void ClickLabel::focusOutEvent(QFocusEvent *event) {
    ShortLabel::focusOutEvent(event);
    update();
}
