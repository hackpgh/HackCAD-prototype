/**
 * @file
 * The window the app opens with.
 */
#pragma once

#include "project.h"

#include <QMainWindow>

class QAction;

/** The beginning of the main window, SCR-SHELL-02: its menu bar, of which only Edit has items, its status bar
 * and the app's name. */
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
