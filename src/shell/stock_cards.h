/**
 * @file
 * The cards of lumber and sheet goods on the shelves of the library (SCR-WOOD-01 E1, E2).
 */
#pragma once

#include "stock_facts.h"

#include <QList>
#include <QListWidget>
#include <QString>

class Project;
class QMimeData;

/**
 * A card for each stock: its picture, its name, its true size under it (R-WOOD-001 C7) and the button Use this stock. A click shows
 * the stock, a double click or Enter uses it (I1), and a card can be dragged into the view (I2).
 */
class StockCards : public QListWidget {
    Q_OBJECT
public:
    /** The project, whose units the cards have, must live longer. */
    explicit StockCards(const Project &project, QWidget *parent = nullptr);

    /** Shows these stocks; the current one stays when it is among them. */
    void showStocks(const QList<LibraryStock> &stocks);
    /** The card of a stock; null when it is not shown. */
    QListWidgetItem *card(const QString &id) const;

    /** What is dragged for a stock; only this window's program takes it. */
    static QMimeData *dragData(const QString &id);
    /** The stock in what is dragged; empty when it is something else. */
    static QString stockIn(const QMimeData &data);

signals:
    /** A card was chosen: its stock is to be shown. */
    void shownWanted(const QString &id);
    /** Use this stock, for the selected parts or those drawn next. */
    void useWanted(const QString &id);
    /** Set as project stock. */
    void projectWanted(const QString &id);
    /** Put at the origin. */
    void placeWanted(const QString &id);
    /** The cards came into sight or went out of it. */
    void sightChanged();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void startDrag(Qt::DropActions actions) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void addCard(const LibraryStock &stock);

    const Project &m_project;
    QList<LibraryStock> m_stocks;
};
