/**
 * @file
 * The build order and the slider that pulls the parts apart: what the test fit (SCR-WOOD-04) and the assembly (SCR-ASM-02) share.
 */
#pragma once

#include "exploded_view.h"

#include <QList>
#include <QListWidget>
#include <QWidget>

class QLabel;
class QPushButton;
class QSlider;

/** The numbered parts in the order in which they go together; a row is dragged to another place, or moved with Alt and an arrow. */
class BuildOrderList : public QListWidget {
    Q_OBJECT
public:
    explicit BuildOrderList(QWidget *parent = nullptr);

    /** Shows these steps, with a sign at those whose part cannot be moved in. */
    void showSteps(const QList<BuildStep> &steps);

signals:
    /** Somebody moved the row at `from` so that it is the row `to`. */
    void rowMoved(int from, int to);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
};

/** The build order with a heading, and the slider with one. It shows what it is given and says what somebody wants. */
class ExplodeControls : public QWidget {
    Q_OBJECT
public:
    enum class Place {
        testFit,  ///< The order, and below it the slider with a button that plays it.
        assembly, ///< The slider, and below it the order; Space plays it.
    };

    explicit ExplodeControls(Place place, QWidget *parent = nullptr);

    void showSteps(const QList<BuildStep> &steps);
    /** The slider, "Play" or "Pause", and the row of the current step; -1 marks none. */
    void showPlace(const ExplodedView &shown);

    BuildOrderList &order() const { return *m_order; }
    QSlider &slider() const { return *m_slider; }
    QPushButton &play() const { return *m_play; }

signals:
    void shareWanted(double share);
    void playWanted();
    void stepWanted(int way);
    void rowMoved(int from, int to);

protected:
    /** Space, left and right work wherever the keyboard is in it, but for the buttons that Space presses. */
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QLabel *m_blocked;
    BuildOrderList *m_order;
    QSlider *m_slider;
    QPushButton *m_play;
};
