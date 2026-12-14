#include "short_label.h"

#include <QPainter>

#include <algorithm>

ShortLabel::ShortLabel(Room room, Qt::TextElideMode leftOut, QWidget *parent) : QLabel(parent), m_room(room), m_leftOut(leftOut) {
    setTextFormat(Qt::PlainText);
    if (room == Takes)
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
}

QSize ShortLabel::sizeHint() const { return m_room == Takes ? minimumSizeHint() : QLabel::sizeHint(); }

QSize ShortLabel::minimumSizeHint() const {
    return {std::min(fontMetrics().horizontalAdvance(QStringLiteral("…")) * 2, QLabel::sizeHint().width()), QLabel::sizeHint().height()};
}

QString ShortLabel::shownText() const { return fontMetrics().elidedText(text(), m_leftOut, contentsRect().width()); }

void ShortLabel::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setPen(palette().color(foregroundRole()));
    painter.drawText(contentsRect(), int(alignment()) | Qt::TextSingleLine, shownText());
}

void ShortLabel::resizeEvent(QResizeEvent *event) {
    QLabel::resizeEvent(event);
    showRest();
}

void ShortLabel::showText(const QString &text) {
    setText(text);
    showRest();
}

/** Gives the label a tooltip with the whole text, if it is cut. */
void ShortLabel::showRest() { setToolTip(shownText() == text() ? QString() : text()); }
