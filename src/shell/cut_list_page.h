/**
 * @file
 * The tab "Cut list" of the panel below the view (SCR-WOOD-08 E1, E2, S1, S3, R-WOOD-016).
 */
#pragma once

#include <QJsonObject>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QWidget>

class QLabel;
class QTableWidget;
struct PaperPage;

/** The parts that are cut, below their stock, in a table; what it cannot list is said under it. */
class CutListPage : public QWidget {
    Q_OBJECT
public:
    explicit CutListPage(QWidget *parent = nullptr);

    /** Shows the core's view `cut_list`; empty when it could not be read. */
    void showList(const QJsonObject &list);
    /** Shows the core's view `lumber_order` beside the names of the stocks: how much of each is to buy. */
    void showOrder(const QJsonObject &order);
    /** Marks the rows that hold one of these bodies, without a signal. */
    void markBodies(const QSet<QString> &bodies);

    QTableWidget &table() const { return *m_table; }
    /** The lines under the table: parts that are made another way, or cannot be computed. */
    QStringList notes() const;
    QList<PaperPage> pages(const QString &project, bool onLetter) const;

signals:
    /** Rows were chosen that stand for these bodies. */
    void bodiesChosen(const QStringList &bodies);
    /** Somebody wants to give these parts, which have none, a stock. */
    void stockWanted(const QStringList &bodies);

private:
    void fill();
    void tellChosen();
    void wantStock(int row);

    QTableWidget *m_table;
    QLabel *m_none, *m_notes;
    QJsonObject m_list, m_order;
    QSet<QString> m_marked;
};
