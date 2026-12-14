/**
 * @file
 * A line of text that is shortened where there is no room for it.
 */
#pragma once

#include <QLabel>

/** A line of text with "…" for what there is no room for; then its tooltip has all of it. */
class ShortLabel : public QLabel {
    Q_OBJECT
public:
    /** Whether the label asks for room for its text, or takes what the others leave. */
    enum Room { Asks, Takes };
    /** An empty label that leaves out the end, or the middle, as for a folder. */
    explicit ShortLabel(Room room, Qt::TextElideMode leftOut = Qt::ElideRight, QWidget *parent = nullptr);

    /** Shows another text. */
    void showText(const QString &text);
    /** What there is room for. */
    QString shownText() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void showRest();

    Room m_room;
    Qt::TextElideMode m_leftOut;
};
