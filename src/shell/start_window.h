/**
 * @file
 * The window the app opens with.
 */
#pragma once

#include "project.h"
#include "selection.h"

#include <QMainWindow>

class QAction;
class Viewport;

/** The beginning of the main window, SCR-SHELL-02: its menu bar, of which only Edit and View have items, the viewport and
 * the status bar. */
class StartWindow : public QMainWindow {
    Q_OBJECT
public:
    /** A window for a project, which must live longer than the window. */
    explicit StartWindow(Project &project, QWidget *parent = nullptr);

    /** What is selected in the project, for all parts of the window. */
    Selection &selection() { return m_selection; }
    /** The 3D view. */
    Viewport &viewport() { return *m_viewport; }

private:
    void showSteps();

    Project &m_project;
    Selection m_selection;
    Viewport *m_viewport;
    QAction *m_undo, *m_redo;
};
