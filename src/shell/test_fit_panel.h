/**
 * @file
 * The panel of the test fit and the build order (SCR-WOOD-04), in the properties.
 */
#pragma once

#include "exploded_view.h"
#include "fit_places.h"

#include <QList>
#include <QListWidget>
#include <QString>
#include <QWidget>

class QLabel;
class QPushButton;
class QSlider;
class QVBoxLayout;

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

/** What was found, the build order, and what pulls the parts apart. It shows what the mode gives it and says what somebody wants. */
class TestFitPanel : public QWidget {
    Q_OBJECT
public:
    /** What the headline says. */
    struct Found {
        int joints = 0;
        bool isCurrent = true, hasFailed = false;
        QList<FitPlace> places;
    };

    explicit TestFitPanel(QWidget *parent = nullptr);

    void showFound(const Found &found);
    void showSteps(const QList<BuildStep> &steps);
    /** The slider, "Play" or "Pause", and the row of the current step (S3); -1 marks none. */
    void showPlace(double share, bool isPlaying, int step);
    /** Why the last repair or the last move in the list was refused; empty for nothing. */
    void showProblem(const QString &reason);

    /** The headline (E1), as plain text. */
    QString headline() const;
    QList<FitCard *> cards() const { return m_cards; }
    BuildOrderList &order() const { return *m_order; }
    QSlider &slider() const { return *m_slider; }
    QPushButton &play() const { return *m_play; }

signals:
    void fixWanted(const FitPlace &place);
    void showWanted(const FitPlace &place);
    void shareWanted(double share);
    void playWanted();
    void stepWanted(int way);
    void rowMoved(int from, int to);
    /** The build order is wanted on paper (E5). */
    void printWanted();

protected:
    /** Space, left and right work wherever the panel has the keyboard (I3), but for the buttons that Space presses. */
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void colourHeadline();

    Found m_found;
    QLabel *m_headline, *m_placesHeading, *m_problem, *m_blocked;
    QVBoxLayout *m_places;
    QList<FitCard *> m_cards;
    QWidget *m_build; ///< All about the build order, which needs a joint.
    BuildOrderList *m_order;
    QSlider *m_slider;
    QPushButton *m_play, *m_print;
};
