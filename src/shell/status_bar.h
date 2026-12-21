/**
 * @file
 * The line at the bottom of the main window.
 */
#pragma once

#include "click_label.h"
#include "project.h"
#include "selection.h"
#include "short_label.h"

#include <QStatusBar>
#include <QTimer>

class QFrame;
class QLabel;
class QMenu;
class QToolButton;

/** The status bar, SCR-SHELL-04; the check of the printer bed (E5) is a part that its mode adds with addPart(). */
class StatusBar : public QStatusBar {
    Q_OBJECT
public:
    /** A status bar for a project and what is selected in it, which must live longer. Tests that are not about it leave the selection out. */
    explicit StatusBar(Project &project, const Selection *selection = nullptr, QWidget *parent = nullptr);

    /**
     * Shows the message of the active workspace, such as "2 things free: height, position"; empty for none. With a use, which its
     * tooltip tells, it can be clicked.
     */
    void setMessage(const QString &message, const QString &use = {});
    /** Shows after the units the step of the grid on the ground, such as "1 in", while it is drawn; empty while it is not (R-VIEW-016 C6). */
    void setGridStep(const QString &step);
    /** Adds a part that a mode keeps up, after the message (WorkspaceMode::statusPart()); it belongs to the status bar from then on. */
    void addPart(QWidget &part) { addWidget(&part); }

signals:
    /** The message of the workspace was clicked, or chosen with the keys. */
    void messageUsed();

protected:
    void changeEvent(QEvent *event) override;

private:
    QFrame *addLine();
    void showSaveState();
    void showSelection();
    void showRebuilt(qint64 milliseconds);
    void showMessage();
    void addUnits();
    void showUnits();

    Project &m_project;
    QWidget *m_save;
    QLabel *m_warning, *m_state, *m_copy;
    QToolButton *m_units;
    ShortLabel *m_selected;
    ClickLabel *m_message;
    QFrame *m_selectedLine, *m_messageLine; ///< Before the two, and only there when those say something.
    const Selection *m_selection;
    QTimer m_rebuilt{this}; ///< Runs while the time of the last rebuild is shown.
    QString m_said, m_gridStep, m_workspaceMessage, m_use, m_rebuiltText, m_announced;
};
