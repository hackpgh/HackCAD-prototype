/**
 * @file
 * The parts of the project as a list, and their steps as a line.
 */
#pragma once

#include "project.h"
#include "rebuild_state.h"
#include "selection.h"

#include <QHash>
#include <QScrollArea>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTabWidget>

class QHBoxLayout;
class QLabel;
class QTreeWidget;
class QTreeWidgetItem;

/** The model tree, SCR-SHELL-02.E5: the parts and their features, with the tab for sketches beside them. */
class ModelTree : public QTabWidget {
    Q_OBJECT
public:
    /** A tree of a project that shows and changes the selection; both must live longer. */
    ModelTree(Project &project, Selection &selection, QWidget *parent = nullptr);

    /** Marks the sketch that is open; none for an empty ID. */
    void showOpen(const QString &sketch);

    /** Shows how the steps and parts stand after a rebuild. */
    void showMarks(const StepMarks &marks);

signals:
    /** A sketch was double-clicked. */
    void openWanted(const QString &sketch);
    /** A part or something in it was chosen here. */
    void partChosen(const QString &part);

protected:
    void changeEvent(QEvent *event) override;

private:
    void showParts();
    void showSketches();
    void markRows();
    void showSelection();
    void openRow(const QTreeWidgetItem *row);
    void select();

    Project &m_project;
    Selection &m_selection;
    QTreeWidget *m_tree = nullptr;
    QLabel *m_empty;
    QTreeWidget *m_sketches;
    QLabel *m_noSketches;
    QString m_open;
    StepMarks m_marks;
    QHash<QString, QTreeWidgetItem *> m_rows; ///< By the ID of the feature.
    bool m_showing = false;
};

/** The history timeline, SCR-SHELL-02.E11: the features in their order. The bar at the end cannot be moved yet. */
class Timeline : public QWidget {
    Q_OBJECT
public:
    /** A timeline of a project that shows and changes the selection; both must live longer. */
    Timeline(Project &project, Selection &selection, QWidget *parent = nullptr);

    /** Marks the sketch that is open; none for an empty ID. */
    void showOpen(const QString &sketch);

    /** Shows how the steps stand after a rebuild. */
    void showMarks(const StepMarks &marks);

signals:
    /** A sketch was double-clicked. */
    void openWanted(const QString &sketch);
    /** A step of this part was chosen here. */
    void partChosen(const QString &part);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void showSteps();
    void showSelection();

    Project &m_project;
    Selection &m_selection;
    QScrollArea *m_view;
    QHBoxLayout *m_row;
    QWidget *m_bar;
    QHash<QString, StepButton *> m_steps;
    StepMarks m_marks;
    QStringList m_shown;
    QSet<QString> m_sketches;
    QString m_open;
};
