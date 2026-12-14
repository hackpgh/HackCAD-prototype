/**
 * @file
 * What the window shows while a project is open: the same regions in every workspace.
 */
#pragma once

#include "project.h"
#include "project_types.h"
#include "selection.h"
#include "settings.h"
#include "tool_register.h"
#include "viewport.h"

#include <QList>
#include <QTabBar>
#include <QWidget>

#include <array>
#include <optional>

class PanelArea;
class QLabel;
class QListWidget;
class QMenu;
class QToolButton;
class Timeline;
class ToolBar;

/** The tabs of the workspaces. The current one is bold and underlined. */
class WorkspaceTabs : public QTabBar {
    Q_OBJECT
public:
    using QTabBar::QTabBar;

protected:
    QSize tabSizeHint(int index) const override;
    void paintEvent(QPaintEvent *event) override;
};

/**
 * The regions of the main window between the menu bar and the status bar, SCR-SHELL-02.E1 to E11. They stay where they are; a
 * workspace changes only what is in them.
 */
class WorkspaceFrame : public QWidget {
    Q_OBJECT
public:
    /** The workspaces in the order of their tabs. */
    enum Workspace { Model, Assembly, Drawing, Cam, Print };

    /** The regions of a project; everything given must live longer. */
    WorkspaceFrame(Project &project, Settings &settings, const ProjectTypes &types, Selection &selection, ToolRegister &tools,
                   QWidget *parent = nullptr);

    /** The workspace that is shown. */
    Workspace workspace() const { return m_workspace; }
    /** The 3D view. */
    Viewport &viewport() const { return *m_viewport; }
    /** The chosen tool set; empty for "Model". */
    const QString &toolSet() const;

    /** The actions that go to the workspaces, with Ctrl+1 to Ctrl+5. That of a tab that is not shown is invisible and does nothing. */
    const QList<QAction *> &workspaceActions() const { return m_actions; }
    /** The actions for F6, Shift+F6 and Esc, which are in no menu. */
    const QList<QAction *> &keys() const { return m_keys; }

public slots:
    /** Goes to a workspace, if the project has it. An active tool ends without a result. */
    void setWorkspace(Workspace workspace);

signals:
    /** Another workspace is shown. */
    void workspaceChanged();
    /** Another tool set is chosen. */
    void toolSetChanged();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QWidget *makeTop();
    QWidget *makeProperties();
    void makeKeys();
    void start();
    void showProject();
    void showType();
    void showLibrary();
    void showSelection();
    void moveFocus(int by);
    QString workspaceName(Workspace workspace) const;

    Project &m_project;
    const ProjectTypes &m_types;
    Selection &m_selection;
    ToolRegister &m_tools;
    Workspace m_workspace = Model;
    std::array<std::optional<Viewport::Place>, 5> m_places;

    WorkspaceTabs *m_tabs;
    QToolButton *m_type;
    QMenu *m_typeMenu;
    ToolBar *m_toolBar;
    PanelArea *m_area;
    QListWidget *m_library;
    Viewport *m_viewport;
    QLabel *m_hint, *m_what, *m_settings;
    Timeline *m_timeline;
    QList<QAction *> m_actions, m_keys;
    QAction *m_escape = nullptr;
};
