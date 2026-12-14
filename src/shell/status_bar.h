/**
 * @file
 * The line at the bottom of the main window.
 */
#pragma once

#include "project.h"

#include <QStatusBar>

class QLabel;

/** The status bar, SCR-SHELL-04. Only the save state is built. */
class StatusBar : public QStatusBar {
    Q_OBJECT
public:
    /** A status bar for a project, which must live longer. */
    explicit StatusBar(Project &project, QWidget *parent = nullptr);

private:
    void showSaveState();

    Project &m_project;
    QWidget *m_save;
    QLabel *m_warning, *m_state, *m_copy;
    QString m_said;
};
