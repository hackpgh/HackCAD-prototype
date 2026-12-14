/**
 * @file
 * The line at the bottom of the main window.
 */
#pragma once

#include "project.h"
#include "selection.h"

#include <QLabel>
#include <QStatusBar>
#include <QTimer>

class QMenu;
class QToolButton;

/** A line of text that ends with "…" when there is no room for all of it; then its tooltip has the rest. */
class ShortLabel : public QLabel {
    Q_OBJECT
public:
    /** Whether the label asks for room for its text, or takes what the others leave. */
    enum Room { Asks, Takes };
    /** An empty label. */
    explicit ShortLabel(Room room, QWidget *parent = nullptr);

    /** Shows another text. */
    void showText(const QString &text);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QString shownText() const;
    void showRest();

    Room m_room;
};

/** The status bar, SCR-SHELL-04, without the check of the printer bed. */
class StatusBar : public QStatusBar {
    Q_OBJECT
public:
    /** A status bar for a project and what is selected in it, which must live longer. Tests that are not about it leave the selection out. */
    explicit StatusBar(Project &project, const Selection *selection = nullptr, QWidget *parent = nullptr);

    /** Shows the message of the active workspace, such as "2 things free: height, position"; empty for none. */
    void setMessage(const QString &message);

private:
    void addLine();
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
    ShortLabel *m_selected, *m_message;
    const Selection *m_selection;
    QTimer m_rebuilt{this}; ///< Runs while the time of the last rebuild is shown.
    QString m_said, m_workspaceMessage, m_rebuiltText;
};
