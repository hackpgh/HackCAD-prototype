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
    setVerticalScrollBarPolicy(contentHeight(room.width()) > room.height() ? Qt::ScrollBarAlwaysOn : Qt::ScrollBarAlwaysOff);
}
