// The Drawing workspace of the app's window, for the tests of what is on a sheet.
#pragma once

#include "app_window.h"
#include "drawing_mode.h"
#include "drawing_page.h"
#include "face_tool.h"
#include "hole_tool.h"
#include "model.h"
#include "section_tool.h"
#include "sheet_paper.h"
#include "symbol_properties.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAction>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMouseEvent>
#include <QtTest>

#include <string>
#include <vector>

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

// Does a command written as the tests of the core write them.
inline bool runWritten(Project &project, const std::string &command) {
    const auto one = QJsonDocument::fromJson(QByteArray::fromStdString(command)).object();
    return runCommand(project, one[u"type"].toString().toLatin1().constData(), QJsonDocument(one[u"args"].toObject()).toJson());
}

// The window with a part and its sheet: top and front views, and an isometric one, at a scale; the middle of the top view is at 100, 150.
struct Drawing : AppWindow {
    explicit Drawing(const std::vector<std::string> &commands, double scale = 0.5, const QString &type = u"print3d"_s) : AppWindow({}, type) {
        isMade = true;
        for (const auto &command : commands)
            isMade = isMade && runWritten(project, command);
        isMade = isMade && rebuilt(project) &&
                 runCommand(project, "add_sheet",
                            R"({"parts":["part-1"],"size":"A4","projection":"third","layout":"plain","scale":)" + QByteArray::number(scale) +
                                R"(,"views":[{"kind":"front","x":100,"y":80},{"kind":"top","x":100,"y":150},{"kind":"iso","x":220,"y":150}],)"
                                R"("date":"2026-12-24"})");
        window.frame().setWorkspace(WorkspaceFrame::Drawing);
        isMade = isMade && hasRead(page());
    }

    DrawingPage &page() { return pageOf(*this); }
    SheetPaper &paper() { return page().paper(); }
    DimensionTool &tool() { return *drawingOf(*this).dimensionTool(); }
    SectionTool &sections() { return *drawingOf(*this).sectionTool(); }
    HoleTool &holes() { return *drawingOf(*this).holeTool(); }
    QString hint() { return drawingOf(*this).hint().value_or(QString()); }

    // Waits until the sheet is read, the tool knows its edges and what is picked, and the paper has the room that the hint bar leaves.
    bool isSettled() {
        const bool settled = QTest::qWaitFor([this] { return !page().isReading() && (!tool().isOn() || tool().isReady()) && (!sections().isOn() || sections().isReady()) &&
                                      (!holes().isOn() || holes().isReady()) &&
                                      (!drawingOf(*this).faceTool()->isOn() || drawingOf(*this).faceTool()->isReady()) &&
                                      !drawingOf(*this).symbolProperties()->isReading(); }, 20000);
        settleLayout();
        return settled;
    }
    bool startTool() {
        QTest::keyClick(&paper(), Qt::Key_D);
        return tool().isOn() && isSettled();
    }
    // Clicks a point of the paper, and waits.
    bool click(QPointF at) {
        QTest::mouseMove(&paper(), paper().screenAt(at).toPoint());
        QTest::mouseClick(&paper(), Qt::LeftButton, {}, paper().screenAt(at).toPoint());
        return isSettled();
    }
    QJsonObject last() { return paper().dimensions().isEmpty() ? QJsonObject() : paper().dimensions().last().toObject(); }
    QString label() { return last()[u"text"].toString(); }
    QPointF labelMiddle() {
        const auto rect = last()[u"rect"].toObject();
        return {rect[u"x"].toDouble() + rect[u"width"].toDouble() / 2, rect[u"y"].toDouble() + rect[u"height"].toDouble() / 2};
    }
    bool isMade = false;
};

// Presses a button of the bar, and waits.
inline bool press(Drawing &app, const QString &tool) {
    auto *found = app.find<QAction>(tool);
    if (!found || !found->isEnabled())
        return false;
    found->trigger();
    return app.isSettled();
}

// How many pixels of the paper differ from white within a box in mm.
inline int inkIn(SheetPaper &paper, const QRectF &box) {
    const auto picture = paper.grab().toImage();
    const double k = picture.devicePixelRatio();
    const QRectF place(paper.screenAt({box.left(), box.bottom()}) * k, paper.screenAt({box.right(), box.top()}) * k);
    int ink = 0;
    for (int y = static_cast<int>(place.top()); y < place.bottom(); ++y)
        for (int x = static_cast<int>(place.left()); x < place.right(); ++x)
            ink += qGray(picture.pixel(x, y)) < 200 ? 1 : 0;
    return ink;
}
