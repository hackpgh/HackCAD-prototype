#include "steady_scroll_area.h"

#include <QEvent>
#include <QLayoutItem>
#include <QResizeEvent>
#include <QScrollBar>

#include <algorithm>

SteadyScrollArea::SteadyScrollArea(QWidget *parent) : QScrollArea(parent) {
    setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true);
}

int SteadyScrollArea::contentHeight(int width) const {
    const auto least = QWidgetItem(widget()).minimumSize();
    if (m_keepsRoom)
        width -= verticalScrollBar()->sizeHint().width();
    return std::max(least.height(), widget()->heightForWidth(std::max(width, least.width())));
}

bool SteadyScrollArea::event(QEvent *event) {
    if (event->type() == QEvent::LayoutRequest || event->type() == QEvent::StyleChange)
        showBarIfNeeded();
    return QScrollArea::event(event);
}

void SteadyScrollArea::resizeEvent(QResizeEvent *event) {
    showBarIfNeeded();
    QScrollArea::resizeEvent(event);
}

void SteadyScrollArea::showBarIfNeeded() {
    if (!widget())
        return;
    auto room = contentsRect().size();
    if (QWidgetItem(widget()).minimumSize().width() > room.width())
        room.rheight() -= horizontalScrollBar()->sizeHint().height(); // which is there then
    showBar(contentHeight(room.width()) > room.height());
}

void SteadyScrollArea::showBar(bool shown) {
    const auto policy = shown ? Qt::ScrollBarAlwaysOn : Qt::ScrollBarAlwaysOff;
    const int empty = m_keepsRoom && !shown ? verticalScrollBar()->sizeHint().width() : 0;
    if (shown && viewportMargins().right() != empty)
        setViewportMargins(0, 0, empty, 0); // before the bar comes, so that the content is never narrower than it stays
    setVerticalScrollBarPolicy(policy);
    if (viewportMargins().right() != empty)
        setViewportMargins(0, 0, empty, 0);
}

void SteadyScrollArea::keepRoomForBar() {
    m_keepsRoom = true;
    updateGeometry();
}

FittingScrollArea::FittingScrollArea(QWidget *parent) : SteadyScrollArea(parent) { setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum); }

void FittingScrollArea::mayBeLower(bool may) {
    m_mayBeLower = may;
    updateGeometry();
}

QSize FittingScrollArea::sizeHint() const { return {widget()->sizeHint().width(), contentHeight(width())}; }

QSize FittingScrollArea::minimumSizeHint() const {
    const int all = contentHeight(width());
    return {widget()->minimumSizeHint().width(), m_mayBeLower ? std::min(all, 2 * fontMetrics().lineSpacing()) : all};
}

bool FittingScrollArea::event(QEvent *event) {
    if (event->type() == QEvent::LayoutRequest)
        updateGeometry(); // the content is another, or needs other lines
    return SteadyScrollArea::event(event);
}
