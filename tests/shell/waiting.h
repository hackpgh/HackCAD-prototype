// The ways a test of the app waits: for the layout, for the keys and for the shapes.
#pragma once

#include "project.h"

#include <QApplication>
#include <QWidget>
#include <QtTest>

// Lets the layout settle: what one round of events asks for comes in the next, so five rounds are enough for any of our windows.
inline void settleLayout() {
    for (int i = 0; i < 5; ++i)
        QApplication::processEvents();
}

// Brings the window of a widget to the front and waits until it has the keys, again after a dialog; false when it never got them.
inline bool windowHasKeys(QWidget &widget) {
    widget.activateWindow();
    return QTest::qWaitForWindowActive(&widget);
}

// Waits until the thread of the core has made the shapes of the last change; false when it did not in time.
inline bool rebuilt(Project &project) { return project.waitForRebuild(); }
