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
#include "workspace_mode.h"

#include <QList>
#include <QTabBar>
#include <QWidget>

#include <array>
#include <optional>

class CommandSearch;
class ModelTree;
class PanelArea;
class QBoxLayout;
class QLabel;
class QListWidget;
class QMenu;
class QToolButton;
class SearchField;
class ShortLabel;
class SketchMode;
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
    /** Deletes its own modes first, while all that they refer to is here. */
    ~WorkspaceFrame() override;

    /** The workspace that is shown. */
    Workspace workspace() const { return m_workspace; }
    /** The 3D view. */
    Viewport &viewport() const { return *m_viewport; }
    /** The sketch that is open in the Model workspace. */
    SketchMode &sketchMode() const;
    /** The modes of the window, which say what its hint, properties and bars show. */
    WorkspaceModes &modes() const { return m_modes; }
    /** The name of a workspace on its tab. */
    QString workspaceName(Workspace workspace) const;
    /** The chosen tool set; empty for "Model". */
    const QString &toolSet() const;

    /** The actions that go to the workspaces, with Ctrl+1 to Ctrl+5. That of a tab that is not shown is invisible and does nothing. */
    const QList<QAction *> &workspaceActions() const { return m_actions; }
    /** The actions for F6, Shift+F6, Esc and the command search, which are in no menu. */
    const QList<QAction *> &keys() const { return m_keys; }

public slots:
    /** Goes to a workspace, if the project has it. An active tool ends without a result. */
    void setWorkspace(Workspace workspace);
    /** Opens the command search, SCR-SHELL-03. */
    void searchFor(const QString &text = {});
    /** Opens the project type and the tool sets, DLG-SHELL-01. */
    void changeTypeAndSets();

signals:
    /** Somebody found a setting, by the object name of its control. */
    void settingWanted(const QString &control);
    /** Another workspace is shown. */
    void workspaceChanged();
    /** Another tool set is chosen. */
    void toolSetChanged();
    /** A mode joined or left the list, or said that something about it changed. */
    void modesChanged();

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
    void showModes();
    void arrangeFocus();
    void showBars();
    QWidget *shownBar() const;
    void showSelection();
    void moveFocus(int by);

    Project &m_project;
    Settings &m_choices;
    const ProjectTypes &m_types;
    Selection &m_selection;
    ToolRegister &m_tools;
    Workspace m_workspace = Model;
    std::array<std::optional<Viewport::Place>, 5> m_places;

    WorkspaceTabs *m_tabs;
    QToolButton *m_type;
    QMenu *m_typeMenu;
    QAction *m_allTools = nullptr;
    ToolBar *m_toolBar;
    QBoxLayout *m_aboveView = nullptr, *m_hintRow = nullptr, *m_propertiesLayout = nullptr; ///< Where modes build; see arrangeFocus()
    QWidget *m_propertiesFrame = nullptr;
    SearchField *m_searchField;
    CommandSearch *m_search;
    PanelArea *m_area;
    ModelTree *m_tree;
    QListWidget *m_library;
    Viewport *m_viewport;
    ShortLabel *m_hint;
    QLabel *m_what, *m_settings;
    Timeline *m_timeline;
    mutable WorkspaceModes m_modes; ///< Asked through const accessors.
    QList<QAction *> m_actions, m_keys;
    QAction *m_escape = nullptr;
};
