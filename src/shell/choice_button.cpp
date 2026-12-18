#include "choice_button.h"

#include "interface_scale.h"

#include <QPainter>
#include <QStyleOptionButton>
#include <QStylePainter>

ChoiceButton::ChoiceButton(const QString &text, QWidget *parent) : CompactButton(text, parent) { setCheckable(true); }

void ChoiceButton::setShortText(const QString &words, const QString &tip) {
    m_short = words;
    setAccessibleName(text()); // in both forms
    setTip(tip);
    updateGeometry();
}

QSize ChoiceButton::sizeWith(const QString &words) const {
    QStyleOptionButton option;
    initStyleOption(&option);
    option.text = words;
    const auto letters = fontMetrics().size(Qt::TextShowMnemonic, words);
    option.rect.setSize(letters);
    return style()->sizeFromContents(QStyle::CT_PushButton, &option, letters, this);
}

QSize ChoiceButton::sizeHint() const { return isCompact() ? sizeWith(m_short) : QPushButton::sizeHint(); }

QSize ChoiceButton::minimumSizeHint() const { return m_short.isEmpty() ? QPushButton::minimumSizeHint() : sizeHint(); }

void ChoiceButton::paintEvent(QPaintEvent *event) {
    if (isCompact()) {
        QStylePainter painter(this);
        QStyleOptionButton option;
        initStyleOption(&option);
        option.text = m_short;
        painter.drawControl(QStyle::CE_PushButton, option);
    } else {
        QPushButton::paintEvent(event);
    }
    if (isChecked())
        QPainter(this).fillRect(QRect(0, height() - scaled(3), width(), scaled(3)), palette().color(QPalette::Highlight));
}
