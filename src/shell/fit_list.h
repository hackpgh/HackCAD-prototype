/**
 * @file
 * The usual pairs of a hole and a shaft by what they are for (SCR-MACH-02.E3).
 */
#pragma once

#include <QJsonArray>
#include <QListWidget>
#include <QString>

/**
 * The fits of the view `tolerance` in the order of their table, loosest first: the purpose with both codes, and under it in a line what the
 * fit does. It is as high as its rows, so that the panel around it scrolls and not the list. Screen readers hear the limits too (A1).
 */
class FitList : public QListWidget {
    Q_OBJECT
public:
    explicit FitList(QWidget *parent = nullptr);

    /**
     * Shows the pairs.
     * @param fits, holes, shafts as the view `tolerance` gives them
     * @param source where the values are from, for the tooltips
     */
    void showFits(const QJsonArray &fits, const QJsonArray &holes, const QJsonArray &shafts, const QString &source);
    /** Marks the pair with these codes, or none. */
    void choose(const QString &hole, const QString &shaft);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    /** Somebody chose a pair. */
    void picked(const QString &hole, const QString &shaft);

protected:
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    int rowsHeight() const;
};

namespace fit_words {
/** The row of a code in the list `holes` or `shafts` of the view; empty for a code that is not in it. */
QJsonObject limitsOf(const QJsonArray &codes, const QString &code);
/** Two limits as text, such as "22.000 to 22.021". */
QString span(const QJsonObject &limits);
/** What is between a hole and a shaft: "gap 0.007 to 0.041", "overlap …", or from an overlap to a gap. */
QString gapWords(const QJsonObject &gap);
} // namespace fit_words
