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
#include "workspace_tabs.h"

#include <QList>
#include <QStringList>
#include <QWidget>

class CommandSearch;
class GuidedHelp;
class LibraryRail;
class ModelTree;
class PanelArea;
class QBoxLayout;
class QLabel;
class SearchField;
class ShortLabel;
class SketchMode;
class Timeline;
class ToolBar;
class TypeChip;

/**
 * The regions of the main window between the menu bar and the status bar, SCR-SHELL-02.E1 to E11. They stay where they are; a
 * workspace changes only what is in them. The frame puts them together: the tabs and the places of the view are WorkspaceSwitch's,
 * the type is TypeChip's, the library LibraryRail's, and what the hint and the properties say is the modes' (workspace_mode.h).
 */
class WorkspaceFrame : public QWidget {
    Q_OBJECT
public:
    /** The workspaces in the order of their tabs. */
    using Workspace = WorkspaceSwitch::Workspace;
    using enum WorkspaceSwitch::Workspace;

    /** The regions of a project; everything given must live longer. */
    WorkspaceFrame(Project &project, Settings &settings, const ProjectTypes &types, Selection &selection, ToolRegister &tools,
                   QWidget *parent = nullptr);
    /** Deletes its own modes first, while all that they refer to is here. */
    ~WorkspaceFrame() override;

    /** The workspace that is shown. */
    Workspace workspace() const { return m_switch->workspace(); }
    /** The 3D view. */
    Viewport &viewport() const { return *m_viewport; }
    /** The sketch that is open in the Model workspace. */
    SketchMode &sketchMode() const;
    /** The modes of the window, which say what its hint, properties and bars show. */
    WorkspaceModes &modes() const { return m_modes; }
    /** The name of a workspace on its tab. */
    QString workspaceName(Workspace workspace) const { return WorkspaceSwitch::nameOf(workspace); }
    /** The chosen tool set; empty for "Model". */
    const QString &toolSet() const;

    /** The actions that go to the workspaces, with Ctrl+1 to Ctrl+5. That of a tab that is not shown is invisible and does nothing. */
    const QList<QAction *> &workspaceActions() const { return m_switch->actions(); }
    /** The actions for F6, Shift+F6, Esc and the command search, which are in no menu. */
    const QList<QAction *> &keys() const { return m_keys; }

public slots:
    /** Goes to a workspace, if the project has it. An active tool ends without a result. */
    void setWorkspace(Workspace workspace);
    /** Opens the command search, SCR-SHELL-03. */
    void searchFor(const QString &text = {});
    /** Opens the project type and the tool sets, DLG-SHELL-01. */
    void changeTypeAndSets();
    /** Opens Publish as template, DLG-LIB-01. */
    void publishTemplate();
    void measurePlate();
    void measureDisplay();

signals:
    /** Somebody found a setting, by the object name of its control. */
    void settingWanted(const QString &control);
    /** Another workspace is shown. */
    void workspaceChanged();
    /** Another tool set is chosen. */
    void toolSetChanged();
    /** A mode joined or left the list, or said that something about it changed. */
    void modesChanged();
    /** A project file is to be opened, as the copy of a suggestion that the owner took over (DLG-LIB-04.E5). */
    void projectWanted(const QString &path);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QWidget *makeTop();
    QWidget *makeProperties();
    void makeKeys();
    void start();
    void showProject();
    void showLibrary();
    void showModes();
    void arrangeFocus();
    void showBars();
    void giveToolbarPlace();
    QWidget *shownBar() const;
    void showSelection();
    void showChoices(const QStringList &choices);
    void moveFocus(int by);

    Project &m_project;
    Settings &m_choices;
    const ProjectTypes &m_types;
    ToolRegister &m_tools;

    WorkspaceSwitch *m_switch = nullptr;
    TypeChip *m_type;
    ToolBar *m_toolBar;
    QBoxLayout *m_aboveView = nullptr, *m_hintRow = nullptr, *m_propertiesLayout = nullptr; ///< Where modes build; see arrangeFocus()
    QWidget *m_propertiesFrame = nullptr;
    SearchField *m_searchField;
    CommandSearch *m_search;
    PanelArea *m_area;
    ModelTree *m_tree;
    LibraryRail *m_library;
    Viewport *m_viewport;
    ShortLabel *m_hint;
    QWidget *m_answers;        ///< The buttons of the choices a mode offers, after the hint.
    QStringList m_answerTexts; ///< What they say.
    QLabel *m_what, *m_settings;
    Timeline *m_timeline;
    GuidedHelp *m_guide = nullptr; ///< The steps of the active tool and the form of its hint.
    mutable WorkspaceModes m_modes; ///< Asked through const accessors.
    QList<QAction *> m_keys;
    QAction *m_escape = nullptr;
};
