/**
 * @file
 * The tabs of the workspaces, and the switch between them that keeps the place of the 3D view in each (SCR-SHELL-02.E1).
 */
#pragma once

#include "viewport.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QTabBar>

#include <array>
#include <optional>

class QAction;

/**
 * The tabs of the workspaces. The current one is bold and underlined. Given less than their whole names need, they shorten each
 * name with "…" (#189); the whole name is still that of the tab for screen readers, and its tooltip.
 */
class WorkspaceTabs : public QTabBar {
    Q_OBJECT
public:
    explicit WorkspaceTabs(QWidget *parent = nullptr);

    /** As wide as the whole names, so that a layout gives them that width while it has it. */
    QSize minimumSizeHint() const override;
    /** The least width of the tabs, with each name shortened to its first letter. */
    int leastWidth() const;
    /** The name of a tab as it fits on it: whole while the tab is as wide as it asks for, otherwise shortened with "…". */
    QString shownText(int index) const;

protected:
    QSize tabSizeHint(int index) const override;
    /** Its first letter and "…". */
    QSize minimumTabSizeHint(int index) const override;
    bool event(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
};

/**
 * Goes from one workspace to another: its tabs, its actions with Ctrl+1 to Ctrl+5, and the place of the view that each workspace
 * keeps until the project ends. What the window does around a switch, it does when it hears leaving() and shown().
 */
class WorkspaceSwitch : public QObject {
    Q_OBJECT
public:
    /** The workspaces in the order of their tabs. */
    enum Workspace { Model, Assembly, Drawing, Cam, Print };

    /** Builds the tabs and the actions. */
    explicit WorkspaceSwitch(QObject *parent);

    /** The view whose place each workspace keeps, which must live longer; given before the first switch. */
    void keepPlacesOf(Viewport &viewport) { m_viewport = &viewport; }

    /** The tabs, for the window to put in its place. */
    WorkspaceTabs *tabs() const { return m_tabs; }
    /** The actions that go to the workspaces. That of a tab that is not shown is invisible and does nothing. */
    const QList<QAction *> &actions() const { return m_actions; }
    /** The workspace that is shown. */
    Workspace workspace() const { return m_workspace; }
    /** The name of a workspace on its tab. */
    static QString nameOf(Workspace workspace);

    /** Goes to a workspace, if its tab is shown; the view takes the place it had there. */
    void go(Workspace workspace);
    /** Shows the tab of Print, or hides it and leaves Print for Model. */
    void showPrint(bool shown);
    /** Begins a project: in Model, with no place kept, and the view framed anew. */
    void start();

signals:
    /** Another workspace is about to be shown; the view is still where it was. */
    void leaving();
    /** A workspace was chosen, also when it is the one that was shown. */
    void shown(WorkspaceSwitch::Workspace workspace);

private:
    Viewport *m_viewport = nullptr;
    WorkspaceTabs *m_tabs;
    QList<QAction *> m_actions;
    Workspace m_workspace = Model;
    std::array<std::optional<Viewport::Place>, 5> m_places;
};
