/**
 * @file
 * The tree of the assembly (SCR-ASM-01.E2): the placed parts and the sub-assemblies, with their process and number.
 */
#pragma once

#include <QLayout>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QWidget>

class AssemblyWork;
class NameField;
class QLabel;
class QMenu;
class QTreeWidget;
class QTreeWidgetItem;

/**
 * The Assembly tab of the model tree. A sub-assembly is one row with the number of its parts, which are listed when it is unfolded; a double-click
 * opens it in the view. Several placings of one part beside each other are one row, such as "Y rail × 2", which can be unfolded too.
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

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void list();
    void fill(QTreeWidgetItem &over, const QString &path);
    void dress(QTreeWidgetItem &row, const QStringList &paths);
    void showChoice();
    void takeChoice();
    void unfold(QTreeWidgetItem &row, bool isOpen);
    void addMoves(QMenu &menu);
    void moveInto(const QString &into);
    QTreeWidgetItem *rowOf(const QString &path) const;

    AssemblyWork &m_work;
    QTreeWidget *m_tree;
    QLabel *m_empty;
    QSet<QString> m_unfolded; ///< Paths of sub-assemblies.
    QSet<QString> m_spread;   ///< The rows of several placings that show each of them.
    QPointer<NameField> m_field;
    bool m_isShowing = false; ///< While the rows are changed from here.
};
