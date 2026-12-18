#include "choice_button.h"

#include "interface_scale.h"

#include <QPainter>
#include <QStyleOptionButton>
#include <QStylePainter>

ChoiceButton::ChoiceButton(const QString &text, QWidget *parent) : QPushButton(text, parent) { setCheckable(true); }

void ChoiceButton::setShortText(const QString &words, const QString &tip) {
    m_short = words;
    m_tip = tip;
    setAccessibleName(text()); // in both forms
    useTip();
    updateGeometry();
}

void ChoiceButton::setCompact(bool compact) {
    compact = compact && !m_short.isEmpty();
    if (m_compact == compact)
        return;
    m_compact = compact;
    useTip();
    updateGeometry();
    update();
}

/** With the shorter words on it, the tooltip begins with its words. */
void ChoiceButton::useTip() {
    if (!m_compact || m_tip.isEmpty()) {
        setToolTip(m_tip);
        return;
    }
    auto rest = m_tip;
    rest[0] = rest[0].toLower();
    setToolTip(tr("%1: %2").arg(text(), rest));
}

QSize ChoiceButton::sizeWith(const QString &words) const {
    QStyleOptionButton option;
    initStyleOption(&option);
    option.text = words;
    const auto letters = fontMetrics().size(Qt::TextShowMnemonic, words);
    option.rect.setSize(letters);
    return style()->sizeFromContents(QStyle::CT_PushButton, &option, letters, this);
}

QSize ChoiceButton::sizeHint() const { return m_compact ? sizeWith(m_short) : QPushButton::sizeHint(); }

QSize ChoiceButton::minimumSizeHint() const { return m_short.isEmpty() ? QPushButton::minimumSizeHint() : sizeHint(); }

void ChoiceButton::paintEvent(QPaintEvent *event) {
    if (m_compact) {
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
