#include "window_watch.h"

#include <QEvent>

void WindowWatch::follow(QWidget *widget) {
    if (widget->window() == m_window)
        return;
    if (m_window)
        m_window->removeEventFilter(widget);
    m_window = widget->window() == widget ? nullptr : widget->window();
    if (m_window)
        m_window->installEventFilter(widget);
}

bool WindowWatch::resized(const QObject *object, const QEvent *event) const {
    return watches(object) && event->type() == QEvent::Resize;
}
