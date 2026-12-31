/**
 * @file
 * The tree of the assembly (SCR-ASM-01.E2): the placed parts and the sub-assemblies, with their process and number.
 */
#pragma once

#include <QHash>
#include <QLayout>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <utility>

class AssemblyWork;
class NameField;
class ProcessPicks;
class QLabel;
class QMenu;
class QTreeWidget;
class QTreeWidgetItem;

/**
 * The Assembly tab of the model tree. A sub-assembly is one row with the number of its parts, which are listed when it is unfolded; a double-click
 * opens it in the view. Several placings of one part beside each other are one row, such as "Y rail × 2", which can be unfolded too.
 * Chips above it list only the parts of some processes, with the sub-assemblies that they are in; the view and the choice stay as they are.
 * Rows and view show the same choice. Only what is unfolded has rows, so that a large assembly is listed at once.
 */
class AssemblyTree : public QWidget {
    Q_OBJECT
public:
    /** A tree of an assembly, which must live longer. */
    explicit AssemblyTree(AssemblyWork &work, QWidget *parent = nullptr);

    /** The menu of what is chosen; the caller owns it. */
    QMenu *menu();
    /** Puts a name field over the row of the only one that is chosen. */
    void rename();
    /** The list. */
    QTreeWidget &rows() const { return *m_tree; }
    /** Puts the list of joints under it. */
    void addBelow(QWidget &joints) { layout()->addWidget(&joints); }
    /** Lets others add to the menu of the one part that is chosen, given its path. */
    void setMore(std::function<void(QMenu &menu, const QString &path)> more) { m_more = std::move(more); }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void list();
    void fill(QTreeWidgetItem &over, const QString &path);
    int matching(const QString &group);
    void dress(QTreeWidgetItem &row, const QStringList &paths);
    QStringList freeParts() const;
    void showChoice();
    void takeChoice();
    void unfold(QTreeWidgetItem &row, bool isOpen);
    void addMoves(QMenu &menu);
    void moveInto(const QString &into);
    QTreeWidgetItem *rowOf(const QString &path) const;

    AssemblyWork &m_work;
    ProcessPicks *m_picks;
    QTreeWidget *m_tree;
    QLabel *m_empty;
    QHash<QString, int> m_matching; ///< How many parts in a sub-assembly, or in the assembly, are of the chosen processes.
    QSet<QString> m_unfolded; ///< Paths of sub-assemblies.
    QSet<QString> m_spread;   ///< The rows of several placings that show each of them.
    QStringList m_free;       ///< The paths of the parts that are listed as free.
    QPointer<NameField> m_field;
    std::function<void(QMenu &menu, const QString &path)> m_more;
    bool m_isShowing = false; ///< While the rows are changed from here.
};
