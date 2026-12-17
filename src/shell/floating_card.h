/**
 * @file
 * A card that floats over the 3D view, such as the sizes of a shape or a value in place.
 */
#pragma once

#include <QFrame>
#include <QMouseEvent>
#include <QPalette>
#include <QWidget>

/**
 * A framed card on the background of fields, a child of the view, with the arrow for a cursor; a click on it is not for the view.
 * Where the graphics card draws into the view's own window, the card needs a native window of its own to be seen over it.
 */
class FloatingCard : public QFrame {
public:
    /** @param needsWindow whether the graphics card draws into the view's own window */
    FloatingCard(QWidget &view, bool needsWindow) : QFrame(&view) {
        if (needsWindow) { // over a picture that the graphics card draws into the view's own window
            setAttribute(Qt::WA_DontCreateNativeAncestors);
            setAttribute(Qt::WA_NativeWindow);
        }
        setFrameShape(QFrame::StyledPanel);
        setBackgroundRole(QPalette::Base);
        setAutoFillBackground(true);
        setCursor(Qt::ArrowCursor);
    }

protected:
    void mousePressEvent(QMouseEvent *event) override { event->accept(); } // a click beside a field is not for the view
    void mouseReleaseEvent(QMouseEvent *event) override { event->accept(); }
};
