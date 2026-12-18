/**
 * @file
 * The fields in the list of the parameters.
 */
#pragma once

#include "parameters_tree.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

class Project;
class QLineEdit;
class ValueField;

/**
 * What somebody types in a row of the list: a new parameter, another value, or another name (SCR-PARAM-01.E1, E2, E5). One row at a
 * time has fields. They stand over the cells and not in them, because the list is made anew whenever the project changes, and what is
 * being typed must outlive that. A text that cannot be used stays in its row and says why.
 */
class ParametersEditor : public QObject {
    Q_OBJECT
public:
    /** Types in the rows of a list, which must not live longer than the project. It belongs to the list. */
    ParametersEditor(Project &project, ParametersTree &tree);

    /** Opens an empty row for a new parameter at the end of a place, and another one after each. */
    void add(const ParameterPlace &place);
    /** Opens the field for the value of a parameter, or chooses the row when the value is switched. */
    void editValue(const QString &parameter);
    void rename(const QString &parameter);
    void rename(const ParameterPlace &group);
    /**
     * Opens a heading for a new group at the end of the project or of a part.
     * @param parameters go into it; when there are none, an empty row opens in it
     */
    void addGroup(const QString &scope, const QStringList &parameters);
    /** Takes the parameters out of a group, which then is no longer there. */
    void removeGroup(const ParameterPlace &group);

    /** Whether a row has fields now. */
    bool isOpen() const { return m_box; }
    /** Puts the focus into the fields, when there are some. */
    bool resume();
    /** Ends it, and what was typed is gone; also the groups with nothing in them. */
    void forget();

signals:
    /** Something to say below the list; an empty text when there is nothing more to say. */
    void said(const QString &text, bool wrong);
    /** A row is needed that a search may hide. */
    void allWanted();
    /** The row with the fields is higher or lower than it was. */
    void resized();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    class Box;
    enum class Doing { adding, value, name, group, newGroup };

    bool ready();
    /** The parameter, chosen in the tree, when the editor is ready for another row and the parameter is there; otherwise nothing. */
    const ParameterShown *readyFor(const QString &parameter);
    void begin(Doing doing);
    void end();
    void cancel();
    void settle();
    void makeName(const QString &text, const QString &spoken);
    void makeValue();
    bool tab(bool next);
    void nameEntered();
    void valueEntered();
    void left();
    bool finish(bool asks);
    bool isEmpty() const;
    bool isComplete() const;
    bool commitNew();
    bool commitName();
    QString useValue(const QString &formula);
    bool execute(const QString &type, const QJsonObject &arguments);
    void hide();
    void place();
    QTreeWidgetItem *row() const;
    void showRow();

    Project &m_project;
    ParametersTree &m_tree;
    QPointer<QWidget> m_box;
    QPointer<QLineEdit> m_name;
    QPointer<ValueField> m_value;
    Doing m_doing = Doing::adding;
    QString m_parameter;      ///< Whose value or name it is.
    QString m_last;           ///< The parameter that was added last.
    ParameterPlace m_place;   ///< Where a new one goes, or the group that gets a name.
    QStringList m_members;    ///< What goes into a new group.
    QList<ParameterPlace> m_groups; ///< Those that have nothing in them, which only the list knows.
    bool m_busy = false, m_placing = false;
};
