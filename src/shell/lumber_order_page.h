/**
 * @file
 * The tab "Lumber order" of the panel below the view (SCR-WOOD-08 E4, R-WOOD-017).
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

class QComboBox;
class QJsonObject;
class QLabel;
class QTableWidget;
struct PaperPage;

/** What to buy of each stock, with the share that is added for waste. */
class LumberOrderPage : public QWidget {
    Q_OBJECT
public:
    explicit LumberOrderPage(QWidget *parent = nullptr);

    /** What to buy of a stock of the core's view `lumber_order`, as "12 board feet" or "1 sheet, 48 × 96 in". */
    static QString toBuy(const QJsonObject &stock);

    /** Shows the core's view `lumber_order`; empty when it could not be read. */
    void showOrder(const QJsonObject &order);
    /** Shows the waste of the settings that the views give. */
    void showWaste(const QJsonObject &settings);

    QComboBox &waste() const { return *m_waste; }
    QTableWidget &table() const { return *m_table; }
    /** To print, with a line about the parts that are not counted, if there is one. */
    QList<PaperPage> pages(const QString &project, const QString &notCounted, bool onLetter) const;

signals:
    /** Another waste was chosen or typed, in percent. */
    void wasteWanted(double percent);
    /** What was typed as waste is no number. */
    void refused(const QString &why);

private:
    void readTyped();
    void showShown();

    QComboBox *m_waste;
    QTableWidget *m_table;
    QLabel *m_none, *m_tooLarge;
    QString m_shown; ///< The waste as it is shown.
    QString m_typed; ///< What was typed and is not answered yet.
};
