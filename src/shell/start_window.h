/**
 * @file
 * The window the app opens with.
 */
#pragma once

#include "project.h"
#include "project_types.h"
#include "selection.h"
#include "settings.h"

#include <QMainWindow>

class QAction;
class Viewport;

/** The beginning of the main window, SCR-SHELL-02: its menu bar, of which File, Edit and View have items, the
 * viewport and the status bar. */
class StartWindow : public QMainWindow {
    Q_OBJECT
public:
    /** A window for a project. This and the settings must live longer than the window. */
    StartWindow(Project &project, Settings &settings, QWidget *parent = nullptr);

    /** The project types with those of the space folder. */
    ProjectTypes &types() { return m_types; }

    /** What is selected in the project, for all parts of the window. */
    Selection &selection() { return m_selection; }
    /** The 3D view. */
    Viewport &viewport() { return *m_viewport; }

public slots:
    /** Opens the settings, DLG-SHELL-03. */
    void showSettings();

private:
    void showSteps();

    Project &m_project;
    Settings &m_settings;
    ProjectTypes m_types;
    Selection m_selection;
    Viewport *m_viewport;
    QAction *m_undo, *m_redo;
};
