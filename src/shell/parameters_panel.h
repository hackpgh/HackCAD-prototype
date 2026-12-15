/**
 * @file
 * The panel with the named values of a project, over the 3D view.
 */
#pragma once

#include "parameters.h"
#include "project.h"

#include <QFrame>
#include <QList>
#include <QString>
#include <QStringList>

class QLabel;
class QMenu;
class QPushButton;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;
class Selection;

/**
 * The panel "Parameters", SCR-PARAM-01: the values that count in the whole project, those of each part, and those that the
 * printer, the stocks and the library parts give, each under its own heading. Here they are moved, copied, pasted and deleted.
 * Values are not typed here yet.
 *
 * The panel is a child of the 3D view and keeps off the buttons at its right edge.
 */
class ParametersPanel : public QFrame {
    Q_OBJECT
public:
    /**
     * A hidden panel; open() shows it.
     * @param selection shows the place that is clicked when a value in use is deleted
     * @param view what the panel lies over; it deletes the panel
     * @param needsWindow whether the view is drawn by the graphics card, so that the panel needs a window of its own
     */
    ParametersPanel(Project &project, Selection &selection, QWidget &view, bool needsWindow);

    /** Shows the panel and puts the focus into the list. */
    void open();
    /** Hides it; the focus goes to the view if the panel had it. */
    void close();

signals:
    /** Somebody is done with it. */
    void doneWanted();

protected:
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    QWidget *makeTop();
    QWidget *makeBottom();
    void placeLater();
    void place();
    void showAll();
    QTreeWidgetItem *addHeading(QTreeWidgetItem *above, const QString &key, const QString &text, const QString &why = {});
    void addRow(QTreeWidgetItem *heading, const ParameterShown &parameter, const QString &where);
    void addOutside(QTreeWidgetItem *heading, const ParameterShown &value, const QString &part);
    void addNote(QTreeWidgetItem *heading, const QString &text, bool wrong);
    void setTexts(QTreeWidgetItem *row, const ParameterShown &value, const QString &result) const;

    QStringList chosen() const;
    const ParameterShown *onlyChosen() const;
    QString whyNotOne() const;
    void fillMenu();
    void move(const QString &parameter, const QString &part);
    void copySet();
    void paste();
    void remove();
    void say(const QString &text, bool wrong);

    Project &m_project;
    Selection &m_selection;
    QList<ParameterShown> m_parameters;
    QTreeWidget *m_tree;
    QLabel *m_empty, *m_message;
    QMenu *m_menu;
    QToolButton *m_more = nullptr;
};
