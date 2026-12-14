/**
 * @file
 * The window the app opens with.
 */
#pragma once

#include "project.h"

#include <QMainWindow>

class QAction;

/** Shows the app's name, and an Edit menu with Undo and Redo. */
class StartWindow : public QMainWindow {
    Q_OBJECT
public:
    /** A window for a project, which must live longer than the window. */
    explicit StartWindow(Project &project, QWidget *parent = nullptr);

private:
    void showSteps();

    Project &m_project;
    QAction *m_undo, *m_redo;
};
