#include "sentence_button.h"

#include "interface_scale.h"

#include <QEvent>
#include <QRect>
#include <QSizePolicy>
#include <QStyle>
#include <QStyleOptionButton>
#include <QStylePainter>

#include <algorithm>

SentenceButton::SentenceButton() {
    setAutoDefault(true); // Enter presses it
    auto policy = QSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

/** What the sentence keeps free on the right: the arrow of a menu, as the style draws it. */
int SentenceButton::arrowRoom() const { return menu() ? style()->pixelMetric(QStyle::PM_MenuButtonIndicator, nullptr, this) : 0; }

int SentenceButton::heightForWidth(int width) const {
    const QRect room(0, 0, std::max(1, width - scaled(20) - arrowRoom()), 10000);
    return std::max(fontMetrics().boundingRect(room, Qt::AlignCenter | Qt::TextWordWrap, text()).height() + scaled(10), scaled(26));
}

QSize SentenceButton::sizeHint() const { return {scaled(100), heightForWidth(std::max(width(), scaled(100)))}; }
QSize SentenceButton::minimumSizeHint() const { return {scaled(100), scaled(26)}; }

/** The layout keeps the heights that it asked for, and a button does not tell it of another font. */
void SentenceButton::changeEvent(QEvent *event) {
    QPushButton::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
        updateGeometry();
}

void SentenceButton::paintEvent(QPaintEvent *) {
    QStylePainter painter(this);
    QStyleOptionButton option;
    initStyleOption(&option);
    option.text.clear();
    painter.drawControl(QStyle::CE_PushButton, option);
    const int aside = scaled(10);
    style()->drawItemText(&painter, rect().adjusted(aside, 0, -aside - arrowRoom(), 0), Qt::AlignCenter | Qt::TextWordWrap, palette(), isEnabled(), text(),
                          QPalette::ButtonText);
}
