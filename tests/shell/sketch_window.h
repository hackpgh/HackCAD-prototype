// A sketch open in the window, for the pictures of the screens of the sketch mode.
#pragma once

#include "left_behind.h"
#include "project.h"
#include "screen_states.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QByteArray>
#include <QtTest>

#include <memory>

// Adds a sketch with these shapes and rules to the first part of the project of a screen, and opens it in a window of 1440 x 900 once the
// view stands still. No window when that did not work.
inline std::unique_ptr<StartWindow> openSketchWindow(Opened &opened, const QByteArray &shapes, const QByteArray &rules) {
    auto &project = *opened.project;
    if (!runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + shapes + R"(],"constraints":[)" + rules + "]}"))
        return nullptr;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    const auto &view = window->viewport();
    window->frame().sketchMode().open(QStringLiteral("sketch-1"));
    if (!QTest::qWaitFor([&] { return !view.isMoving(); }))
        return nullptr;
    return window;
}
