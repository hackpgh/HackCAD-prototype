/**
 * @file
 * The list of joints under the tree of the assembly (SCR-ASM-01.E3).
 */
#pragma once

#include <QString>
#include <QWidget>

class AssemblyWork;
class LiftChecks;
class Project;
class QListWidget;
class QMenu;

/**
 * The joints of the open sub-assembly, each with the picture of its type, the two parts and how far it lets the part move, and below them
 * the links between them, each with its ratio. Choosing a joint chooses the part that it lets move, a double-click or Enter changes it;
 * a click on a link opens it (SCR-MOTION-02.I1). Delete takes either away. It is a region of its own for the
 * keyboard (A1), and is not there while there are no joints. Lift mechanisms whose springs do not match what they lift come first, each with
 * a warning that opens its panel (R-MOT-015), whichever sub-assembly is open.
 */
class MateRows : public QWidget {
    Q_OBJECT
public:
    /** Joints of an assembly; everything given must live longer. */
    MateRows(const Project &project, AssemblyWork &work, const LiftChecks &checks, QWidget *parent = nullptr);

    /** The menu of the current joint or link; the caller owns it. */
    QMenu *menu();
    /** The list; the ID of a joint or a link is in the data of its row. */
    QListWidget &rows() const { return *m_rows; }

signals:
    /** A joint is to be changed. */
    void editWanted(const QString &mate);
    /** A link is to be shown. */
    void linkWanted(const QString &link);
    /** A joint is to be turned or moved by its motor or by hand. */
    void driveWanted(const QString &mate);
    /** The interface sketch of a joint is to be drawn or opened (SCR-SKETCH-08.E1). */
    void interfaceWanted(const QString &mate);
    /** The panel of a lift mechanism is to be opened, given one of its placed parts. */
    void liftWanted(const QString &instance);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void list();
    void listLinks(const QString &parent, const QString &was);
    void listLifts(const QString &was);
    bool isLink() const;
    bool isLift() const;
    void edit();
    void remove();
    QString current() const;

    const Project &m_project;
    AssemblyWork &m_work;
    const LiftChecks &m_checks;
    QListWidget *m_rows;
    bool m_isShowing = false;
};
