/**
 * @file
 * Watching the window a widget is in, for a widget whose look follows the window's size.
 */
#pragma once

#include <QPointer>
#include <QWidget>

class QEvent;
class QObject;

/**
 * The window a widget is in, with the widget as its event filter, so that the widget hears when the window is resized. A widget
 * calls follow() when it is shown, since it may have moved to another window, and asks resized() in its eventFilter(). A widget
 * that is its own window watches none.
 */
class WindowWatch {
public:
    /** Watches the window `widget` is in now, with `widget` as the filter, and no longer the one it watched before. */
    void follow(QWidget *widget);
    /** Whether `object` is the watched window. */
    bool watches(const QObject *object) const { return object && object == m_window; }
    /** Whether `event` resized the watched window `object`. */
    bool resized(const QObject *object, const QEvent *event) const;

private:
    QPointer<QWidget> m_window;
};
