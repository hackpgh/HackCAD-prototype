/**
 * @file
 * The list in the panel with the parameters.
 */
#pragma once

#include "parameters.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QTreeWidget>

#include <optional>

class Project;
class QTreeWidgetItem;
class UsesPopup;

/** Where a parameter stands in the list: the project or a part, and a heading in it. */
struct ParameterPlace {
    QString scope = PROJECT_SCOPE, group = {}; ///< As in ParameterShown.
    bool operator==(const ParameterPlace &) const = default;
};

/**
 * The parameters of a project under their headings, SCR-PARAM-01.E2 to E6, with the values that the printer, the stocks and the
 * library parts give. It shows and finds rows and says where they were dropped; it changes nothing in the project.
 */
class ParametersTree : public QTreeWidget {
    Q_OBJECT
public:
    enum Column { NAME, VALUE, RESULT, USES };

    explicit ParametersTree(Project &project);

    /** Lists the values again; headings that were closed stay closed, and the same rows stay chosen. */
    void showAll();
    /** The parameters as they are listed. */
    const QList<ParameterShown> &parameters() const { return m_parameters; }
    /** The parameter with this ID; null for an unknown one. */
    const ParameterShown *parameter(const QString &id) const;
    /** Shows only the rows with this text in their names; all for an empty one. */
    void find(const QString &text);
    /** Whether a search leaves no row. */
    bool findsNothing() const;

    /** The IDs of the chosen parameters, and of those under the chosen headings, in the order of the list. */
    QStringList chosen() const;
    /** The parameter in the only chosen row; null when that is something else. */
    const ParameterShown *onlyChosen() const;
    /** The only chosen row when it is the heading of a group. */
    std::optional<ParameterPlace> chosenGroup() const;
    /** Where a new parameter belongs: where the current row is, or in the project. */
    ParameterPlace currentPlace() const;
    /** Why nothing can be done with one value now; empty when it can. */
    QString whyNotOne() const;
    /** Chooses the row of a parameter and brings it in sight; false when there is none. */
    bool choose(const QString &parameter);
    /** Chooses the first parameter that is listed. */
    void chooseFirst();
    /** The same as choose() for the heading of a group. */
    bool choose(const ParameterPlace &group);

    /** The row of a parameter, or the heading of a group; null when there is none. */
    QTreeWidgetItem *rowOf(const QString &parameter) const;
    QTreeWidgetItem *rowOf(const ParameterPlace &group) const;
    /** The parameter in the next row that is listed, or in the one before; empty when there is none. */
    QString neighbour(const QString &parameter, bool next) const;
    /** Whether a value is a plain yes or no, which is switched and not typed. */
    static bool isSwitch(const ParameterShown &parameter);
    /** The names of the groups of the project or of a part, in their order, also those that have nothing in them yet. */
    QStringList groupsIn(const QString &scope) const;

    /** Keeps an empty row at the end of a place, for a parameter that is being typed; none takes it away. */
    void keepEmptyRow(const std::optional<ParameterPlace> &place);
    /** Keeps the headings of these groups, which have nothing in them and so are not in the project. */
    void keepGroups(const QList<ParameterPlace> &groups);
    QTreeWidgetItem *emptyRow() const;
    /** Keeps one row as high as this, also after the list was made again; null gives every row its own height. */
    void keepHeight(QTreeWidgetItem *row, int height);

    /**
     * Whom the chosen rows would stand before when they go one up or down among their like; nothing when they are at the end.
     * An empty ID is for the end of the list.
     */
    std::optional<QString> beforeAfterMoving(bool up) const;

signals:
    /** The way to the stock that gives a value (E6). */
    void stockWanted(const QString &id);
    /** Rows or columns have another place. */
    void laidOut();
    /** Somebody wants to type in a row, by a click, two, or a key. */
    void editWanted(const QString &parameter, Column column);
    void renameWanted(const ParameterPlace &group);
    /** The switch of a yes/no value was used. */
    void switched(const QString &parameter);
    /**
     * Rows were dropped.
     * @param group the heading that they shall stand under; their own when there is none
     * @param before the parameter that they shall stand before; empty for the end
     */
    void dropped(const QStringList &parameters, const QString &scope, const std::optional<QString> &group, const QString &before);

protected:
    bool event(QEvent *event) override;
    void updateGeometries() override;
    void scrollContentsBy(int dx, int dy) override;
    bool viewportEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    QStringList mimeTypes() const override;
    QMimeData *mimeData(const QList<QTreeWidgetItem *> &items) const override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QTreeWidgetItem *addHeading(QTreeWidgetItem *above, const QString &key, const QString &text, const QString &why = {});
    void addRow(QTreeWidgetItem *heading, const ParameterShown &parameter, const QString &where);
    void addOutside(QTreeWidgetItem *heading, const ParameterShown &value, const QString &part);
    void addNote(QTreeWidgetItem *heading, const QString &text, bool wrong);
    void setTexts(QTreeWidgetItem *row, const ParameterShown &value, const QString &result) const;
    void filter();
    ParameterPlace placeOf(const QTreeWidgetItem *item) const;
    /** A parameter in no group, or a group. */
    struct Unit {
        QString group, first; ///< The name of the group, or empty; the ID of the parameter, or of the first one in the group.
    };
    QList<Unit> unitsIn(const QString &scope) const;
    QTreeWidgetItem *rowWith(int role, const QString &text) const;
    QTreeWidgetItem *onlyRow() const;
    bool chooseRow(QTreeWidgetItem *row);
    void addSwitch(QTreeWidgetItem *row, const ParameterShown &parameter);
    QString nextTo(const QString &parameter, const QStringList &without) const;
    void doEdit(QTreeWidgetItem *row, int column);
    void showUses();

    Project &m_project;
    QList<ParameterShown> m_parameters;
    QString m_find;
    std::optional<ParameterPlace> m_empty;
    QList<ParameterPlace> m_groups;
    UsesPopup *m_uses;
    QString m_tall;   ///< The row with a height of its own, as nameOfRow() calls it; empty for none.
    int m_height = 0; ///< That height.
    QString m_token;   ///< Tells what is dragged in this list from that of another window.
    QString m_hovered; ///< Whose number of uses the pointer is on.
};
