/**
 * @file
 * Where something that stands over the 3D view goes, so that it covers nothing.
 */
#pragma once

#include <QList>
#include <QRect>
#include <QSize>

class QWidget;

/**
 * Where a frame of a size goes in a room: near to what it is about, if it covers nothing there; otherwise at the edges of what is in the
 * way, as near as it can be. Where no place is free it is the one that covers least.
 * @param about what it is about, such as the pointer; one point of it at least stays free if there is another place
 * @param taken what can be pressed, which it keeps off first
 * @param seen what is better not covered, if there is a place for that
 * @param now where it is already: it stays while that is as good and not far away, so that it does not jump about
 */
QRect placeBeside(const QRect &about, const QSize &size, const QSize &room, const QList<QRect> &taken, const QList<QRect> &seen = {},
                  const QRect &now = {});

/** What lies over a view and can be pressed, except one widget. */
QList<QRect> pressedOver(const QWidget &view, const QWidget &except);

/**
 * All that covers a part of a view: what can be pressed over it, and the parts of the window that are open over it, as a side panel of a
 * narrow window. In pixels of the screen, `ratio` of them for one of the view. `except`: a widget over the view that is left out.
 */
QList<QRect> lyingOver(const QWidget &view, double ratio, const QWidget *except = nullptr);
