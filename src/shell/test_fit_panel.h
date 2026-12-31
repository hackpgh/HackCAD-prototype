/**
 * @file
 * The panel of the test fit and the build order (SCR-WOOD-04), in the properties.
 */
#pragma once

#include "explode_controls.h"
#include "fit_places.h"

#include <QList>
#include <QString>
#include <QWidget>

class QLabel;
class QPushButton;
class QVBoxLayout;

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
    /** Why the last repair or the last move in the list was refused; empty for nothing. */
    void showProblem(const QString &reason);

    /** The headline (E1), as plain text. */
    QString headline() const;
    QList<FitCard *> cards() const { return m_cards; }
    /** The build order and what pulls the parts apart (E3, E4). */
    ExplodeControls &controls() const { return *m_controls; }

signals:
    void fixWanted(const FitPlace &place);
    void showWanted(const FitPlace &place);
    /** The build order is wanted on paper (E5). */
    void printWanted();

protected:
    void changeEvent(QEvent *event) override;

private:
    void colourHeadline();

    Found m_found;
    QLabel *m_headline, *m_placesHeading, *m_problem;
    QVBoxLayout *m_places;
    QList<FitCard *> m_cards;
    QWidget *m_build; ///< All about the build order, which needs a joint.
    ExplodeControls *m_controls;
    QPushButton *m_print;
};
