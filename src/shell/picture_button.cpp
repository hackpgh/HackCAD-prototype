#include "picture_button.h"

#include "interface_scale.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOptionButton>

#include <algorithm>
#include <utility>

PictureButton::PictureButton(const QString &text, Draw draw, QWidget *parent) : QPushButton(text, parent), m_draw(std::move(draw)) {
    setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the viewport
    setAutoFillBackground(true);
    setCursor(Qt::ArrowCursor); // not that of the view
    whenScaled(*this, [this] { fitIcon(); });
}

void PictureButton::setPicture(Draw draw) {
    m_draw = std::move(draw);
    fitIcon();
    update();
}

QIcon PictureButton::picture(const QPalette &palette, int side) const {
    QPixmap picture(side * 2, side * 2); // for a screen with twice the pixels
    picture.setDevicePixelRatio(2);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(double(side) / SIDE, double(side) / SIDE);
    m_draw(painter, palette);
    painter.end();
    return picture;
}

void PictureButton::initStyleOption(QStyleOptionButton *option) const {
    QPushButton::initStyleOption(option);
    if (isChecked()) {
        option->palette.setColor(QPalette::Button, option->palette.color(QPalette::Highlight).darker(125)); // Fusion makes it lighter
        option->palette.setColor(QPalette::ButtonText, option->palette.color(QPalette::HighlightedText));
    }
    option->icon = picture(option->palette, iconSize().width());
}

void PictureButton::changeEvent(QEvent *event) {
    QPushButton::changeEvent(event);
    if (event->type() == QEvent::FontChange)
        fitIcon();
}

void PictureButton::fitIcon() {
    const int side = std::max(scaled(16), fontMetrics().height());
    setIconSize({side, side});
    setIcon(picture(palette(), side)); // for its room; initStyleOption() gives it the colour of the letters
}
