#include "choice_button.h"

#include "interface_scale.h"

#include <QPainter>

ChoiceButton::ChoiceButton(const QString &text, QWidget *parent) : QPushButton(text, parent) { setCheckable(true); }

void ChoiceButton::paintEvent(QPaintEvent *event) {
    QPushButton::paintEvent(event);
    if (isChecked())
        QPainter(this).fillRect(QRect(0, height() - scaled(3), width(), scaled(3)), palette().color(QPalette::Highlight));
}
