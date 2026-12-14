/**
 * @file
 * The parts of the project as a list, and their steps as a line.
 */
#pragma once

#include "project.h"
#include "selection.h"

#include <QHash>
#include <QScrollArea>
#include <QString>
#include <QTabWidget>

class QHBoxLayout;
class QLabel;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;

/** The model tree, SCR-SHELL-02.E5: the parts and their features, with the tab for sketches beside them. */
class ModelTree : public QTabWidget {
    Q_OBJECT
public:
    /** A tree of a project that shows and changes the selection; both must live longer. */
    ModelTree(Project &project, Selection &selection, QWidget *parent = nullptr);

private:
    void showParts();
    void showSelection();
    void select();

    Project &m_project;
    Selection &m_selection;
    QTreeWidget *m_tree;
    QLabel *m_empty;
    QHash<QString, QTreeWidgetItem *> m_rows; ///< By the ID of the feature.
    bool m_showing = false;
};

/** The history timeline, SCR-SHELL-02.E11: the features in their order. The bar at the end cannot be moved yet. */
class Timeline : public QWidget {
    Q_OBJECT
public:
    /** A timeline of a project that shows and changes the selection; both must live longer. */
    Timeline(Project &project, Selection &selection, QWidget *parent = nullptr);

private:
    void showSteps();
    void showSelection();

    Project &m_project;
    Selection &m_selection;
    QScrollArea *m_view;
    QHBoxLayout *m_row;
    QWidget *m_bar;
    QHash<QString, QToolButton *> m_steps;
    QStringList m_shown;
};
