/**
 * @file
 * Opens each built screen in the states of screens/built.json, for the tests that look at all of them.
 */
#pragma once

#include "fake_reports.h"
#include "project.h"
#include "project_types.h"
#include "selection.h"
#include "settings.h"
#include "tester_reports.h"

#include <QColor>
#include <QImage>
#include <QSize>
#include <QString>
#include <QTemporaryDir>
#include <QWidget>

#include <functional>
#include <memory>

/** A window and what it shows. */
struct Opened {
    std::unique_ptr<QTemporaryDir> folder; // for recovery data, when the screen shows some
    std::unique_ptr<Project> project = std::make_unique<Project>();
    std::unique_ptr<Settings> settings = std::make_unique<Settings>();
    std::unique_ptr<ProjectTypes> types;
    std::unique_ptr<Selection> selection;
    std::unique_ptr<FakeStore> store;            // tester reports: never the computer's own store
    std::unique_ptr<RecordingSink> sink;         // nor GitHub
    std::unique_ptr<TesterReports> reports;
    std::unique_ptr<QWidget> window;
    std::function<QWidget *()> popup; // opens what stands over the window, once that is shown
};

/** Opens a screen in a state that built.json names, or in that of its mockup. Without a window when nobody has said how. */
Opened openScreen(const QString &screen, const QString &state);

/** The window with what stands over it. A popup is a window of its own, which is not in the picture of the one below. */
QImage pictureOf(const Opened &opened, QSize size = {1440, 900});

/** The contrast of two colours as WCAG defines it, from 1 to 21. */
double contrast(const QColor &a, const QColor &b);
