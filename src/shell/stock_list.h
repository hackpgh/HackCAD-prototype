/**
 * @file
 * The list of the stock that a project uses, over the 3D view (SCR-WOOD-01 E5).
 */
#pragma once

#include "floating_card.h"
#include "stock_facts.h"

#include <QString>

class QLabel;
class QPushButton;
class QTableWidget;
class QToolButton;

/**
 * A small card in the corner of the view: each stock of the project with its rough and its milled size and the number of parts that
 * are of it, and which one is the project stock. Without any it says how to begin (S1). It folds up to its heading.
 */
class StockList : public FloatingCard {
    Q_OBJECT
public:
    /** A hidden card over a view. `needsWindow`: over a picture that is drawn into the view's own window. */
    StockList(QWidget &view, bool needsWindow);

    /** Shows the stocks of a project. */
    void showStocks(const ProjectStocks &stocks);

signals:
    /** A row was clicked, or chosen with Enter. */
    void shownWanted(const QString &id);
    /** The board at the origin is to be taken away. */
    void takeAwayWanted();

protected:
    void showEvent(QShowEvent *event) override;
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void fold();
    void fit();

    ProjectStocks m_stocks;
    QToolButton *m_heading;
    QTableWidget *m_table;
    QLabel *m_none;
    QPushButton *m_takeAway;
};
