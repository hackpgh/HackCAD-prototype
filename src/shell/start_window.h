/**
 * @file
 * The main window of the app.
 */
#pragma once

#include "project.h"
#include "project_files.h"
#include "project_types.h"
#include "selection.h"
#include "settings.h"
#include "tool_register.h"

#include <QMainWindow>
#include <QPointer>

class QAction;
class QMenu;
class QStackedWidget;
class SamplePublishDialog;
class StartScreen;
class ReportDialog;
class StatusBar;
class TesterReports;
class Viewport;
class WorkspaceFrame;

/**
 * The window the app opens with: the start screen while no project is open, SCR-SHELL-01, and the workspaces of the project
 * otherwise, SCR-SHELL-02. It has the menus, and closes only when no work is lost by it.
 */
class StartWindow : public QMainWindow {
    Q_OBJECT
public:
    /** A window for a project. This and the settings must live longer than the window. */
    StartWindow(Project &project, Settings &settings, QWidget *parent = nullptr);
    /**
     * Leaves the screen first: whoever hears that the focus goes still finds all parts of the window. Then the frame goes, before the
     * selection and the tools that everything in it refers to.
     */
    ~StartWindow() override;

    /** The project types with those of the space folder. */
    ProjectTypes &types() { return m_types; }
    /** What is selected in the project, for all parts of the window. */
    Selection &selection() { return m_selection; }
    /** The tools, to which an issue adds those that it builds. */
    ToolRegister &tools() { return m_tools; }
    /** Opens, saves and closes projects, with the questions that belong to it. */
    ProjectFiles &files() { return m_files; }
    /** The regions that show while a project is open. */
    WorkspaceFrame &frame() { return *m_frame; }
    /** The start screen. */
    StartScreen &startScreen() { return *m_start; }
    /** The 3D view. */
    Viewport &viewport();

    /**
     * Adds Help ▸ Report a problem, there while a token is saved, and the page "Tester reports" to the settings. The reports
     * must live longer than the window.
     */
    void useTesterReports(TesterReports &reports);
    /** The form of Help ▸ Report a problem; null until it was opened. */
    ReportDialog *reportDialog() { return m_report; }

public slots:
    /** Opens the settings, DLG-SHELL-03. */
    void showSettings();
    /** Opens them at the page of a control, by its object name. */
    void showSetting(const QString &control);
    /** Opens Help ▸ Report a problem, DLG-HELP-01. */
    void reportProblem();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void makeMenus();
    void makeInsertMenu();
    void restorePlace();
    void showProject();
    void showTitle();
    void showSteps();
    void showTools();
    void showModeMenus();
    void showStatus();
    QList<QAction *> modeItems(const QString &menu) const;
    void showOpeningProblem(const QString &message);
    void showRecentMenu();
    void publishSample();

    Project &m_project;
    Settings &m_settings;
    ProjectTypes m_types;
    Selection m_selection;
    ToolRegister m_tools;
    ProjectFiles m_files;
    enum class Page { None, Start, Project } m_shown = Page::None;
    QStackedWidget *m_pages;
    StartScreen *m_start;
    WorkspaceFrame *m_frame;
    StatusBar *m_status;
    QMenu *m_insert = nullptr;
    QMenu *m_help = nullptr;
    QMenu *m_recentMenu = nullptr;
    QPointer<SamplePublishDialog> m_publishSample;
    TesterReports *m_reports = nullptr;
    ReportDialog *m_report = nullptr;
    QList<QAction *> m_toolKeys; ///< The tools of which the keys work now.
    QList<QPointer<QAction>> m_modeItems; ///< What the modes added to the menus, other than Insert.
    QAction *m_undo = nullptr, *m_redo = nullptr;
    QList<QAction *> m_projectActions; ///< Those that need an open project.
};

/**
 * Where to put a window that was at a place before, so that all of it can be seen.
 * @param place where it was, without its frame
 * @param screens the free areas of the screens that are there now, the main one first
 * @param frame how much the title bar and the borders add
 */
QRect visiblePlace(const QRect &place, const QList<QRect> &screens, const QMargins &frame);
