#include "picture_button.h"

#include "interface_scale.h"

#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QStyleOptionButton>

#include <algorithm>
#include <utility>

PictureButton::PictureButton(const QString &text, Draw draw, QWidget *parent) : QPushButton(text, parent), m_draw(std::move(draw)) {
    setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the viewport
    setAutoFillBackground(true);
    setCursor(Qt::ArrowCursor); // not that of the view
    whenScaled(*this, [this] { fitIcon(); });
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

void drawEye(QPainter &painter, const QPalette &palette, bool isOpen) {
    painter.setPen(QPen(palette.color(QPalette::ButtonText), 1.5, Qt::SolidLine, Qt::RoundCap));
    QPainterPath lid(QPointF(2, 10));
    if (isOpen) {
        lid.quadTo(10, 1.5, 18, 10);
        lid.quadTo(10, 18.5, 2, 10);
        painter.drawEllipse(QPointF(10, 10), 2.6, 2.6);
    } else {
        lid.quadTo(10, 17, 18, 10);
        painter.drawLine(QLineF(10, 13.5, 10, 16.8));
        painter.drawLine(QLineF(5.4, 12.6, 3.8, 15.2));
        painter.drawLine(QLineF(14.6, 12.6, 16.2, 15.2));
    }
    painter.drawPath(lid);
}
