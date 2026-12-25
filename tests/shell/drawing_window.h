// The Drawing workspace of the app's window, for the tests of what is on a sheet.
#pragma once

#include "app_window.h"
#include "drawing_mode.h"
#include "drawing_page.h"
#include "sheet_paper.h"
#include "workspace_frame.h"

#include <QMouseEvent>
#include <QtTest>

inline DrawingMode &drawingOf(AppWindow &app) { return *app.window.frame().modes().find<DrawingMode>(); }

inline DrawingPage &pageOf(AppWindow &app) { return *drawingOf(app).page(); }

// Drags on the paper from one point to another, both in mm, with these keys held.
inline void drag(SheetPaper &paper, QPointF from, QPointF to, Qt::KeyboardModifiers keys = {}) {
    const auto send = [&](QEvent::Type type, QPointF at, Qt::MouseButton button, Qt::MouseButtons held) {
        const auto screen = paper.screenAt(at);
        QMouseEvent event(type, screen, paper.mapToGlobal(screen), button, held, keys);
        QApplication::sendEvent(&paper, &event);
    };
    send(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    for (int step = 1; step <= 4; ++step)
        send(QEvent::MouseMove, from + (to - from) * step / 4, Qt::NoButton, Qt::LeftButton);
    send(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
}

// Waits until the open sheet was read; false when it was not in time.
inline bool hasRead(DrawingPage &page) { return QTest::qWaitFor([&page] { return !page.isReading(); }, 20000); }
