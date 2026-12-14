/**
 * @file
 * The line at the bottom of the main window.
 */
#pragma once

#include "project.h"

#include <QStatusBar>

class QLabel;
class QMenu;
class QToolButton;

/** The status bar, SCR-SHELL-04. The save state and the units are built. */
class StatusBar : public QStatusBar {
    Q_OBJECT
public:
    /** A status bar for a project, which must live longer. */
    explicit StatusBar(Project &project, QWidget *parent = nullptr);

private:
    void showSaveState();
    void addUnits();
    void showUnits();

    Project &m_project;
    QWidget *m_save;
    QLabel *m_warning, *m_state, *m_copy;
    QToolButton *m_units;
    QString m_said;
};
