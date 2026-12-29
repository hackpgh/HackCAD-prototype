/**
 * @file
 * A text in as many lines as it needs, or as there is room for.
 */
#pragma once

#include <QLabel>
#include <QString>

/**
 * A plain text that goes on in the next line, also within a name that has no spaces. With fewer lines than it needs it has "…" for what is
 * left out; then its tooltip has all of it, and a screen reader says all of it in any case.
 */
class WrappedLabel : public QLabel {
    Q_OBJECT
public:
    /** An empty label that leaves out the end, or what stands before the last words, as these say something of their own. */
    explicit WrappedLabel(Qt::TextElideMode leftOut = Qt::ElideRight, QWidget *parent = nullptr);

    /** Shows another text; without one it is hidden. */
    void showText(const QString &text);
    /** Gives it so many lines at most. */
    void setMostLines(int lines);
    /** Keeps the height of all its lines: a form with several rows whose height depends on their width shares its room wrongly among them. */
    void keepAllLines();
    /** What there is room for. */
    QString shownText() const { return shownIn(contentsRect().width()); }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int heightForWidth(int width) const override;

protected:
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QString shownIn(int width) const;
    void showTip();
    void fitLines();

    Qt::TextElideMode m_leftOut;
    int m_mostLines = 1000; ///< More than any text has.
    bool m_keepsLines = false;
};
