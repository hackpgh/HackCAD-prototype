/**
 * @file
 * The Corners panel: the corners of the selected shape in groups, each with one finish and one size.
 */
#pragma once

#include <QList>
#include <QString>
#include <QWidget>

class CornerButton;
class GroupRow;
class QLabel;
class QPushButton;
class QToolButton;
class SketchCorners;

/**
 * SCR-SKETCH-03, in the Properties panel above the rules while a closed shape with corners is selected: a small map of the shape
 * with a button for each corner (E1), the chips that regroup them all (E2), and one row for each group with its letter, its
 * corners, Round, Chamfer or Sharp and its size (E3 to E5). A click on a corner chooses it and offers Own value, Shift adds
 * corners for Make equal (E7), Alt gives a corner a group of its own, and a corner that is dragged onto the letter of a group
 * joins it. The badges in the view take the same clicks and drags (E6); both work on the same SketchCorners.
 */
class CornersPanel : public QWidget {
    Q_OBJECT
public:
    /** Shows these corners, which must live longer. */
    CornersPanel(SketchCorners &corners, QWidget *parent);

    /** Whether there is a sketch open; without one the panel is not shown. */
    void setOpen(bool open);
    /** Puts the focus on how a group ends, for a rule of its corners whose bin was clicked (SCR-SKETCH-02 S4). */
    void askAbout(const QString &letter);

    /** The button of a corner on the map; for tests. */
    QWidget *cornerButton(int corner) const;
    /** The row of a group; for tests. */
    QWidget *groupRow(const QString &letter) const;

private:
    friend class CornerButton;
    friend class GroupRow;

    void refresh();
    void say(const QString &problem);
    /** Something was dropped on a group: the corner joins it. */
    void drop(int corner, const QPoint &global);

    SketchCorners &m_corners;
    bool m_open = false;
    QLabel *m_title, *m_openOutline, *m_problem;
    QWidget *m_map, *m_content;
    QList<CornerButton *> m_buttons;
    QList<QToolButton *> m_chips;
    QList<GroupRow *> m_rows;
    QWidget *m_rowsBox;
    QToolButton *m_own, *m_equal;
};
