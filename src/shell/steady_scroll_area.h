/**
 * @file
 * An area that scrolls up and down, and looks the same whichever way it got its size.
 */
#pragma once

#include <QScrollArea>

class QEvent;
class QResizeEvent;

/**
 * A scroll area without a frame whose content is as wide as the area. The scroll bar takes room, so that texts and forms may need
 * more lines beside it. Qt decides about the bar from the room there was before: where the content fits without the bar but not
 * beside it, both stay as they are. Here the bar is there only when the content does not fit without it.
 */
class SteadyScrollArea : public QScrollArea {
    Q_OBJECT
public:
    /** An empty area; setWidget() gives it its content. */
    explicit SteadyScrollArea(QWidget *parent = nullptr);

    /** How high the content is when the area is so wide and has no scroll bar. */
    int contentHeight(int width) const;
    /** Leaves the room of the scroll bar empty while there is none: for content whose height follows the width it has just now, as a list. */
    void keepRoomForBar();

protected:
    bool event(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void showBarIfNeeded();
    void showBar(bool shown);

    bool m_keepsRoom = false;
};

/** An area as high as its content where there is room, else at least the first lines of it with a scroll bar. */
class FittingScrollArea : public SteadyScrollArea {
    Q_OBJECT
public:
    explicit FittingScrollArea(QWidget *parent = nullptr);

    /** Whether it may give up room, down to two lines of text. */
    void mayBeLower(bool may);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    bool event(QEvent *event) override;

private:
    bool m_mayBeLower = false;
};
