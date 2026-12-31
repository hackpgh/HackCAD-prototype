#include "choice_button.h"

#include "interface_scale.h"

#include <QPainter>
#include <QStyleOptionButton>
#include <QStylePainter>

#include <algorithm>

ChoiceButton::ChoiceButton(const QString &text, QWidget *parent) : CompactButton(text, parent) { setCheckable(true); }

void ChoiceButton::setShortText(const QString &words, const QString &tip) {
    m_short = words;
    setAccessibleName(text()); // in both forms
    setTip(tip);
    updateGeometry();
}

void ChoiceButton::beNarrow() {
    m_isNarrow = true;
    updateGeometry();
}

QSize ChoiceButton::sizeWith(const QString &words) const {
    QStyleOptionButton option;
    initStyleOption(&option);
    option.text = words;
    const auto letters = fontMetrics().size(Qt::TextShowMnemonic, words);
    option.rect.setSize(letters);
    const auto usual = style()->sizeFromContents(QStyle::CT_PushButton, &option, letters, this);
    return m_isNarrow ? QSize(std::min(usual.width(), letters.width() + scaled(12)), usual.height()) : usual;
}

QSize ChoiceButton::sizeHint() const { return isCompact() ? sizeWith(m_short) : m_isNarrow ? sizeWith(text()) : QPushButton::sizeHint(); }

QSize ChoiceButton::minimumSizeHint() const { return m_short.isEmpty() && !m_isNarrow ? QPushButton::minimumSizeHint() : sizeHint(); }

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
