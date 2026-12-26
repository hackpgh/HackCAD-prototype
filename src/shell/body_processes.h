/**
 * @file
 * The process of each body in the window: what it is, the menu that changes it, and the filter of the model tree (SCR-WOOD-09).
 */
#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QWidget>

class ProcessChip;
class Project;
class QComboBox;
class QLabel;
class QMenu;
class Selection;

/** A body as the view `print_processes` tells of it. */
struct BodyProcess {
    QString id, name, part, process;
    bool isFixed = false; ///< A reference from a file or the library, or a footprint: it cannot be changed here.
    bool operator==(const BodyProcess &) const = default;
};

/** The processes of the bodies of a project, and what changes them: a click on a chip, and the menu of a row in the tree. */
class BodyProcesses : public QObject {
    Q_OBJECT
public:
    /** Reads them now and after each change of the project; what it is given must live longer. */
    BodyProcesses(Project &project, const Selection &selection, QWidget &parent);

    /** All bodies that are not combined into another, in history order. */
    const QList<BodyProcess> &all() const { return m_all; }
    /** One of them; null for what is no body. The next change of the project takes it away. */
    const BodyProcess *find(const QString &id) const;
    /** Whether a member chose that this body is a reference, so that it is looked at and not made. */
    bool isChosenReference(const QString &id) const;
    /** The bodies that a choice for this one changes: all that are selected when it is among them, else it alone (I2). */
    QStringList changedWith(const QString &id) const;
    /** Gives bodies a process as one step of undo; no step when all of them have it. Says beside `asked` why when it cannot be done. */
    void set(const QStringList &bodies, const QString &process, const QWidget &asked);

    /** Opens the choice of seven below a chip (E2). */
    void openMenu(const ProcessChip &chip);
    /** Adds the choice of seven for a body to the menu of its row, for the keyboard; nothing for what is no body. */
    void addTo(QMenu &menu, const QString &id);

signals:
    /** all() is different. */
    void changed();

private:
    void read();
    void fill(QMenu &menu, const QString &id);

    Project &m_project;
    const Selection &m_selection;
    QWidget &m_parent;
    QList<BodyProcess> m_all;
};

/** The filter over the model tree (E3), and the line below it while only the bodies of one process are listed (S2). */
class ProcessFilter : public QWidget {
    Q_OBJECT
public:
    explicit ProcessFilter(const BodyProcesses &processes, QWidget *parent = nullptr);

    /** The process whose bodies are listed; empty for all. */
    const QString &chosen() const { return m_chosen; }

signals:
    /** chosen() is different. */
    void changed();

private:
    void read();
    void choose(const QString &process);

    const BodyProcesses &m_processes;
    QString m_chosen;
    QStringList m_offered;
    QComboBox *m_list;
    QLabel *m_line;
};
