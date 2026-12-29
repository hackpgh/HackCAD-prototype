// The ways a test of the app waits: for the layout, for the keys and for the shapes.
#pragma once

#include "preview_ghost.h"
#include "project.h"
#include "viewport.h"

#include <QApplication>
#include <QWidget>
#include <QtTest>

#include <algorithm>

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

// Waits until every ghost in a window answers what was asked for last, and its panel says so; false when one did not in time.
inline bool ghostsAnswered(const QWidget &window) {
    settleLayout(); // a panel may ask only then
    const bool answered = QTest::qWaitFor([&window] { return std::ranges::all_of(window.findChildren<PreviewGhost *>(), &PreviewGhost::isCurrent); }, 30000);
    settleLayout();
    return answered;
}

// Has the view drawn anew and waits for that picture and what the window says about it, however long the computer takes; false
// when none came.
inline bool drawnAnew(Viewport &view) {
    QSignalSpy drawn(&view, &Viewport::drawn);
    view.update();
    const bool came = drawn.wait(20000);
    settleLayout(); // a label hears of the picture in the round after it
    return came;
}
