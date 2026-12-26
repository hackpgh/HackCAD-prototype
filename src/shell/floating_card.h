/**
 * @file
 * A card that floats over the 3D view, such as the sizes of a shape, a value in place, the conflict card or the repair card.
 */
#pragma once

#include <QColor>
#include <QFrame>
#include <QList>
#include <QMouseEvent>
#include <QPalette>
#include <QPoint>
#include <QWidget>

class QAbstractButton;
class QEvent;
class QPaintEvent;

/**
 * A card on the background of fields, a child of the view, with the arrow for a cursor; a click on it is not for the view.
 * Where the graphics card draws into the view's own window, the card needs a native window of its own to be seen over it.
 *
 * A card of buttons (the conflict card, the repair card, and the cards of the 3D tools to come) says which of its buttons can be used
 * now in buttons(), and installs the card as the event filter of each: Tab, Shift+Tab and the arrow keys then go round them, which a Mac
 * does not do for buttons of itself. Such a card has Edge::Line, a line of 2 px in lineColour() instead of the frame of the style.
 */
class FloatingCard : public QFrame {
public:
    /** How the card is set off from the view: by the frame of the style, or by a line of 2 px in lineColour(). */
    enum class Edge { Frame, Line };

    /** @param needsWindow whether the graphics card draws into the view's own window */
    FloatingCard(QWidget &view, bool needsWindow, Edge edge = Edge::Frame);

    /** Whether the focus is in it, or comes back here when the window is active again. */
    virtual bool isEntered() const;

    /**
     * Does not lie over another child of the view, such as the cube and its buttons in the corner. For a card that places itself with
     * moveClearOfCorner() and, in its event filter, fits itself again when what isAroundIt() names is resized or moved.
     */
    void keepClearOf(QWidget &other);

protected:
    /** Whether it is the view or what the card keeps clear of: watched for their place and size alone, their keys are their own. */
    bool isAroundIt(const QObject *watched) const;
    /** The right-most and lowest place in the view that leaves `edge` to its sides; `edge` itself where the view is too small. */
    QPoint farthestPlace(int edge) const;
    /** Moves the card to `place`, or where it would lie over what it keeps clear of, below that, or else to the left of it. */
    void moveClearOfCorner(QPoint place, int edge);
    /** Those buttons that can be used now, in the order in which they are read; none for a card of fields. */
    virtual QList<QAbstractButton *> buttons() const { return {}; }
    /** The colour of the line of Edge::Line, read whenever the card is drawn. */
    virtual QColor lineColour() const { return palette().color(QPalette::Mid); }
    /**
     * An arrow key pressed where the card filters the events. By default Down and Right go on to the next button, Up and Left back to
     * the one before, and true; false where the card has no buttons.
     */
    virtual bool arrowKey(int key);
    /** Moves the focus by so many buttons, round at the ends; from none in the card, to the first. */
    void step(int by);

    bool focusNextPrevChild(bool next) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override { event->accept(); } // a click beside a field or a button is not for the view
    void mouseReleaseEvent(QMouseEvent *event) override { event->accept(); }

private:
    Edge m_edge;
    QWidget *m_clearOf = nullptr;
};
