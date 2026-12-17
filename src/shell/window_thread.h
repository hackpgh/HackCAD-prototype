/**
 * @file
 * The thread that the shell's state belongs to (A-UI-1 K6).
 */
#pragma once

#include <QCoreApplication>
#include <QThread>

/**
 * Whether this is the thread of the window: the only one that touches a widget, the copies of the model that Project keeps and the
 * results of work done beside the window. True before there is an app, which has no other thread yet.
 */
inline bool onWindowThread() {
    const auto *app = QCoreApplication::instance();
    return app == nullptr || QThread::currentThread() == app->thread();
}
