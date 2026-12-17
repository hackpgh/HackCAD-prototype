/**
 * @file
 * The history timeline, SCR-MODEL-02: the steps of the active part in their order, with the rollback bar.
 */
#pragma once

#include "project.h"
#include "rebuild_state.h"
#include "selection.h"

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QPoint>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <optional>

class QHBoxLayout;
class QKeyEvent;
class QLabel;
class QMenu;
class QScrollArea;
class QToolButton;
class TimelineStep;

/** A step as the view `history` of the core gives it. */
struct HistoryStep {
    QString id, type, name;
    bool suppressed = false, free = false;
    QString field;      ///< The setting it shows, such as `distance`; empty when it has none.
    double mm = 0;      ///< Its value in millimetres.
    QString formula;    ///< What was typed for it, when that was a formula.
    QStringList needs;  ///< The IDs of the steps that it needs.
    QStringList needed; ///< What it needs of each, in words: "a face made by Extrude 1".
};

/** A part with its steps and where its rollback bar stands. */
struct HistoryPart {
    QString id;
    int marker = 0; ///< How many steps are built: the bar stands after this many.
    QList<HistoryStep> steps;
};

/** Reads the view `history` of the core. */
QList<HistoryPart> readHistory(const QByteArray &view);

/**
 * The timeline, SCR-SHELL-02.E11 and SCR-MODEL-02: one button per step of the active part, the bar after the last one that is built,
 * a small Roll to end beside it while the part is rolled back. A click rolls back to a step and selects what it made, a double-click
 * or Enter opens it, a right-click offers the menu (E9), Space switches it off or on, and a step or the bar can be dragged.
 */
class Timeline : public QWidget {
    Q_OBJECT
public:
    /** A timeline of a project that shows and changes the selection; both must live longer. */
    Timeline(Project &project, Selection &selection, QWidget *parent = nullptr);
    ~Timeline() override;

    /** Marks the sketch that is open; none for an empty ID. */
    void showOpen(const QString &sketch);
    /** Shows how the steps stand after a rebuild. */
    void showMarks(const StepMarks &marks);
    /** Shows the steps of this part. */
    void showPart(const QString &part);

    /** The part whose steps are shown; empty when there is none. */
    const QString &part() const { return m_part; }
    /** Whether the bar of that part stands before its last step. */
    bool isRolledBack() const;
    /** What the hint bar says about the timeline: where a dragged step lands, why a change was refused, or that the part is rolled back. */
    std::optional<QString> hint() const;
    /** Whether a step or the bar is dragged. */
    bool isDragging() const { return !m_dragged.isEmpty() && m_landing >= 0; }
    /** Whether hint() must be said also when hints are off: while something is dragged, or after a change was refused. */
    bool hintIsNeeded() const { return isDragging() || !m_refusal.isEmpty(); }

    /** The menu of a step, SCR-MODEL-02 E9; the caller owns it. */
    QMenu *menu(const QString &step);
    /** Switches the step, and the others chosen with it, off or on as one change. */
    void suppress(const QString &step);
    /** Deletes a step; when others use it, asks first (SCR-MODEL-02 I7). */
    void remove(const QString &step);
    /** Rolls the part of the step back to just after it. */
    void rollBackTo(const QString &step);
    /** Moves the bar to the end. */
    void rollToEnd();

signals:
    /** A sketch was double-clicked. */
    void openWanted(const QString &sketch);
    /** A step of this part was chosen here. */
    void partChosen(const QString &part);
    /** hint() or isDragging() is different. */
    void hintChanged();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void read();
    void showSteps();
    void showSelection();
    void showHover(const QString &step);
    void choose(const QString &step);
    void edit(const QString &step);
    void rename(const QString &step);
    void land(const QPoint &global);
    void drop();
    void stopDragging();
    bool key(TimelineStep &step, const QKeyEvent &event);
    const HistoryPart *shownPart() const;
    const HistoryStep *find(const QString &step) const;
    QStringList chosenWith(const QString &step) const;
    QStringList users(const QString &step) const;
    bool run(const QString &type, const QJsonObject &args);

    Project &m_project;
    Selection &m_selection;
    QScrollArea *m_view;
    QWidget *m_steps;
    QHBoxLayout *m_row;
    QWidget *m_bar;
    QToolButton *m_toEnd;
    QLabel *m_empty;
    QWidget *m_insert;
    QList<HistoryPart> m_parts;
    QString m_part;
    QHash<QString, TimelineStep *> m_buttons;
    QStringList m_order;
    QByteArray m_shown;
    StepMarks m_marks;
    QString m_open;
    QString m_dragged;  ///< The step that is dragged, `bar` for the bar; empty when nothing is.
    QPoint m_pressedAt; ///< Where it was pressed, global.
    int m_landing = -1; ///< Before which step it would land; the number of steps for the end; -1 for nowhere.
    bool m_refused = false;
    QString m_landingHint;
    QString m_refusal; ///< Why the last change asked here was refused; empty after the next change of the project.
};
