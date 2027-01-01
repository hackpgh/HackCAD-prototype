/**
 * @file
 * The history timeline, SCR-MODEL-02: the steps of the active part in their order, with the rollback bar.
 */
#pragma once

#include "project.h"
#include "rebuild_state.h"
#include "selection.h"
#include "sketch_links.h"
#include "window_watch.h"

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QPoint>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <optional>

class QHBoxLayout;
class StepPictures;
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
    QString condition;  ///< When it is built, such as "magnets = yes"; empty when always (R-PRM-012).
    QString gone;       ///< Why nothing needs it any longer, such as a mount whose part was deleted; otherwise empty.
    QString off;        ///< The same while it is not met, so that the step is off; otherwise empty.
    SourceLink link;    ///< Of a linked sketch: its source.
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
    /** Marks the earlier step that is open in amber (S6); none for an empty ID. */
    void showEdited(const QString &step) {
        m_edited = step;
        showSelection();
    }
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
    /** Opens a step: a sketch, or the panel of another step. */
    void edit(const QString &step);

    /** Below this height of the window, at 100 %, the steps show no pictures, whatever the setting, and the bar is low. */
    static constexpr int LOW_WINDOW = 640;

    /** Shows the pictures of the steps, or none for null; they must live as long as they are shown (R-HIST-011). */
    void setPictures(StepPictures *pictures);
    /** The step under the pointer; empty when there is none. */
    const QString &hoveredStep() const { return m_hovered; }
    /** The step chosen last, or the one that is open; empty when there is none. */
    QString chosenStep() const;
    /** The steps that can be seen now, from left to right. */
    QStringList visibleSteps() const;
    /** The button of a step; null when it has none. */
    QWidget *button(const QString &step) const;
    /** The name of a step and where it stands: "Step 4 of 7 · Shell 1"; empty when there is no such step. */
    QString placeOf(const QString &step) const;
    /** The value a step shows after its name, such as "2 mm"; empty when it has none. */
    QString valueOf(const QString &step) const;
    /**
     * Decides what a click on a step does instead of choosing it and rolling back: true when it did something. While the Split view
     * is open, a click only changes its left side (R-HIST-012 C7).
     */
    void setClickHandler(std::function<bool(const QString &)> handler) { m_clickHandler = std::move(handler); }
    /** What is offered for the linked sketches among the steps. */
    SketchLinks &links() const { return *m_links; }
    /** Says which types of step a panel opens, so that Only when… is offered for them alone. */
    void setPanelTypes(std::function<bool(const QString &type)> hasPanel) { m_hasPanel = std::move(hasPanel); }

signals:
    /** A sketch was double-clicked. */
    void openWanted(const QString &sketch);
    /** Another step was double-clicked, or Edit chosen for it: its panel is wanted. */
    void editWanted(const QString &step);
    /** Only when… in its menu: its panel, at the Condition row (R-PRM-013 C2). */
    void onlyWhenWanted(const QString &step);
    /** A step of this part was chosen here. */
    void partChosen(const QString &part);
    /**
     * Steps of a part became the chosen ones, or none for the finished part after Roll to end (R-VIEW-017 C1); `afterRebuild` when
     * a rollback was started for them.
     */
    void stepsChosen(const QString &part, const QStringList &steps, bool afterRebuild);
    /** The steps of this part are shown, again or for the first time. */
    void partShown(const QString &part);
    /** hint() or isDragging() is different. */
    void hintChanged();
    /** The pointer came onto a step, or left one: then for an empty ID. */
    void stepHovered(const QString &step);
    /** "Show step pictures" or "Hide step pictures" was clicked. */
    void picturesWanted(bool shown);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void read();
    void showSteps();
    void showSelection();
    void showHover(const QString &step);
    void choose(const QString &step);
    void takeBackRoll(const QString &step);
    void showPictures();
    void showPicture(const QString &step);
    void fitHeight();
    void fitRoom();
    void keepBarInView();
    bool picturesOn() const { return m_pictures && m_roomy; }
    void settle() const;
    void rename(const QString &step);
    void land(const QPoint &global);
    void drop();
    void stopDragging();
    bool key(TimelineStep &step, const QKeyEvent &event);
    const HistoryPart *shownPart() const;
    const HistoryStep *find(const QString &step) const;
    QStringList chosenWith(const QString &step) const;
    QStringList users(const QString &step, const QStringList &without = {}) const;
    bool run(const QString &type, const QJsonObject &args);

    Project &m_project;
    Selection &m_selection;
    QScrollArea *m_view;
    QWidget *m_steps;
    QHBoxLayout *m_row;
    QWidget *m_bar;
    QToolButton *m_toEnd;
    QToolButton *m_pictureToggle;
    StepPictures *m_pictures = nullptr;
    bool m_roomy = true;            // the window is high enough for the pictures
    WindowWatch m_window;           // the window whose height decides it
    QString m_hovered, m_chosen;
    QString m_rolledTo; ///< The step that the last click rolled back to from behind it; empty when that click moved no bar.
    std::function<bool(const QString &)> m_clickHandler;
    std::function<bool(const QString &)> m_hasPanel;
    QLabel *m_empty;
    QWidget *m_insert;
    SketchLinks *m_links;
    QList<HistoryPart> m_parts;
    QString m_part;
    QHash<QString, TimelineStep *> m_buttons;
    QStringList m_order;
    QByteArray m_shown;
    StepMarks m_marks;
    QString m_open;
    QString m_edited; ///< The earlier step whose panel is open.
    QString m_dragged;  ///< The step that is dragged, `bar` for the bar; empty when nothing is.
    QPoint m_pressedAt; ///< Where it was pressed, global.
    int m_landing = -1; ///< Before which step it would land; the number of steps for the end; -1 for nowhere.
    bool m_refused = false;
    QString m_landingHint;
    QString m_refusal; ///< Why the last change asked here was refused; empty after the next change of the project.
};
