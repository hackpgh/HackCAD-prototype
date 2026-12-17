/**
 * @file
 * The type of the project beside the workspace tabs, with its menu (SCR-SHELL-02.E2).
 */
#pragma once

#include <QToolButton>

class Project;
class ProjectTypes;
class QAction;
class QMenu;
class Settings;

/**
 * Says what the project is. Its menu chooses another type at once, and has "Show all tools" and "Tool sets…", which asks the window
 * for DLG-SHELL-01 through toolSetsWanted().
 */
class TypeChip : public QToolButton {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    TypeChip(Project &project, const ProjectTypes &types, Settings &settings, QWidget *parent = nullptr);

    /** Shows what the project is, and marks it and "Show all tools" in the menu. The menu is built anew after the types changed. */
    void showType();

signals:
    /** "Tool sets…" was chosen. */
    void toolSetsWanted();

private:
    Project &m_project;
    const ProjectTypes &m_types;
    Settings &m_choices;
    QMenu *m_menu;
    QAction *m_allTools = nullptr;
};
